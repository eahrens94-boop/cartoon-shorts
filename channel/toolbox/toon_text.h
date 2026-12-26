// toon_text.h - letters and captions.
// Reads TrueType fonts (.ttf with "glyf" outlines) without any library, draws text as
// shapes, loads the start time of every spoken word and shows them as captions.
#pragma once
#include <iterator>
#include "toon.h"
#include "toon_font.h"
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>

namespace toon {

// ---------------------------------------------------------------- TrueType reader
class Font {
 public:
  bool ok = false;
  float unitsPerEm = 1000, ascent = 800, descent = -200;

  bool loadMemory(const unsigned char* bytes, size_t n) { d.assign(bytes, bytes + n); return parse(); }
  bool loadFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary); if (!f) return false;
    d.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()); return parse();
  }
  int glyphIndex(uint32_t codepoint) const { auto it = cmap.find(codepoint); return it == cmap.end() ? 0 : it->second; }
  float advance(int glyph) const {
    if (glyph < 0 || glyph >= numGlyphs) return 0;
    size_t o = hmtx + (size_t)std::min(glyph, numHMetrics - 1) * 4; return (float)u16(o);
  }
  // outline of one glyph in font units, y up; cached
  const Path& glyph(int g) const {
    std::lock_guard<std::mutex> lock(*mu);
    auto it = cache.find(g); if (it != cache.end()) return it->second;
    Path p; build(g, Xf(), p, 0); return cache.emplace(g, std::move(p)).first->second;
  }

 private:
  std::vector<unsigned char> d;
  size_t glyf = 0, loca = 0, hmtx = 0; int numGlyphs = 0, numHMetrics = 1, locaLong = 0;
  std::map<uint32_t, int> cmap;
  mutable std::map<int, Path> cache;
  std::shared_ptr<std::mutex> mu = std::make_shared<std::mutex>();

  uint16_t u16(size_t o) const { return o + 2 <= d.size() ? (uint16_t)((d[o] << 8) | d[o + 1]) : 0; }
  int16_t i16(size_t o) const { return (int16_t)u16(o); }
  uint32_t u32(size_t o) const { return o + 4 <= d.size() ? ((uint32_t)d[o] << 24) | (d[o + 1] << 16) | (d[o + 2] << 8) | d[o + 3] : 0; }
  size_t table(const char* tag) const {
    int n = u16(4);
    for (int i = 0; i < n; i++) { size_t r = 12 + (size_t)i * 16; if (r + 16 <= d.size() && std::memcmp(&d[r], tag, 4) == 0) return u32(r + 8); }
    return 0;
  }
  bool parse() {
    ok = false; cmap.clear(); cache.clear();
    if (d.size() < 12) return false;
    size_t head = table("head"), maxp = table("maxp"), hhea = table("hhea"), cm = table("cmap");
    glyf = table("glyf"); loca = table("loca"); hmtx = table("hmtx");
    if (!head || !maxp || !hhea || !cm || !glyf || !loca || !hmtx) return false;
    unitsPerEm = u16(head + 18); locaLong = i16(head + 50); numGlyphs = u16(maxp + 4);
    ascent = i16(hhea + 4); descent = i16(hhea + 6); numHMetrics = std::max(1, (int)u16(hhea + 34));
    int n = u16(cm + 2); size_t best = 0; int bestScore = -1;
    for (int i = 0; i < n; i++) {
      size_t r = cm + 4 + (size_t)i * 8; int pid = u16(r), eid = u16(r + 2); size_t off = cm + u32(r + 4); int fmt = u16(off);
      int score = (fmt == 12 && (pid == 0 || (pid == 3 && eid == 10))) ? 3 : (fmt == 4 && (pid == 0 || (pid == 3 && eid == 1))) ? 2 : -1;
      if (score > bestScore) { bestScore = score; best = off; }
    }
    if (bestScore < 0) return false;
    if (u16(best) == 4) {
      int segs = u16(best + 6) / 2; size_t endC = best + 14, startC = endC + 2 + (size_t)segs * 2, delta = startC + (size_t)segs * 2, range = delta + (size_t)segs * 2;
      for (int s = 0; s < segs; s++) {
        uint32_t e = u16(endC + s * 2), st = u16(startC + s * 2); int dl = i16(delta + s * 2), ro = u16(range + s * 2);
        for (uint32_t c = st; c <= e && c < 0xFFFF; c++) {
          int g = ro == 0 ? (int)((c + dl) & 0xFFFF) : u16(range + s * 2 + ro + (size_t)(c - st) * 2);
          if (ro != 0 && g != 0) g = (g + dl) & 0xFFFF;
          if (g) cmap[c] = g;
        }
      }
    } else {
      uint32_t groups = u32(best + 12);
      for (uint32_t i = 0; i < groups; i++) { size_t r = best + 16 + (size_t)i * 12; uint32_t st = u32(r), e = u32(r + 4), g = u32(r + 8); for (uint32_t c = st; c <= e && c - st < 70000; c++) cmap[c] = (int)(g + c - st); }
    }
    ok = !cmap.empty(); return ok;
  }
  void build(int g, const Xf& m, Path& out, int depth) const {
    if (g < 0 || g >= numGlyphs || depth > 4) return;
    size_t o0 = locaLong ? u32(loca + (size_t)g * 4) : (size_t)u16(loca + (size_t)g * 2) * 2;
    size_t o1 = locaLong ? u32(loca + (size_t)g * 4 + 4) : (size_t)u16(loca + (size_t)g * 2 + 2) * 2;
    if (o1 <= o0) return;                                     // empty glyph (space)
    size_t p = glyf + o0; int nc = i16(p);
    if (nc >= 0) {
      std::vector<int> ends(nc); for (int i = 0; i < nc; i++) ends[i] = u16(p + 10 + i * 2);
      int npts = nc ? ends[nc - 1] + 1 : 0; size_t q = p + 10 + (size_t)nc * 2; q += 2 + u16(q);           // skip instructions
      std::vector<uint8_t> fl(npts);
      for (int i = 0; i < npts;) { uint8_t f = q < d.size() ? d[q] : 0; q++; fl[i++] = f; if (f & 8) { int r = q < d.size() ? d[q] : 0; q++; while (r-- > 0 && i < npts) fl[i++] = f; } }
      std::vector<Vec2> pt(npts); int v = 0;
      for (int i = 0; i < npts; i++) { if (fl[i] & 2) { int dx = q < d.size() ? d[q] : 0; q++; v += (fl[i] & 16) ? dx : -dx; } else if (!(fl[i] & 16)) { v += i16(q); q += 2; } pt[i].x = (float)v; }
      v = 0;
      for (int i = 0; i < npts; i++) { if (fl[i] & 4) { int dy = q < d.size() ? d[q] : 0; q++; v += (fl[i] & 32) ? dy : -dy; } else if (!(fl[i] & 32)) { v += i16(q); q += 2; } pt[i].y = (float)v; }
      int s = 0;
      for (int c = 0; c < nc; c++) {
        int e = ends[c], n = e - s + 1;
        if (n >= 2) {
          struct Pt { Vec2 p; bool on; }; std::vector<Pt> ring;                 // with the on-curve points TrueType leaves out
          for (int i = 0; i < n; i++) {
            int j = s + i, k = s + (i + 1) % n; bool on = fl[j] & 1; ring.push_back({pt[j], on});
            if (!on && !(fl[k] & 1)) ring.push_back({lerp(pt[j], pt[k], 0.5f), true});
          }
          size_t m0 = 0, rn = ring.size(); while (m0 < rn && !ring[m0].on) m0++;
          if (m0 < rn) {
            Vec2 a = m.apply(ring[m0].p); out.moveTo(a.x, a.y);
            for (size_t k = 1; k <= rn; k++) {
              const Pt& q = ring[(m0 + k) % rn];
              if (q.on) { Vec2 b = m.apply(q.p); out.lineTo(b.x, b.y); }
              else { Vec2 cc = m.apply(q.p), b = m.apply(ring[(m0 + k + 1) % rn].p); out.quadTo(cc.x, cc.y, b.x, b.y); k++; }
            }
            out.close();
          }
        }
        s = e + 1;
      }
    } else {
      size_t q = p + 10;
      for (;;) {
        int flags = u16(q), child = u16(q + 2); q += 4; float e, f;
        if (flags & 1) { e = i16(q); f = i16(q + 2); q += 4; } else { e = (int8_t)d[q]; f = (int8_t)d[q + 1]; q += 2; }
        Xf t;
        if (flags & 8) { t.a = t.d = i16(q) / 16384.f; q += 2; }
        else if (flags & 0x40) { t.a = i16(q) / 16384.f; t.d = i16(q + 2) / 16384.f; q += 4; }
        else if (flags & 0x80) { t.a = i16(q) / 16384.f; t.b = i16(q + 2) / 16384.f; t.c = i16(q + 4) / 16384.f; t.d = i16(q + 6) / 16384.f; q += 8; }
        if (flags & 2) { t.e = e; t.f = f; }
        build(child, m * t, out, depth + 1);
        if (!(flags & 0x20)) break;
      }
    }
  }
};

