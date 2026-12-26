// toon_audio.h - sound made by code: effects, quiet music, and the mix with the voice.
// No samples, no libraries. Everything is 48 kHz. The voice file is read through FFmpeg.
#pragma once
#include "toon.h"
#include <cstdint>
#include <fstream>

#ifdef _WIN32
#define TOON_POPEN _popen
#define TOON_PCLOSE _pclose
#define TOON_NULL "NUL"
#else
#define TOON_POPEN popen
#define TOON_PCLOSE pclose
#define TOON_NULL "/dev/null"
#endif

namespace toon {
// A file name as one argument of a shell command. Nothing inside the name can run as a
// command: on macOS and Linux it goes into single quotes, on Windows into double quotes.
// A name that starts with "-" gets "./" in front, so FFmpeg does not read it as an option.
inline std::string shellArgPosix(std::string s) {
  if (!s.empty() && s[0] == '-') s = "./" + s;
  std::string o = "'";
  for (char ch : s) { if (ch == '\'') o += "'\\''"; else o += ch; }
  return o + "'";
}
// Windows: cmd.exe still fills in %NAME% inside double quotes, and a double quote would end
// the argument. Both cannot be made safe in every case, so such a name is refused (ok = false).
inline std::string shellArgWindows(std::string s, bool& ok) {
  ok = true;
  for (char ch : s) if (ch == '"' || ch == '%' || (unsigned char)ch < 32) ok = false;
  if (!ok) return "\"\"";
  if (!s.empty() && s[0] == '-') s = ".\\" + s;
  size_t tail = 0; while (tail < s.size() && s[s.size() - 1 - tail] == '\\') tail++;
  return "\"" + s + std::string(tail, '\\') + "\"";             // backslashes before the closing quote are doubled
}
inline std::string shellArg(const std::string& s) {
#ifdef _WIN32
  bool ok; std::string o = shellArgWindows(s, ok);
  if (!ok) std::fprintf(stderr, "the file name %s contains %% or a double quote; rename the file and try again\n", s.c_str());
  return o;
#else
  for (char ch : s) if ((unsigned char)ch < 32) { std::fprintf(stderr, "the file name contains a line break or a control character; rename the file and try again\n"); return "''"; }
  return shellArgPosix(s);
#endif
}
}  // namespace toon

namespace toon {

constexpr int SR = 48000;
typedef std::vector<float> Sound;                           // one channel

struct Rng {
  unsigned s; explicit Rng(unsigned seed = 1) : s(seed * 2654435761u + 12345u) {}
  float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xffffff) / 16777215.f; }      // 0..1
  float sym() { return next() * 2 - 1; }
};

// ---------------------------------------------------------------- building blocks
// Filter with low-pass, band-pass and high-pass output (state variable). q: 0.5 soft .. 8 ringing.
struct Filter {
  float low = 0, band = 0;
  float lp(float in, float hz, float q = 0.7f) { step(in, hz, q); return low; }
  float bp(float in, float hz, float q = 0.7f) { step(in, hz, q); return band; }
  float hp(float in, float hz, float q = 0.7f) { return step(in, hz, q); }
 private:
  float step(float in, float hz, float q) {
    float f = 2 * std::sin(PI * std::min(hz, SR * 0.16f) / SR), high = 0;
    for (int i = 0; i < 2; i++) { low += f * band; high = in - low - band / q; band += f * high; }
    return high;
  }
};
inline float decay(float t, float seconds) { return std::exp(-t / std::max(1e-4f, seconds) * 4.6f); }       // 1 at t = 0, about 0.01 at t = seconds
inline float attack(float t, float seconds) { return clamp01(t / std::max(1e-4f, seconds)); }
inline float hz(float midiNote) { return 440 * std::pow(2.f, (midiNote - 69) / 12); }

