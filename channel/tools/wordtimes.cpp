// wordtimes.cpp - a start time for every word, without any speech software.
//
//   wordtimes estimate story.txt [words per second]     no recording yet: timing guessed from the text (default 2.8)
//   wordtimes align voice.wav story.txt                 fits the words of the text to the recording
//
// Writes one line per word: "start end word" (seconds). Add -o to write a file:
//   wordtimes align voice.wav story.txt -o words.txt
//
// How align works: it finds the pauses in the recording, matches them to the places where the
// text most likely pauses (full stops first, then commas), and spreads the words between two
// pauses by their length in syllables. Good to about a fifth of a second, enough for captions
// and cuts. A speech recogniser is more exact (see tools/word_times.py).
//
// build: g++ -std=c++17 -O2 wordtimes.cpp -o wordtimes
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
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

struct W { std::string text; double weight = 1, pauseAfter = 0, t0 = 0, t1 = 0; int stop = 0; };     // stop: 2 sentence end, 1 comma


// Reads a text file as UTF-8. Editors on Windows like to add a mark at the start or save as UTF-16; both are handled.
static std::string readText(const std::string& path) {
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

static std::vector<W> readStory(const char* path) {
  { std::ifstream probe(path); if (!probe) { std::fprintf(stderr, "cannot read %s\n", path); std::exit(1); } }
  std::istringstream f(readText(path)); std::vector<W> out; std::string line;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (!line.empty() && line[0] == '#') continue;                     // lines starting with # are notes, not spoken
    std::istringstream is(line); std::string w;
    while (is >> w) {
      W x; x.text = w; int syll = 0, digits = 0; bool inVowel = false, any = false;
      for (size_t i = 0; i < w.size(); i++) {
        unsigned char c = w[i];
        if (c >= '0' && c <= '9') { digits++; inVowel = false; any = true; continue; }
        bool v = std::string("aeiouyAEIOUY").find((char)c) != std::string::npos || c == 0xC3;      // 0xC3 starts ä ö ü é and friends
        if (c == 0xC3) i++;
        if (v && !inVowel) syll++;
        inVowel = v; if (std::isalnum(c) || c >= 0x80) any = true;
      }
      if (!any) continue;                                                // a lone dash or quote
      x.weight = std::max(1.0, syll + digits * 1.5) + 0.6;                 // a spoken digit is long: "1911" is about six syllables
      char last = w.back(); if (last == '"' || last == '\'' || last == ')') last = w.size() > 1 ? w[w.size() - 2] : last;
      x.stop = (last == '.' || last == '!' || last == '?') ? 2 : (last == ',' || last == ':' || last == ';') ? 1 : 0;
      { std::string low; for (char ch : w) low += (char)std::tolower((unsigned char)ch);                 // "St. Louis": no sentence ends here
        for (const char* ab : {"st.", "mr.", "mrs.", "ms.", "dr.", "prof.", "no.", "nr.", "vs.", "jr.", "sr.", "mt.", "ca.", "str."}) if (low == ab) x.stop = 0; }
      out.push_back(x);
    }
  }
  if (out.empty()) { std::fprintf(stderr, "%s has no words\n", path); std::exit(1); }
  return out;
}
static std::string lines(const std::vector<W>& w) { std::string o; char b[64]; for (auto& x : w) { std::snprintf(b, sizeof b, "%.2f %.2f ", x.t0, x.t1); o += b; o += x.text; o += "\n"; } return o; }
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