// The font that is built in (see toon_font.h). Replace it with setFont("my.ttf").
inline Font& defaultFont() {
  static Font f; static std::once_flag once;
  std::call_once(once, [] { f.loadMemory(TOON_FONT_DATA, TOON_FONT_SIZE); });
  return f;
}
inline bool setFont(const std::string& ttfPath) {
  Font g; if (!g.loadFile(ttfPath)) { std::fprintf(stderr, "setFont: cannot read %s (needs a .ttf with TrueType outlines)\n", ttfPath.c_str()); return false; }
  defaultFont() = g; return true;
}

inline std::vector<uint32_t> utf8(const std::string& s) {
  std::vector<uint32_t> out;
  for (size_t i = 0; i < s.size();) {
    unsigned char c = s[i]; uint32_t cp = c; int extra = 0;
    if (c >= 0xF0) { cp = c & 7; extra = 3; } else if (c >= 0xE0) { cp = c & 15; extra = 2; } else if (c >= 0xC0) { cp = c & 31; extra = 1; }
    i++; while (extra-- > 0 && i < s.size()) cp = (cp << 6) | (s[i++] & 63);
    out.push_back(cp);
  }
  return out;
}

inline float textWidth(const std::string& s, float size, float tracking = 0, const Font* font = nullptr) {
  const Font& f = font ? *font : defaultFont(); float w = 0, k = size / f.unitsPerEm; auto cps = utf8(s);
  for (uint32_t cp : cps) w += f.advance(f.glyphIndex(cp)) * k + tracking;
  return cps.empty() ? 0 : w - tracking;
}
// The letters as one shape: left edge at x, baseline at y.
inline Path textPath(const std::string& s, float x, float y, float size, float tracking = 0, const Font* font = nullptr) {
  const Font& f = font ? *font : defaultFont(); float k = size / f.unitsPerEm; Path out;
  for (uint32_t cp : utf8(s)) { int g = f.glyphIndex(cp); out.add(f.glyph(g).transformed(Xf{k, 0, 0, -k, x, y})); x += f.advance(g) * k + tracking; }
  return out;
}
// align: 0 = x is the left edge, 0.5 = centre, 1 = right edge. y is the baseline.
inline void drawText(Canvas& c, const std::string& s, float x, float y, float size, Color fill, float align = 0, float tracking = 0) {
  c.fill(textPath(s, x - textWidth(s, size, tracking) * align, y, size, tracking), fill);
}
// Letters with a dark edge, readable on any background.
inline void drawTextOutlined(Canvas& c, const std::string& s, float x, float y, float size, Color fill, Color edge, float edgeWidth, float align = 0, float tracking = 0) {
  Path p = textPath(s, x - textWidth(s, size, tracking) * align, y, size, tracking);
  c.fillGrown(p, edgeWidth, edge); c.fill(p, fill);
}