// Room sound: makes dry tones sit in a space. amount 0..1.
// Feedback delays followed by all-pass delays (a Schroeder reverb). The delay lengths are the
// tunings known from Freeverb by Jezar at Dreampoint, which is in the public domain.
inline Sound room(const Sound& in, float amount = 0.18f, float size = 1) {
  const int combs[4] = {1557, 1617, 1491, 1422}, alls[2] = {225, 556};
  Sound wet(in.size() + SR, 0.f); std::vector<Sound> buf;
  for (int k = 0; k < 4; k++) {
    int n = (int)(combs[k] * size * SR / 44100.f); Sound d(n, 0.f); int p = 0; float fb = 0.80f, damp = 0;
    for (size_t i = 0; i < wet.size(); i++) { float x = i < in.size() ? in[i] : 0, y = d[p]; damp = y * 0.7f + damp * 0.3f; d[p] = x + damp * fb; p = (p + 1) % n; wet[i] += y * 0.25f; }
  }
  for (int k = 0; k < 2; k++) {
    int n = (int)(alls[k] * size * SR / 44100.f); Sound d(n, 0.f); int p = 0;
    for (size_t i = 0; i < wet.size(); i++) { float y = d[p], x = wet[i]; d[p] = x + y * 0.5f; wet[i] = y - x * 0.5f; p = (p + 1) % n; }
  }
  for (size_t i = 0; i < wet.size(); i++) wet[i] = wet[i] * amount + (i < in.size() ? in[i] : 0);
  return wet;
}

