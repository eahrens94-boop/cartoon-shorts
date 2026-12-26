// measure.cpp - puts numbers on the style of a reference video.
//
//   measure video.mp4 [more videos ...] -o numbers.md
//
// For every video: size, length, cuts and scene lengths, the palette with shares, the line
// (how dark, how thick, thin and thick lines), the light (from which side, hard steps or soft),
// and what the camera does (zoom and pan per second, how often it stands still).
// The numbers are measured from the frames FFmpeg decodes; no frame is saved. With -o the
// numbers go into that file, without it they are printed.
//
// build: g++ -std=c++17 -O2 measure.cpp -o measure        needs: ffmpeg
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#define RB "rb"
#else
#define POPEN popen
#define PCLOSE pclose
#define RB "r"
#endif

// A file name as one argument of a shell command. Nothing inside the name can run as a
// command: on macOS and Linux it goes into single quotes, on Windows into double quotes.
// A name that starts with "-" gets "./" in front, so FFmpeg does not read it as an option.
[[maybe_unused]] static std::string shellArgPosix(std::string s) {
  if (!s.empty() && s[0] == '-') s = "./" + s;
  std::string o = "'";
  for (char ch : s) { if (ch == '\'') o += "'\\''"; else o += ch; }
  return o + "'";
}
// Windows: cmd.exe still fills in %NAME% inside double quotes, and a double quote would end
// the argument. Both cannot be made safe in every case, so such a name is refused (ok = false).
[[maybe_unused]] static std::string shellArgWindows(std::string s, bool& ok) {
  ok = true;
  for (char ch : s) if (ch == '"' || ch == '%' || (unsigned char)ch < 32) ok = false;
  if (!ok) return "\"\"";
  if (!s.empty() && s[0] == '-') s = ".\\" + s;
  size_t tail = 0; while (tail < s.size() && s[s.size() - 1 - tail] == '\\') tail++;
  return "\"" + s + std::string(tail, '\\') + "\"";             // backslashes before the closing quote are doubled
}
[[maybe_unused]] static std::string shellArg(const std::string& s) {
#ifdef _WIN32
  bool ok; std::string o = shellArgWindows(s, ok);
  if (!ok) std::fprintf(stderr, "the file name %s contains %% or a double quote; rename the file and try again\n", s.c_str());
  return o;
#else
  for (char ch : s) if ((unsigned char)ch < 32) { std::fprintf(stderr, "the file name contains a line break or a control character; rename the file and try again\n"); return "''"; }
  return shellArgPosix(s);
#endif
}

static std::string report;                                    // everything the tool has to say, written at the end
static void say(const char* fmt, ...) {
  char b[2048]; va_list ap; va_start(ap, fmt); std::vsnprintf(b, sizeof b, fmt, ap); va_end(ap); report += b;
}
// The result is written only at the end, after everything worked. A run that fails leaves a
// file that is already there as it was.
static int deliver(const std::string& text, const char* outFile) {
  if (!outFile) { std::fwrite(text.data(), 1, text.size(), stdout); return 0; }
  FILE* f = std::fopen(outFile, "wb");
  bool ok = f && std::fwrite(text.data(), 1, text.size(), f) == text.size();
  if (f && std::fclose(f) != 0) ok = false;
  if (!ok) { std::fprintf(stderr, "cannot write %s\n", outFile); return 1; }
  return 0;
}

static double median(std::vector<double> v) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); return v[v.size() / 2]; }
static double pct(std::vector<double> v, double p) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); return v[std::min(v.size() - 1, (size_t)(p * v.size()))]; }

struct Shot { double t0, t1; };