// ---------------------------------------------------------------- spoken words
struct Word { double t0 = 0, t1 = 0; std::string text; };

// Reads a text file as UTF-8. Editors on Windows like to add a mark at the start or save as UTF-16; both are handled.
inline std::string readText(const std::string& path) {
  std::ifstream f(path, std::ios::binary); std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  auto b = [&](size_t i) { return (unsigned char)s[i]; };
  if (s.size() >= 3 && b(0) == 0xEF && b(1) == 0xBB && b(2) == 0xBF) return s.substr(3);
  if (s.size() >= 2 && ((b(0) == 0xFF && b(1) == 0xFE) || (b(0) == 0xFE && b(1) == 0xFF))) {
    bool le = b(0) == 0xFF; std::string o;
    for (size_t i = 2; i + 1 < s.size(); i += 2) {
      unsigned c = le ? b(i) | (b(i + 1) << 8) : (b(i) << 8) | b(i + 1);
      if (c >= 0xD800 && c < 0xDC00 && i + 3 < s.size()) { unsigned d = le ? b(i + 2) | (b(i + 3) << 8) : (b(i + 2) << 8) | b(i + 3); c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00); i += 2; }
      if (c < 0x80) o += (char)c;
      else if (c < 0x800) { o += (char)(0xC0 | (c >> 6)); o += (char)(0x80 | (c & 63)); }
      else if (c < 0x10000) { o += (char)(0xE0 | (c >> 12)); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); }
      else { o += (char)(0xF0 | (c >> 18)); o += (char)(0x80 | ((c >> 12) & 63)); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); }
    }
    return o;
  }
  return s;
}