int main(int argc0, char** argv0) {
  std::vector<char*> args; const char* outFile = nullptr;
  for (int i = 0; i < argc0; i++) { if (std::string(argv0[i]) == "-o" && i + 1 < argc0) outFile = argv0[++i]; else args.push_back(argv0[i]); }
  int argc = (int)args.size(); char** argv = args.data();
  std::string mode = argc > 1 ? argv[1] : "";
  if (mode == "estimate" && argc >= 3) {
    std::vector<W> w = readStory(argv[2]); double wps = argc > 3 ? std::atof(argv[3]) : 2.8, sum = 0; if (wps <= 0) wps = 2.8;
    for (auto& x : w) sum += x.weight;
    double speech = w.size() / wps, t = 0.15;
    for (auto& x : w) { double d = speech * x.weight / sum; x.t0 = t; x.t1 = t + d * 0.92; t += d + (x.stop == 2 ? 0.32 : x.stop == 1 ? 0.14 : 0); }
    if (deliver(lines(w), outFile)) return 1;
    std::fprintf(stderr, "%d words, about %.1f s at %.1f words per second (guessed, no recording)\n", (int)w.size(), w.back().t1, wps); return 0;
  }
  if (mode != "align" || argc < 4) { std::fprintf(stderr, "usage: wordtimes estimate story.txt [words per second] [-o words.txt]\n       wordtimes align voice.wav story.txt [-o words.txt]\n"); return 1; }

  // the recording as one channel, 16 kHz
  std::string cmd = "ffmpeg -nostdin -v error -i " + shellArg(argv[2]) + " -f f32le -ac 1 -ar 16000 -";
  FILE* p = POPEN(cmd.c_str(), RB); if (!p) { std::fprintf(stderr, "cannot start ffmpeg\n"); return 1; }
  std::vector<float> a; float buf[4096]; size_t n; while ((n = std::fread(buf, sizeof(float), 4096, p)) > 0) a.insert(a.end(), buf, buf + n);
  PCLOSE(p);
  if (a.size() < 1600) { std::fprintf(stderr, "could not read sound from %s\n", argv[2]); return 1; }
  std::vector<W> w = readStory(argv[3]);

  // loudness every 10 ms
  const int hop = 160, win = 400; std::vector<float> e;
  for (size_t i = 0; i + win <= a.size(); i += hop) { double s = 0; for (int k = 0; k < win; k++) s += a[i + k] * a[i + k]; e.push_back((float)std::sqrt(s / win)); }
  std::vector<float> sorted = e; std::sort(sorted.begin(), sorted.end());
  float floor = sorted[sorted.size() * 15 / 100], loud = sorted[sorted.size() * 95 / 100], thr = std::max(floor * 3.0f, loud * 0.08f);
  std::vector<char> on(e.size()); for (size_t i = 0; i < e.size(); i++) on[i] = e[i] > thr;
  auto fillRuns = [&](char value, int maxLen) {                          // removes runs of `value` shorter than maxLen frames
    for (size_t i = 0; i < on.size();) { size_t j = i; while (j < on.size() && on[j] == on[i]) j++; if (on[i] == value && (int)(j - i) < maxLen && i > 0 && j < on.size()) for (size_t k = i; k < j; k++) on[k] = !value; i = j; }
  };
  fillRuns(0, 18); fillRuns(1, 6);                                      // gaps under 0.18 s are not pauses, blips under 0.06 s are not speech
  struct Region { double t0, t1; }; std::vector<Region> reg;
  for (size_t i = 0; i < on.size();) { size_t j = i; while (j < on.size() && on[j] == on[i]) j++; if (on[i]) reg.push_back({i * 0.01, j * 0.01 + 0.015}); i = j; }
  if (reg.empty()) { std::fprintf(stderr, "no speech found in the recording\n"); return 1; }

  // word boundaries on a clock that only runs while somebody speaks
  double speech = 0; for (auto& r : reg) speech += r.t1 - r.t0;
  double sum = 0; for (auto& x : w) sum += x.weight;
  int N = (int)w.size(), K = (int)reg.size() - 1;                       // K pauses
  std::vector<double> bound(N + 1, 0); for (int i = 0; i < N; i++) bound[i + 1] = bound[i] + speech * w[i].weight / sum;
  std::vector<double> pauseLen(K); for (int k = 0; k < K; k++) pauseLen[k] = reg[k + 1].t0 - reg[k].t1;
  // every pause gets a word boundary: the words between two pauses should need about as long as
  // the speech between them lasts, and a pause rather falls after a full stop or a comma
  std::vector<int> cutAfter(K, 0);
  if (K > 0 && N > 1) {
    if (K > N - 1) { std::fprintf(stderr, "more pauses than words: is this the right text?\n"); K = N - 1; }
    const double INF = 1e18; const int REACH = 80;                       // longest stretch of words without a pause
    std::vector<double> piece(K + 1); for (int k = 0; k <= K; k++) piece[k] = reg[k].t1 - reg[k].t0;
    std::vector<std::vector<double>> cost(K, std::vector<double>(N, INF)); std::vector<std::vector<int>> from(K, std::vector<int>(N, -1));
    auto bonus = [&](int k, int j) { return (w[j - 1].stop == 2 ? 0.40 : w[j - 1].stop == 1 ? 0.18 : 0) * std::min(1.5, pauseLen[k] / 0.3); };
    for (int j = 1; j < N; j++) cost[0][j] = std::fabs(piece[0] - bound[j]) - bonus(0, j);
    for (int k = 1; k < K; k++) for (int j = k + 1; j < N; j++) {
      for (int i = std::max(k, j - REACH); i < j; i++) { if (cost[k - 1][i] >= INF) continue; double c = cost[k - 1][i] + std::fabs(piece[k] - (bound[j] - bound[i])); if (c < cost[k][j]) { cost[k][j] = c; from[k][j] = i; } }
      if (cost[k][j] < INF) cost[k][j] -= bonus(k, j);
    }
    int j = -1; double best = INF;
    for (int q = K; q < N; q++) { if (cost[K - 1][q] >= INF) continue; double c = cost[K - 1][q] + std::fabs(piece[K] - (bound[N] - bound[q])); if (c < best) { best = c; j = q; } }
    if (j < 0) { std::fprintf(stderr, "could not fit the text to the pauses: is this the right text?\n"); return 1; }
    for (int k = K - 1; k >= 0; k--) { cutAfter[k] = j; j = from[k][j]; }
  }
  // spread the words between two pauses over the speech between them
  int first = 0;
  for (int k = 0; k <= K; k++) {
    int last = k < K ? cutAfter[k] : N; double t0 = reg[k].t0, t1 = reg[k].t1, part = 0;
    for (int i = first; i < last; i++) part += w[i].weight;
    double t = t0; for (int i = first; i < last; i++) { double d = (t1 - t0) * w[i].weight / part; w[i].t0 = t; w[i].t1 = t + d; t += d; }
    first = last;
  }
  if (deliver(lines(w), outFile)) return 1;
  std::fprintf(stderr, "%d words in %.1f s of speech, %d pauses, %.1f words per second (fitted to the pauses, not recognised)\n", N, speech, K, N / speech);
  return 0;
}