// ---------------------------------------------------------------- sound effects
namespace sfx {
// air moving past: a camera move, a fast arm, a cut. bright 0 dull .. 1 sharp.
inline Sound whoosh(float seconds = 0.45f, float bright = 0.5f, unsigned seed = 1) {
  int n = (int)(seconds * SR); Sound s(n); Rng r(seed); Filter f, g;
  for (int i = 0; i < n; i++) {
    float u = (float)i / n, env = std::pow(std::sin(PI * u), 1.6f), centre = lerp(260, 900 + 2600 * bright, std::sin(PI * std::pow(u, 0.8f)));
    s[i] = g.lp(f.bp(r.sym(), centre, 1.1f), 5200) * env * 0.9f;
  }
  return s;
}
// something soft and heavy lands: a step, a sack, a lid
inline Sound thud(float weight = 0.6f, unsigned seed = 2) {
  int n = (int)(0.40f * SR); Sound s(n); Rng r(seed); Filter f; float ph = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR, fr = lerp(150, 46, clamp01(t / 0.09f)) * (1.25f - 0.5f * weight); ph += 2 * PI * fr / SR;
    s[i] = std::sin(ph) * decay(t, 0.16f + 0.20f * weight) * 0.9f + f.lp(r.sym(), 1400) * decay(t, 0.035f) * 0.5f;
  }
  return s;
}
// a hard little contact: a hook, a key, a coin on wood
inline Sound click(float pitch = 1, unsigned seed = 3) {
  int n = (int)(0.12f * SR); Sound s(n); Rng r(seed); Filter f; float p1 = 0, p2 = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR; p1 += 2 * PI * 2100 * pitch / SR; p2 += 2 * PI * 3370 * pitch / SR;
    s[i] = (std::sin(p1) * 0.5f + std::sin(p2) * 0.3f) * decay(t, 0.05f) + f.hp(r.sym(), 3000) * decay(t, 0.008f) * 0.6f;
  }
  return s;
}
// wood knocked: a frame against a wall, a door, a table
inline Sound knock(float pitch = 1, unsigned seed = 4) {
  int n = (int)(0.25f * SR); Sound s(n); Rng r(seed); Filter f, g; float ph = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR; ph += 2 * PI * 210 * pitch / SR;
    float hit = r.sym() * decay(t, 0.012f);
    s[i] = f.bp(hit, 420 * pitch, 5) * 1.6f + g.bp(hit, 1130 * pitch, 6) * 0.7f + std::sin(ph) * decay(t, 0.07f) * 0.35f;
  }
  return s;
}
// a small bright bell: an idea, a reveal, a coin
inline Sound ding(float note = 84, float seconds = 1.2f) {
  int n = (int)(seconds * SR); Sound s(n); const float part[5] = {1, 2.76f, 5.40f, 8.93f, 13.3f}, amp[5] = {1, 0.45f, 0.25f, 0.12f, 0.06f}; float f0 = hz(note);
  for (int i = 0; i < n; i++) { float t = (float)i / SR, v = 0; for (int k = 0; k < 5; k++) v += std::sin(2 * PI * f0 * part[k] * t) * amp[k] * decay(t, seconds / (1 + k * 0.9f)); s[i] = v * 0.35f * attack(t, 0.002f); }
  return s;
}
// cloth or paper moving: a coat, a page, a sack
inline Sound rustle(float seconds = 0.5f, unsigned seed = 5) {
  int n = (int)(seconds * SR); Sound s(n); Rng r(seed); Filter f; float grain = 0; int hold = 0;
  for (int i = 0; i < n; i++) {
    float u = (float)i / n; if (hold-- <= 0) { grain = r.next() * r.next(); hold = 200 + (int)(r.next() * 1800); }
    s[i] = f.hp(r.sym(), 1800 + 2500 * grain, 0.8f) * grain * std::sin(PI * u) * 0.7f;
  }
  return s;
}
// a quick cartoon pop: something appears
inline Sound pop(float pitch = 1) {
  int n = (int)(0.10f * SR); Sound s(n); float ph = 0;
  for (int i = 0; i < n; i++) { float t = (float)i / SR; ph += 2 * PI * lerp(900, 320, clamp01(t / 0.05f)) * pitch / SR; s[i] = std::sin(ph) * decay(t, 0.06f) * attack(t, 0.002f) * 0.8f; }
  return s;
}
// a low swell that ends at the cut: tension before a turn
inline Sound riser(float seconds = 1.2f, unsigned seed = 6) {
  int n = (int)(seconds * SR); Sound s(n); Rng r(seed); Filter f; float ph = 0;
  for (int i = 0; i < n; i++) {
    float u = (float)i / n; ph += 2 * PI * lerp(70, 180, u * u) / SR;
    s[i] = (f.bp(r.sym(), lerp(300, 2400, u * u), 1.5f) * 0.6f + std::sin(ph) * 0.35f) * u * u * (1 - seg(u, 0.97, 0.03));
  }
  return s;
}
}  // namespace sfx