// words file: one word per line, "start end word", times in seconds. Lines starting with # are skipped.
inline std::vector<Word> loadWords(const std::string& path) {
  std::vector<Word> out; std::istringstream f(readText(path)); std::string line;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    std::istringstream is(line); Word w; if (!(is >> w.t0 >> w.t1)) continue;
    std::getline(is, w.text); size_t a = w.text.find_first_not_of(" \t"); if (a == std::string::npos) continue;
    w.text = w.text.substr(a); while (!w.text.empty() && (w.text.back() == ' ' || w.text.back() == '\t')) w.text.pop_back();
    out.push_back(w);
  }
  return out;
}
inline std::string plainWord(const std::string& s) {           // lower case, without punctuation: for finding a word
  std::string o;
  for (unsigned char ch : s) { if (ch >= 0x80) o += (char)ch; else if (std::isalnum(ch)) o += (char)std::tolower(ch); }
  return o;
}
// Index of a spoken word. `what` is one word or a few words in a row ("He was"): case and
// punctuation are ignored, whole words only. nth = 1 takes the second place it is said. -1 if not found.
inline int findWord(const std::vector<Word>& words, const std::string& what, int nth = 0) {
  std::vector<std::string> want; std::istringstream is(what); std::string w;
  while (is >> w) { w = plainWord(w); if (!w.empty()) want.push_back(w); }
  if (want.empty()) return -1;
  for (size_t i = 0; i + want.size() <= words.size(); i++) {
    bool same = true; for (size_t k = 0; k < want.size() && same; k++) same = plainWord(words[i + k].text) == want[k];
    if (same && nth-- == 0) return (int)i;
  }
  return -1;
}

// ---------------------------------------------------------------- captions
struct CaptionStyle {
  float y = 0.60f;            // baseline, as a share of the picture height: the middle band. The bottom fifth is covered by buttons.
  float size = 124;           // letter size in design pixels
  float maxWidth = 0.84f;     // widest line, as a share of the picture width
  int maxWords = 4;           // never more words on screen at once
  int maxChars = 22;          // a group also ends when it would get longer than this
  float gap = 0.35f;          // a pause this long (seconds) ends the group
  Color fill = rgb(0xFFFFFF); // words
  Color hot = rgb(0xFFD23F);  // the word being spoken
  Color edge = rgb(0x1E1A26); // dark edge and drop shadow
  float edgeWidth = 0.10f;    // edge, as a share of the letter size
  bool upper = false;         // all capitals
  bool breakAtCuts = true;    // a group of words ends where a scene ends
};

struct Captions {
  std::vector<Word> words; CaptionStyle style;
  std::vector<std::pair<int, int>> groups;               // first and last word of every group
  std::vector<double> breaks;                            // times of the cuts (set by Short::finish)

  static constexpr float SPACE = 0.32f;                  // gap between two words, as a share of the letter size