static int measureOne(const std::string& path) {
  // size, rate and length, read from what FFmpeg prints about the file
  int w = 0, h = 0; double dur = 0, fps = 0;
  { std::string cmd = "ffmpeg -nostdin -hide_banner -i " + shellArg(path) + " 2>&1";
    FILE* p = POPEN(cmd.c_str(), "r"); if (!p) { std::fprintf(stderr, "cannot start ffmpeg\n"); return 1; }
    char line[1024];
    while (std::fgets(line, sizeof line, p)) {
      std::string l = line; size_t d = l.find("Duration: "); int hh, mm; double ss;
      if (d != std::string::npos && std::sscanf(l.c_str() + d, "Duration: %d:%d:%lf", &hh, &mm, &ss) == 3) dur = hh * 3600 + mm * 60 + ss;
      size_t v = l.find("Video: "); if (v == std::string::npos || w > 0) continue;
      for (size_t i = v; i + 3 < l.size(); i++) {                      // the first "1080x1920" after "Video:"
        if (l[i] != 'x' || !std::isdigit((unsigned char)l[i - 1]) || !std::isdigit((unsigned char)l[i + 1])) continue;
        size_t a = i; while (a > v && std::isdigit((unsigned char)l[a - 1])) a--;
        int ww = std::atoi(l.c_str() + a), hh2 = std::atoi(l.c_str() + i + 1); if (ww >= 16 && hh2 >= 16) { w = ww; h = hh2; break; }
      }
      size_t f = l.find(" fps"); if (f != std::string::npos) { size_t a = f; while (a > 0 && (std::isdigit((unsigned char)l[a - 1]) || l[a - 1] == '.')) a--; fps = std::atof(l.c_str() + a); }
    }
    PCLOSE(p); }
  if (w <= 0 || h <= 0) { std::fprintf(stderr, "cannot read %s\n", path.c_str()); return 1; }

  const int AW = 540, AH = std::max(2, (int)std::lround(540.0 * h / w / 2) * 2); const double AFPS = 12;       // analysis size and rate
  char opts[160]; std::snprintf(opts, sizeof opts, " -an -vf fps=%g,scale=%d:%d -f rawvideo -pix_fmt rgb24 -", AFPS, AW, AH);
  std::string cmd = "ffmpeg -nostdin -v error -i " + shellArg(path) + opts;
  FILE* p = POPEN(cmd.c_str(), RB); if (!p) { std::fprintf(stderr, "cannot start ffmpeg\n"); return 1; }

  const int CW = 54, CH = std::max(2, AH / 10);                                       // small grey picture for cuts and camera
  std::vector<uint8_t> f((size_t)AW * AH * 3); std::vector<std::vector<float>> small;
  std::vector<double> diffs, hist(4096, 0), runs, lum, sat; double inkPix = 0, allPix = 0, inkR = 0, inkG = 0, inkB = 0;
  double lightX = 0, lightY = 0, hardSteps = 0, softSteps = 0; long n = 0;
  auto L = [&](int x, int y) { const uint8_t* q = &f[((size_t)y * AW + x) * 3]; return (0.299f * q[0] + 0.587f * q[1] + 0.114f * q[2]) / 255.f; };
  auto dark = [&](int x, int y) { const uint8_t* q = &f[((size_t)y * AW + x) * 3]; return std::max(q[0], std::max(q[1], q[2])) < 72; };
  while (std::fread(f.data(), 1, f.size(), p) == f.size()) {
    std::vector<float> g((size_t)CW * CH, 0.f);
    for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { float s = 0; int c = 0; for (int yy = y * AH / CH; yy < (y + 1) * AH / CH; yy += 2) for (int xx = x * AW / CW; xx < (x + 1) * AW / CW; xx += 2) { s += L(xx, yy); c++; } g[(size_t)y * CW + x] = c ? s / c : 0; }
    if (!small.empty()) { double d = 0; for (size_t i = 0; i < g.size(); i++) d += std::fabs(g[i] - small.back()[i]); diffs.push_back(d / g.size()); }
    small.push_back(g);
    if (n % 3 == 0) {                                                                // colours
      for (int y = 0; y < AH; y += 2) for (int x = 0; x < AW; x += 2) {
        const uint8_t* q = &f[((size_t)y * AW + x) * 3]; hist[((q[0] >> 4) << 8) | ((q[1] >> 4) << 4) | (q[2] >> 4)]++;
        float mx = std::max(q[0], std::max(q[1], q[2])) / 255.f, mn = std::min(q[0], std::min(q[1], q[2])) / 255.f; lum.push_back(L(x, y)); sat.push_back(mx > 0 ? (mx - mn) / mx : 0);
      }
    }
    if (n % 6 == 0) {
      for (int y = 1; y < AH - 1; y++) for (int x = 1; x < AW - 1; x++) {             // lines: short dark runs, measured across
        allPix++; if (!dark(x, y)) continue;
        const uint8_t* q = &f[((size_t)y * AW + x) * 3];
        if (!dark(x - 1, y)) { int k = 0; while (x + k < AW && dark(x + k, y)) k++; if (k <= 16) { int v = 0, y0 = y; while (y0 > 0 && dark(x, y0 - 1)) y0--; while (y0 + v < AH && dark(x, y0 + v)) v++; if (v > k * 2) { runs.push_back(k); inkPix += k; inkR += q[0]; inkG += q[1]; inkB += q[2]; } } }
        if (!dark(x, y - 1)) { int k = 0; while (y + k < AH && dark(x, y + k)) k++; if (k <= 16) { int v = 0, x0 = x; while (x0 > 0 && dark(x0 - 1, y)) x0--; while (x0 + v < AW && dark(x0 + v, y)) v++; if (v > k * 2) { runs.push_back(k); inkPix += k; inkR += q[0]; inkG += q[1]; inkB += q[2]; } } }
      }
      const int S = 4;                                                               // light: where does one colour get brighter?
      for (int y = 0; y + S < AH; y += 2) for (int x = 0; x + S < AW; x += 2) {
        if (dark(x, y)) continue;
        const uint8_t* a = &f[((size_t)y * AW + x) * 3]; float la = L(x, y), sa = a[0] + a[1] + a[2] + 1.f;
        for (int dir = 0; dir < 2; dir++) {
          int bx = x + (dir == 0 ? S : 0), by = y + (dir == 1 ? S : 0); if (dark(bx, by)) continue;
          const uint8_t* b = &f[((size_t)by * AW + bx) * 3]; float lb = L(bx, by), sb = b[0] + b[1] + b[2] + 1.f;
          float hue = std::fabs(a[0] / sa - b[0] / sb) + std::fabs(a[1] / sa - b[1] / sb) + std::fabs(a[2] / sa - b[2] / sb); if (hue > 0.10f) continue;      // not the same colour family
          float r = lb > la ? lb / std::max(la, 0.02f) : la / std::max(lb, 0.02f); if (r < 1.12f || r > 1.8f) continue;
          float sign = lb > la ? 1.f : -1.f; if (dir == 0) lightX += sign; else lightY += sign;
          float lm = L(x + (dir == 0 ? S / 2 : 0), y + (dir == 1 ? S / 2 : 0)), lo = std::min(la, lb), hi = std::max(la, lb), u = (lm - lo) / std::max(0.01f, hi - lo);
          if (u < 0.2f || u > 0.8f) hardSteps++; else softSteps++;
        }
      }
    }
    n++;
  }
  PCLOSE(p);
  if (n < 2) { std::fprintf(stderr, "no frames in %s\n", path.c_str()); return 1; }
  if (dur <= 0) dur = n / AFPS;

  // cuts: a jump in the small picture that is much bigger than usual
  // (movement changes the picture over many frames; a cut changes it in one)
  std::vector<Shot> shots; double start = 0;
  for (size_t i = 0; i < diffs.size(); i++) {
    double around = 0.004; for (int k = -3; k <= 3; k++) if (k != 0 && (long)i + k >= 0 && i + k < diffs.size()) around = std::max(around, diffs[i + k]);
    if (diffs[i] > 0.10 || (diffs[i] > 0.03 && diffs[i] > around * 2.5)) { double t = (i + 1) / AFPS; if (t - start >= 0.5) { shots.push_back({start, t}); start = t; } }
  }
  shots.push_back({start, dur});
  std::vector<double> lens; for (auto& s : shots) lens.push_back(s.t1 - s.t0);

  // palette: the fullest colour boxes, neighbours merged
  struct Col { double r, g, b, n; }; std::vector<Col> cols; double total = 0; for (double v : hist) total += v;
  std::vector<int> order(4096); for (int i = 0; i < 4096; i++) order[i] = i; std::sort(order.begin(), order.end(), [&](int a, int b) { return hist[a] > hist[b]; });
  for (int idx : order) {
    if (hist[idx] <= 0) break;
    double r = ((idx >> 8) & 15) * 17, g = ((idx >> 4) & 15) * 17, b = (idx & 15) * 17; bool merged = false;
    for (auto& c : cols) { double cr = c.r / c.n, cg = c.g / c.n, cb = c.b / c.n; if (std::fabs(cr - r) + std::fabs(cg - g) + std::fabs(cb - b) < 72) { c.r += r * hist[idx]; c.g += g * hist[idx]; c.b += b * hist[idx]; c.n += hist[idx]; merged = true; break; } }
    if (!merged && cols.size() < 40) cols.push_back({r * hist[idx], g * hist[idx], b * hist[idx], hist[idx]});
  }
  std::sort(cols.begin(), cols.end(), [](const Col& a, const Col& b) { return a.n > b.n; });

  // camera: inside a scene, compare frames half a second apart
  std::vector<double> zooms, pans; int still = 0, pairs = 0; const int step = (int)(AFPS / 2);
  for (auto& s : shots) {
    for (long a = (long)std::ceil(s.t0 * AFPS) + 1; a + step < (long)(s.t1 * AFPS) - 1 && a + step < (long)small.size(); a += step) {
      const std::vector<float>&A = small[a], &B = small[a + step]; double best = 1e18, bz = 1; int bdx = 0, bdy = 0;
      for (int zi = -8; zi <= 8; zi++) { double z = 1 + zi * 0.01;
        for (int dy = -5; dy <= 5; dy++) for (int dx = -5; dx <= 5; dx++) {
          double d = 0; int c = 0;
          for (int y = 4; y < CH - 4; y += 2) for (int x = 4; x < CW - 4; x += 2) { int sx = (int)std::lround(CW / 2.0 + (x - CW / 2.0) / z - dx), sy = (int)std::lround(CH / 2.0 + (y - CH / 2.0) / z - dy); if (sx < 0 || sy < 0 || sx >= CW || sy >= CH) continue; d += std::fabs(B[(size_t)y * CW + x] - A[(size_t)sy * CW + sx]); c++; }
          if (c < 50) continue;
          d = d / c + 0.0004 * (std::abs(zi) + std::abs(dx) + std::abs(dy));                  // prefer "no move" when nothing tells them apart
          if (d < best) { best = d; bz = z; bdx = dx; bdy = dy; }
        } }
      double zr = (bz - 1) * 2 * 100, pr = std::sqrt((double)bdx * bdx + bdy * bdy) / CW * 2 * 100; zooms.push_back(zr); pans.push_back(pr); pairs++; if (std::fabs(zr) < 1 && pr < 1) still++;
    }
  }
  std::vector<double> absZoom; for (double z : zooms) absZoom.push_back(std::fabs(z));

  // report
  say("## %s\n\n", path.c_str());
  say("- picture: %d x %d, %.3g frames per second, %.1f s\n", w, h, fps, dur);
  say("- scenes: %d, median length %.2f s, shortest %.2f s, longest %.2f s, first scene %.2f s\n", (int)shots.size(), median(lens), *std::min_element(lens.begin(), lens.end()), *std::max_element(lens.begin(), lens.end()), lens[0]);
  say("- cuts at (s):"); for (size_t i = 1; i < shots.size() && i < 60; i++) say(" %.2f", shots[i].t0); say("\n");
  say("- brightness: median %.2f (0 black .. 1 white), saturation: median %.2f\n", median(lum), median(sat));
  say("- palette (share of the picture):\n");
  double shown = 0; for (size_t i = 0; i < cols.size() && i < 10; i++) { const Col& c = cols[i]; double share = c.n / total * 100; if (share < 1.0) break; shown += share; say("  - #%02X%02X%02X  %4.1f %%\n", (int)std::lround(c.r / c.n), (int)std::lround(c.g / c.n), (int)std::lround(c.b / c.n), share); }
  say("  - these tones cover %.0f %% of the picture; many more small ones means soft gradients or texture\n", shown);
  if (runs.size() > 200) {
    double k = 1080.0 / AW, cnt = (double)runs.size();
    say("- line: colour #%02X%02X%02X, covers %.1f %% of the picture\n", (int)(inkR / cnt), (int)(inkG / cnt), (int)(inkB / cnt), inkPix / std::max(1.0, allPix) * 100);
    say("- line width at 1080 wide: thin lines about %.0f px, typical %.0f px, thick lines about %.0f px (measured in steps of %.0f px)\n", pct(runs, 0.20) * k, median(runs) * k, pct(runs, 0.85) * k, k);
  } else say("- line: no dark outlines found\n");
  if (hardSteps + softSteps > 500) {
    double ang = std::atan2(-lightY, -lightX) * 180 / 3.14159265; const char* side = std::fabs(lightX) < 0.25 * std::fabs(lightY) ? (lightY < 0 ? "above" : "below") : std::fabs(lightY) < 0.25 * std::fabs(lightX) ? (lightX < 0 ? "the left" : "the right") : lightY < 0 ? (lightX < 0 ? "upper left" : "upper right") : (lightX < 0 ? "lower left" : "lower right");
    say("- light: brighter towards %s (as a direction for Style.light: %.2f, %.2f; a weak hint, check on a frame)\n", side, -std::cos(ang * 3.14159265 / 180), -std::sin(ang * 3.14159265 / 180));
    say("- shading: %.0f %% of the steps between a tone and its shadow are hard edges (over 70 %% = toon shading, under 40 %% = soft gradients)\n", hardSteps / (hardSteps + softSteps) * 100);
  } else say("- light and shading: too few shaded areas to measure (flat colours)\n");
  if (pairs > 0) say("- camera: typical zoom %.1f %% per second, typical pan %.1f %% of the width per second, stands still %.0f %% of the time (%d samples)\n", median(absZoom), median(pans), 100.0 * still / pairs, pairs);
  else say("- camera: scenes too short to measure\n");
  say("\n");
  return 0;
}

int main(int argc, char** argv) {
  std::vector<std::string> videos; const char* outFile = nullptr;
  for (int i = 1; i < argc; i++) { if (std::string(argv[i]) == "-o" && i + 1 < argc) outFile = argv[++i]; else videos.push_back(argv[i]); }
  if (videos.empty()) { std::fprintf(stderr, "usage: measure video.mp4 [more videos ...] [-o numbers.md]\n"); return 1; }
  int bad = 0;
  for (auto& v : videos) { size_t mark = report.size(); if (measureOne(v)) { bad++; report.resize(mark); } }      // a video that failed leaves nothing half-said
  if (report.empty()) return 1;                               // nothing was measured: a file that is already there stays as it was
  if (deliver(report, outFile)) return 1;
  return bad ? 1 : 0;
}