// ---------------------------------------------------------------- music
// A plucked string (it starts as noise in a short loop and rings out), the most natural tone that fits in a few lines.
inline Sound pluck(float note, float seconds, float bright = 0.5f, unsigned seed = 1) {
  int n = (int)(seconds * SR); Sound s(n); float f0 = hz(note); int len = std::max(2, (int)(SR / f0)); Sound d(len); Rng r(seed); Filter f;
  for (int i = 0; i < len; i++) d[i] = f.lp(r.sym(), 900 + 5000 * bright);
  int p = 0; float keep = 0.996f - 0.0025f * (note > 72 ? 1 : 0);
  for (int i = 0; i < n; i++) { int q = (p + 1) % len; float y = d[p]; d[p] = (d[p] + d[q]) * 0.5f * keep; s[i] = y * (1 - seg(i, n - 0.02 * SR, 0.02 * SR)); p = q; }
  return s;
}
inline Sound softBass(float note, float seconds) {
  int n = (int)(seconds * SR); Sound s(n); float f0 = hz(note);
  for (int i = 0; i < n; i++) { float t = (float)i / SR; s[i] = (std::sin(2 * PI * f0 * t) + 0.25f * std::sin(4 * PI * f0 * t)) * attack(t, 0.015f) * decay(t, seconds * 1.6f) * (1 - seg(t, seconds - 0.04, 0.04)) * 0.5f; }
  return s;
}
inline void addTo(Sound& dst, const Sound& src, double at, float gain = 1) {
  long o = (long)std::llround(at * SR); if (o < 0) o = 0;
  if (dst.size() < (size_t)o + src.size()) dst.resize((size_t)o + src.size(), 0.f);
  for (size_t i = 0; i < src.size(); i++) dst[(size_t)o + i] += src[i] * gain;
}
struct MusicStyle {
  float bpm = 96;
  int key = 57;                               // MIDI note of the key (57 = A)
  bool minor = true;
  std::vector<int> chords = {0, 5, 3, 4};     // steps of the scale, one bar each (0 = home)
  float bright = 0.45f;
  unsigned seed = 7;
};
// Quiet background music: plucked broken chords over a soft bass. It is written to stay under a voice.
inline Sound music(double seconds, const MusicStyle& m = MusicStyle()) {
  const int major[7] = {0, 2, 4, 5, 7, 9, 11}, minor[7] = {0, 2, 3, 5, 7, 8, 10}; const int* scale = m.minor ? minor : major;
  auto note = [&](int degree) { int oct = degree >= 0 ? degree / 7 : -((6 - degree) / 7); int d = ((degree % 7) + 7) % 7; return (float)(m.key + oct * 12 + scale[d]); };
  double beat = 60.0 / m.bpm, bar = beat * 4; Sound out((size_t)(seconds * SR), 0.f); Rng r(m.seed);
  const int pattern[8] = {0, 2, 4, 2, 7, 4, 2, 4};          // chord tones, in eighth notes
  for (int b = 0; b * bar < seconds; b++) {
    int root = m.chords[b % m.chords.size()];
    addTo(out, softBass(note(root) - 12, (float)(bar * 0.95)), b * bar, 0.26f);
    for (int e = 0; e < 8; e++) {
      if (e % 2 == 1 && r.next() < 0.25f) continue;        // leave some off-beats out so it breathes
      double t = b * bar + e * beat / 2 + (e % 2 ? 0.012 : 0) + r.sym() * 0.004;
      addTo(out, pluck(note(root + pattern[e]), (float)(beat * 2.2), m.bright, m.seed + b * 8 + e), t, (e == 0 ? 0.50f : 0.34f) * (0.85f + 0.15f * r.next()));
    }
  }
  out.resize((size_t)(seconds * SR));
  Sound wet = room(out, 0.22f, 1.2f); wet.resize(out.size());
  for (size_t i = 0; i < wet.size(); i++) { double t = (double)i / SR; wet[i] *= attack((float)t, 0.6f) * (1 - seg(t, seconds - 1.2, 1.2)); }
  return wet;
}