  void build() {
    groups.clear(); int a = 0, chars = 0, n = (int)words.size();
    for (int i = 0; i < n; i++) {
      if (style.breakAtCuts && i > a) {                    // a cut falls between the start of this group and this word: start a new group
        bool cut = false; for (double b : breaks) if (b > words[a].t0 + 0.08 && b <= words[i].t0 + 0.05) cut = true;
        if (cut) { groups.push_back({a, i - 1}); a = i; chars = 0; }
      }
      const std::string& w = words[i].text; chars += (int)utf8(w).size() + 1;
      char last = w.empty() ? ' ' : w.back(); bool stop = last == '.' || last == '!' || last == '?' || last == ':' || last == ';' || last == ',';
      bool pause = i + 1 < n && words[i + 1].t0 - words[i].t1 > style.gap;
      bool full = i - a + 1 >= style.maxWords || (i + 1 < n && chars + (int)utf8(words[i + 1].text).size() > style.maxChars);
      if (stop || pause || full || i == n - 1) { groups.push_back({a, i}); a = i + 1; chars = 0; }
    }
  }
  static std::string shown(const std::string& w, bool upper) {
    std::string s = w; while (!s.empty() && (s.back() == ',' || s.back() == '.' || s.back() == ';' || s.back() == ':')) s.pop_back();
    if (upper) for (auto& ch : s) if ((unsigned char)ch < 0x80) ch = (char)std::toupper((unsigned char)ch);
    return s;
  }
  // draws the group that is spoken at time T (seconds from the start of the short)
  void draw(Canvas& c, double T) const {
    if (groups.empty()) return;
    int g = -1;
    for (size_t i = 0; i < groups.size(); i++) {
      double t0 = words[groups[i].first].t0 - 0.04, t1 = i + 1 < groups.size() ? std::min(words[groups[i + 1].first].t0 - 0.04, words[groups[i].second].t1 + 0.6) : words[groups[i].second].t1 + 0.35;
      if (T >= t0 && T < t1) { g = (int)i; break; }
    }
    if (g < 0) return;
    int a = groups[g].first, b = groups[g].second; float size = style.size, space = size * SPACE;
    std::vector<std::string> txt; for (int i = a; i <= b; i++) txt.push_back(shown(words[i].text, style.upper));
    auto lineW = [&](int i0, int i1, float sz) { float w = 0; for (int i = i0; i <= i1; i++) w += textWidth(txt[i], sz) + (i > i0 ? sz * SPACE : 0); return w; };
    float maxW = style.maxWidth * c.designW; int n = (int)txt.size(), split = n;        // split = first word of the second line
    if (lineW(0, n - 1, size) > maxW && n > 1) {
      float best = 1e9f; for (int s = 1; s < n; s++) { float w = std::max(lineW(0, s - 1, size), lineW(s, n - 1, size)); if (w < best) { best = w; split = s; } }
    }
    float widest = split < n ? std::max(lineW(0, split - 1, size), lineW(split, n - 1, size)) : lineW(0, n - 1, size);
    if (widest > maxW) { size *= maxW / widest; space = size * SPACE; }
    float pop = 0.86f + 0.14f * ease::outBack(seg(T, words[a].t0 - 0.04, 0.14)), lineH = size * 1.06f;
    float cx = c.designW / 2, y0 = style.y * c.designH - (split < n ? lineH / 2 : 0);
    c.save(); c.screen(); c.translate(cx, y0); c.scale(pop); c.translate(-cx, -y0);
    struct Item { Path p; bool hot; }; std::vector<Item> items;
    for (int line = 0; line < 2; line++) {
      int i0 = line == 0 ? 0 : split, i1 = line == 0 ? split - 1 : n - 1; if (i0 > i1) continue;
      float x = cx - lineW(i0, i1, size) / 2, y = y0 + line * lineH;
      for (int i = i0; i <= i1; i++) {
        const Word& w = words[a + i]; double end = (a + i < b) ? words[a + i + 1].t0 : w.t1 + 0.35; bool hot = T >= w.t0 - 0.02 && T < end;
        float ww = textWidth(txt[i], size), k = hot ? 1 + 0.07f * ease::outBack(seg(T, w.t0 - 0.02, 0.12)) : 1;
        Path p = textPath(txt[i], 0, 0, size).transformed(xfTranslate(x + ww / 2, y) * xfScale(k, k) * xfTranslate(-ww / 2, 0));
        items.push_back({p, hot}); x += ww + space;
      }
    }
    float e = style.edgeWidth * size;
    for (auto& it : items) c.fillGrown(it.p.transformed(xfTranslate(0, e * 0.9f)), e, style.edge);     // drop shadow
    for (auto& it : items) c.fillGrown(it.p, e, style.edge);
    for (auto& it : items) c.fill(it.p, it.hot ? style.hot : style.fill);
    c.restore();
  }
};

}  // namespace toon
