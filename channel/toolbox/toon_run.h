// toon_run.h - turns scenes into a video.
// Include this one file; it brings the whole toolbox. A short is a list of scenes; each scene
// draws one frame for a given time. run() renders stills, drafts and the final video, one file
// per scene, on all processor cores, and pipes the frames to FFmpeg.
//
//   short still 3.2 out/still.png        one frame at second 3.2
//   short contact out/contact.jpg        three small frames of every scene on one sheet
//   short character out/sheet.png [2]    the character sheet (of the second figure, ...)
//   short draft                          half size, fast: out/draft.mp4
//   short render                         full size: out/short.mp4
//   short scene 4 [--draft]              only scene 4 again, then joins everything
//   short audio                          only the sound: out/audio.wav
//   short curves out/curves.png          the easing curves as a picture
//   short info                           scenes, times, slowest camera moment
// options: --threads N   --no-captions   --no-sound
#pragma once
#include "toon_audio.h"
#include "toon_figure.h"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <thread>

namespace toon {

struct Frame {
  double t = 0;        // seconds since the scene started
  double T = 0;        // seconds since the short started
  double dur = 0;      // length of the scene
};
struct Scene {
  std::string name; double start = 0, end = 0;
  CamPath cam;                                               // key times are seconds since the scene started
  std::function<void(Canvas&, const Frame&)> draw;
};

struct Short {
  int width = 1080, height = 1920; double fps = 24;
  Style style;
  std::vector<Scene> scenes;
  Captions captions; bool showCaptions = true;
  std::string voiceFile;                                     // the recording; empty = no voice yet
  std::function<void(Mix&, double seconds)> sound;           // adds music and effects
  std::function<void(Canvas&)> sheet;                        // draws the character sheet (1920 x 1080)
  std::vector<std::function<void(Canvas&)>> moreSheets;      // further figures: `character out.png 2` shows the second sheet
  void addSheet(const Figure& fig) { auto f = [fig](Canvas& c) { drawSheet(c, fig); }; if (!sheet) sheet = f; else moreSheets.push_back(f); }
  std::string outDir = "out";