// ---------------------------------------------------------------- mix
inline float peakOf(const Sound& s) { float p = 0; for (float v : s) p = std::max(p, std::fabs(v)); return p; }
inline float loudnessOf(const Sound& s) {                    // level of the loud parts (silence does not count)
  std::vector<float> blocks; const int n = SR / 10;
  for (size_t i = 0; i + n <= s.size(); i += n) { double e = 0; for (int k = 0; k < n; k++) e += s[i + k] * s[i + k]; blocks.push_back((float)std::sqrt(e / n)); }
  if (blocks.empty()) return 0;
  std::sort(blocks.begin(), blocks.end());
  double e = 0; size_t a = blocks.size() / 2; for (size_t i = a; i < blocks.size(); i++) e += blocks[i]; return (float)(e / (blocks.size() - a));
}
// Reads any sound file as one channel at 48 kHz. Empty if FFmpeg cannot read it.
inline Sound readAudio(const std::string& path) {
  std::string cmd = "ffmpeg -nostdin -v error -i " + shellArg(path) + " -f f32le -ac 1 -ar 48000 -";
#ifdef _WIN32
  FILE* p = TOON_POPEN(cmd.c_str(), "rb");
#else
  FILE* p = TOON_POPEN(cmd.c_str(), "r");
#endif
  Sound s; if (!p) return s; float buf[4096]; size_t n;
  while ((n = std::fread(buf, sizeof(float), 4096, p)) > 0) s.insert(s.end(), buf, buf + n);
  TOON_PCLOSE(p); return s;
}
inline bool writeWav(const std::string& path, const Sound& left, const Sound& right) {
  std::ofstream f(path, std::ios::binary); if (!f) return false;
  uint32_t n = (uint32_t)std::min(left.size(), right.size()), bytes = n * 4;
  auto u32 = [&](uint32_t v) { f.put((char)(v & 255)); f.put((char)((v >> 8) & 255)); f.put((char)((v >> 16) & 255)); f.put((char)((v >> 24) & 255)); };
  auto u16 = [&](uint32_t v) { f.put((char)(v & 255)); f.put((char)((v >> 8) & 255)); };
  f.write("RIFF", 4); u32(36 + bytes); f.write("WAVEfmt ", 8); u32(16); u16(1); u16(2); u32(SR); u32(SR * 4); u16(4); u16(16); f.write("data", 4); u32(bytes);
  for (uint32_t i = 0; i < n; i++) { u16((uint16_t)(int16_t)std::lround(clampf(left[i], -1, 1) * 32767)); u16((uint16_t)(int16_t)std::lround(clampf(right[i], -1, 1) * 32767)); }
  return (bool)f;
}

// The sound of one short. Times are seconds from the start of the short.
struct Mix {
  Sound voice, music, fxL, fxR;
  float musicLevel = 0.16f;        // music against the voice (voice = 1). Clearly quieter: 0.10 .. 0.20
  float fxLevel = 0.45f;           // effects against the voice
  void setVoice(const Sound& v) { voice = v; }
  void setMusic(const Sound& m) { music = m; }
  // pan: -1 left .. 1 right
  void fx(const Sound& s, double at, float gain = 1, float pan = 0) { addTo(fxL, s, at, gain * std::sqrt(0.5f * (1 - pan))); addTo(fxR, s, at, gain * std::sqrt(0.5f * (1 + pan))); }
  // voice in the middle and loudest, music pulled down further while the voice speaks
  bool write(const std::string& wavPath, double seconds) const {
    size_t n = (size_t)(seconds * SR); Sound L(n, 0.f), R(n, 0.f);
    float vl = loudnessOf(voice), vGain = vl > 1e-5f ? 0.20f / vl : 0;
    float lift = voice.empty() ? 3 : 1;                                                // no voice yet: bring the rest up so it can be judged
    float ml = loudnessOf(music), mGain = ml > 1e-5f ? 0.20f * musicLevel * lift / ml : 0;
    float fp = std::max(peakOf(fxL), peakOf(fxR)), fGain = fp > 1e-5f ? std::min(1.f, 0.9f * fxLevel / fp) : 0;
    float env = 0;
    for (size_t i = 0; i < n; i++) {
      float v = i < voice.size() ? voice[i] * vGain : 0;
      env = std::max(std::fabs(v), env * (1 - 1.f / (0.35f * SR)));                    // follows the voice, lets go slowly
      float duck = 1 - 0.55f * clamp01(env / 0.08f);
      float m = i < music.size() ? music[i] * mGain * (voice.empty() ? 1 : duck) : 0;
      L[i] = v + m + (i < fxL.size() ? fxL[i] * fGain : 0); R[i] = v + m + (i < fxR.size() ? fxR[i] * fGain : 0);
    }
    for (size_t i = 0; i < n; i++) { L[i] = std::tanh(L[i] * 1.1f) * 0.89f; R[i] = std::tanh(R[i] * 1.1f) * 0.89f; }     // soft ceiling, never clips
    return writeWav(wavPath, L, R);
  }
};

}  // namespace toon