  // Loads "start end word" lines. Returns false if the file is missing.
  bool loadWords(const std::string& path) { captions.words = toon::loadWords(path); captions.build(); return !captions.words.empty(); }
  // The moment a word is spoken: word("trunk"), or a few words in a row when one is not unique:
  // word("He was"). Whole words, case and punctuation ignored. Cut and act on these.
  double word(const std::string& what, int nth = 0) const {
    int i = findWord(captions.words, what, nth);
    if (i < 0) { std::fprintf(stderr, "word(\"%s\"): not in the words file, using 0\n", what.c_str()); return 0; }
    return captions.words[i].t0;
  }
  double wordsEnd() const { return captions.words.empty() ? 0 : captions.words.back().t1; }
  // Adds a scene that starts at `start` and lasts until the next one starts.
  Scene& cut(const std::string& name, double start, std::function<void(Canvas&, const Frame&)> draw) {
    scenes.push_back(Scene{name, start, start, CamPath(), std::move(draw)}); return scenes.back();
  }
  // Call after the last cut(): sets where every scene ends. `end` = length of the short.
  void finish(double end) {
    std::stable_sort(scenes.begin(), scenes.end(), [](const Scene& a, const Scene& b) { return a.start < b.start; });
    for (size_t i = 0; i < scenes.size(); i++) scenes[i].end = i + 1 < scenes.size() ? scenes[i + 1].start : end;
    captions.breaks.clear(); for (size_t i = 1; i < scenes.size(); i++) captions.breaks.push_back(scenes[i].start);      // a caption does not hang over a cut
    captions.build();
  }
  double duration() const { return scenes.empty() ? 0 : scenes.back().end; }
};

namespace detail {
inline std::string q(const std::string& s) { return shellArg(s); }      // a file name, safe inside a shell command
inline FILE* openPipe(const std::string& cmd) {
#ifdef _WIN32
  return TOON_POPEN(cmd.c_str(), "wb");
#else
  return TOON_POPEN(cmd.c_str(), "w");
#endif
}
inline bool haveFfmpeg() { return std::system("ffmpeg -version > " TOON_NULL " 2>&1") == 0; }
inline int sceneAt(const Short& s, double T) { for (size_t i = 0; i < s.scenes.size(); i++) if (T < s.scenes[i].end) return (int)i; return (int)s.scenes.size() - 1; }

inline void renderFrame(const Short& s, int sceneIndex, double T, Image& im, bool withCaptions) {
  Canvas c(im, (float)s.width, (float)s.height); c.style = s.style; c.clear(BLACK);
  const Scene& sc = s.scenes[sceneIndex]; Frame f; f.T = T; f.t = T - sc.start; f.dur = sc.end - sc.start;
  c.cam = sc.cam.keys.empty() ? Cam{s.width / 2.f, s.height / 2.f, 1, 0} : sc.cam.at(f.t);
  c.layer(1); if (sc.draw) sc.draw(c, f);
  c.clips.clear(); c.saved.clear(); c.pass = 0;
  if (withCaptions) s.captions.draw(c, T);
}

// frames n0..n1-1 of the short (frame n is time n / fps), rendered on `threads` cores and written in order
inline bool renderRange(const Short& s, int sceneIndex, long n0, long n1, int W, int H, FILE* out, int threads, bool withCaptions) {
  threads = std::max(1, threads); std::vector<Image> slot(threads, Image(W, H));
  for (long base = n0; base < n1; base += threads) {
    long count = std::min<long>(threads, n1 - base); std::vector<std::thread> pool;
    for (long k = 0; k < count; k++) pool.emplace_back([&, k] { renderFrame(s, sceneIndex, (base + k) / s.fps, slot[k], withCaptions); });
    for (auto& t : pool) t.join();
    for (long k = 0; k < count; k++) if (std::fwrite(slot[k].px.data(), 1, slot[k].px.size(), out) != slot[k].px.size()) return false;
  }
  return true;
}
inline std::string encoder(int W, int H, double fps, bool draft, const std::string& file) {
  char b[512];
  std::snprintf(b, sizeof b, "ffmpeg -nostdin -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -r %g -i - -an -c:v libx264 -preset %s -crf %d -pix_fmt yuv420p -movflags +faststart ",
                W, H, fps, draft ? "veryfast" : "medium", draft ? 23 : 16);
  return std::string(b) + q(file);
}
inline std::string sceneFile(const Short& s, int i, bool draft) {
  char b[64]; std::snprintf(b, sizeof b, "scene_%02d.mp4", i + 1);
  return s.outDir + (draft ? "/draft_scenes/" : "/scenes/") + b;
}
inline void frameRange(const Short& s, int i, long& n0, long& n1) {
  n0 = (long)std::ceil(s.scenes[i].start * s.fps - 1e-6); n1 = (long)std::ceil(s.scenes[i].end * s.fps - 1e-6);
}
inline bool renderScene(const Short& s, int i, bool draft, int threads, bool withCaptions) {
  int W = draft ? s.width / 2 : s.width, H = draft ? s.height / 2 : s.height; W -= W % 2; H -= H % 2;
  long n0, n1; frameRange(s, i, n0, n1); if (n1 <= n0) return true;
  std::string file = sceneFile(s, i, draft); std::filesystem::create_directories(std::filesystem::path(file).parent_path());
  auto t0 = std::chrono::steady_clock::now();
  FILE* p = openPipe(encoder(W, H, s.fps, draft, file)); if (!p) { std::fprintf(stderr, "cannot start ffmpeg\n"); return false; }
  bool ok = renderRange(s, i, n0, n1, W, H, p, threads, withCaptions); ok = (TOON_PCLOSE(p) == 0) && ok;
  double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  std::printf("scene %2d  %-18s %5.2f s  %4ld frames  %s in %.1f s\n", i + 1, s.scenes[i].name.c_str(), s.scenes[i].end - s.scenes[i].start, n1 - n0, ok ? "done" : "FAILED", sec);
  std::fflush(stdout); return ok;
}
inline bool makeAudio(const Short& s, const std::string& wav) {
  Mix mix;
  if (!s.voiceFile.empty()) {
    if (!std::filesystem::exists(s.voiceFile)) std::printf("voice: %s not found, mixing without a voice\n", s.voiceFile.c_str());
    else { mix.setVoice(readAudio(s.voiceFile)); std::printf("voice: %s, %.2f s\n", s.voiceFile.c_str(), mix.voice.size() / (double)SR); }
  }
  if (s.sound) s.sound(mix, s.duration());
  if (mix.voice.empty() && mix.music.empty() && mix.fxL.empty()) return false;
  std::filesystem::create_directories(std::filesystem::path(wav).parent_path());
  return mix.write(wav, s.duration());
}
// joins the scene files and adds the sound
inline bool join(const Short& s, bool draft, bool withSound) {
  std::string dir = s.outDir + (draft ? "/draft_scenes" : "/scenes"), list = dir + "/list.txt", silent = dir + "/joined.mp4", out = s.outDir + (draft ? "/draft.mp4" : "/short.mp4");
  { std::ofstream f(list); for (size_t i = 0; i < s.scenes.size(); i++) { long n0, n1; frameRange(s, (int)i, n0, n1); if (n1 <= n0) continue; char b[64]; std::snprintf(b, sizeof b, "file 'scene_%02d.mp4'\n", (int)i + 1); f << b; } }
  if (std::system(("ffmpeg -nostdin -v error -y -f concat -safe 0 -i " + q(list) + " -c copy -movflags +faststart " + q(silent)).c_str()) != 0) { std::fprintf(stderr, "joining the scenes failed\n"); return false; }
  std::string wav = s.outDir + "/audio.wav"; bool sound = withSound && makeAudio(s, wav);
  std::error_code ec;
  if (sound) {
    if (std::system(("ffmpeg -nostdin -v error -y -i " + q(silent) + " -i " + q(wav) + " -c:v copy -c:a aac -b:a 192k -shortest -movflags +faststart " + q(out)).c_str()) != 0) { std::fprintf(stderr, "adding the sound failed\n"); return false; }
    std::filesystem::remove(silent, ec);
  } else { std::filesystem::remove(out, ec); std::filesystem::rename(silent, out, ec); }
  std::printf("%s  %.2f s  %s\n", out.c_str(), s.duration(), sound ? "with sound" : "no sound");
  return true;
}
inline bool writeStill(const Image& im, const std::string& file) {
  std::filesystem::path dir = std::filesystem::path(file).parent_path(); if (!dir.empty()) std::filesystem::create_directories(dir);
  char b[256]; std::snprintf(b, sizeof b, "ffmpeg -nostdin -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -i - -frames:v 1 -q:v 3 ", im.w, im.h);
  FILE* p = openPipe(std::string(b) + q(file)); if (!p) return false;
  std::fwrite(im.px.data(), 1, im.px.size(), p); return TOON_PCLOSE(p) == 0;
}
}  // namespace detail

inline int run(Short& s, int argc, char** argv) {
  using namespace detail;
  std::vector<std::string> a; int threads = (int)std::thread::hardware_concurrency(); bool caps = s.showCaptions, draft = false, sound = true, half = false;
  for (int i = 1; i < argc; i++) {
    std::string v = argv[i];
    if (v == "--threads" && i + 1 < argc) threads = std::atoi(argv[++i]);
    else if (v == "--no-captions") caps = false; else if (v == "--no-sound") sound = false;
    else if (v == "--draft") draft = true; else if (v == "--half") half = true; else a.push_back(v);
  }
  if (threads < 1) threads = 1;
  const std::string cmd = a.empty() ? "" : a[0];
  if (cmd.empty() || cmd == "help") {
    std::printf("usage: %s still <seconds> <out.png> [--half] | contact <out.jpg> | character <out.png> [number] | curves <out.png> | draft | render | scene <number> [--draft] | audio | info\n"
                "options: --threads N  --no-captions  --no-sound\n", argv[0]);
    return cmd.empty() ? 1 : 0;
  }
  if (cmd == "curves") {
    if (a.size() < 2) { std::fprintf(stderr, "curves <out.png>\n"); return 1; }
    struct E { const char* name; EaseFn fn; }; const E list[12] = {{"linear", ease::linear}, {"inQuad", ease::inQuad}, {"outQuad", ease::outQuad}, {"inOutCubic", ease::inOutCubic}, {"inCubic", ease::inCubic}, {"outCubic", ease::outCubic},
      {"inOutSine", ease::inOutSine}, {"inBack", ease::inBack}, {"outBack", ease::outBack}, {"outElastic", ease::outElastic}, {"outBounce", ease::outBounce}, {"spring", [](float u) { return ease::spring(u); }}};
    Image im(1920, 1080); Canvas c(im, 1920, 1080); c.style = s.style; c.clear(rgb(0xF3EDE2)); const Color ink = s.style.ink, soft = mix(rgb(0xF3EDE2), ink, 0.18f);
    drawText(c, "Easing curves: time runs to the right, the value goes up", 70, 90, 46, ink);
    for (int i = 0; i < 12; i++) {
      float x0 = 70 + (i % 6) * 300, y0 = 190 + (i / 6) * 440, w = 250, h = 250;
      c.fill(roundRect(x0 - 16, y0 - 70, w + 32, h + 150, 18), soft); c.stroke(segment({x0, y0 + h}, {x0 + w, y0 + h}), 3, ink); c.stroke(segment({x0, y0}, {x0, y0 + h}), 3, ink);
      c.stroke(segment({x0, y0}, {x0 + w, y0}), 2, alpha(ink, 0.25f));
      std::vector<Vec2> pts; for (int k = 0; k <= 60; k++) { float u = k / 60.f; pts.push_back({x0 + u * w, y0 + h - list[i].fn(u) * h}); }
      Path line; line.moveTo(pts[0].x, pts[0].y); for (size_t k = 1; k < pts.size(); k++) line.lineTo(pts[k].x, pts[k].y);
      c.stroke(line, 9, rgb(0xD9503F)); drawText(c, list[i].name, x0 + w / 2, y0 + h + 58, 34, ink, 0.5f);
    }
    return writeStill(im, a[1]) ? 0 : 1;
  }
  if (s.scenes.empty() && cmd != "character") { std::fprintf(stderr, "this short has no scenes\n"); return 1; }
  if (cmd == "info") {
    std::printf("%d x %d, %g frames per second, %.2f s, %d scenes, %d words in %d caption groups\n", s.width, s.height, s.fps, s.duration(), (int)s.scenes.size(), (int)s.captions.words.size(), (int)s.captions.groups.size());
    for (size_t i = 0; i < s.scenes.size(); i++) {
      const Scene& sc = s.scenes[i]; double d = sc.end - sc.start; float slow = 1e9f; double at = 0;
      if (sc.cam.keys.size() >= 2) { for (double t = 0.02; t < d - 0.02; t += 0.04) { float v = sc.cam.speed(t); if (v < slow) { slow = v; at = t; } } }
      std::printf("scene %2d  %-18s %6.2f - %6.2f  (%.2f s)", (int)i + 1, sc.name.c_str(), sc.start, sc.end, d);
      if (sc.cam.keys.size() >= 2) std::printf("  slowest camera %.0f px/s at %.2f s%s", slow, at, slow < 8 ? "  <- stands still" : ""); else std::printf("  no camera move");
      std::printf("%s\n", d > 3.5 ? "  <- long scene" : d < 1.2 ? "  <- short scene" : "");
    }
    return 0;
  }
  if (cmd == "audio") { std::string wav = s.outDir + "/audio.wav"; if (!makeAudio(s, wav)) { std::fprintf(stderr, "no sound to write (no voice file, no sound function)\n"); return 1; } std::printf("%s\n", wav.c_str()); return 0; }
  if (!haveFfmpeg()) { std::fprintf(stderr, "ffmpeg was not found. Install FFmpeg and make sure `ffmpeg -version` works in this terminal.\n"); return 1; }
  if (cmd == "still") {
    if (a.size() < 3) { std::fprintf(stderr, "still <seconds> <out.png>\n"); return 1; }
    double T = std::atof(a[1].c_str()); int k = half ? 2 : 1; Image im(s.width / k, s.height / k);
    renderFrame(s, sceneAt(s, T), T, im, caps); return writeStill(im, a[2]) ? 0 : 1;
  }
  if (cmd == "character") {
    if (!s.sheet) { std::fprintf(stderr, "this short has no character sheet\n"); return 1; }
    int which = a.size() > 2 ? std::atoi(a[2].c_str()) : 1, count = 1 + (int)s.moreSheets.size();
    if (a.size() < 2 || which < 1 || which > count) { std::fprintf(stderr, "character <out.png> [1..%d]\n", count); return 1; }
    Image im(1920, 1080); Canvas c(im, 1920, 1080); c.style = s.style;
    if (which == 1) s.sheet(c); else s.moreSheets[which - 2](c);
    return writeStill(im, a[1]) ? 0 : 1;
  }
  if (cmd == "contact") {
    if (a.size() < 2) { std::fprintf(stderr, "contact <out.jpg>\n"); return 1; }
    int W = s.width / 4, H = s.height / 4; W -= W % 2; H -= H % 2; int n = (int)s.scenes.size() * 3, cols = std::min(n, n <= 12 ? 6 : 9), rows = (n + cols - 1) / cols;
    std::filesystem::path dir = std::filesystem::path(a[1]).parent_path(); if (!dir.empty()) std::filesystem::create_directories(dir);
    char b[256]; std::snprintf(b, sizeof b, "ffmpeg -nostdin -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -i - -vf tile=%dx%d:padding=6:margin=6 -frames:v 1 -q:v 3 ", W, H, cols, rows);
    FILE* p = openPipe(std::string(b) + q(a[1])); if (!p) return 1; Image im(W, H);
    for (size_t i = 0; i < s.scenes.size(); i++) for (double u : {0.12, 0.5, 0.88}) { double T = lerp((float)s.scenes[i].start, (float)s.scenes[i].end, (float)u); renderFrame(s, (int)i, T, im, caps); std::fwrite(im.px.data(), 1, im.px.size(), p); }
    return TOON_PCLOSE(p) == 0 ? 0 : 1;
  }
  if (cmd == "draft") draft = true;
  if (cmd == "draft" || cmd == "render") {
    auto t0 = std::chrono::steady_clock::now(); std::printf("%s, %d threads\n", draft ? "draft (half size)" : "full size", threads);
    for (size_t i = 0; i < s.scenes.size(); i++) if (!renderScene(s, (int)i, draft, threads, caps)) return 1;
    if (!join(s, draft, sound)) return 1;
    std::printf("total %.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); return 0;
  }
  if (cmd == "scene") {
    int n = a.size() > 1 ? std::atoi(a[1].c_str()) : 0; if (n < 1 || n > (int)s.scenes.size()) { std::fprintf(stderr, "scene <1..%d>\n", (int)s.scenes.size()); return 1; }
    if (!renderScene(s, n - 1, draft, threads, caps)) return 1;
    for (size_t i = 0; i < s.scenes.size(); i++) { long n0, n1; frameRange(s, (int)i, n0, n1); if (n1 > n0 && !std::filesystem::exists(sceneFile(s, (int)i, draft))) { std::printf("scene %d has no file yet, not joining\n", (int)i + 1); return 0; } }
    return join(s, draft, sound) ? 0 : 1;
  }
  std::fprintf(stderr, "unknown command: %s\n", cmd.c_str()); return 1;
}

}  // namespace toon
