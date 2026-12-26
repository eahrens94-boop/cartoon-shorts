// toon.h - a small 2D cartoon renderer in one header.
// C++17, standard library only. Everything is drawn as vector shapes, so a camera
// move or a half-size draft is only a different transform and stays sharp.
//
//   colours and maths ......... Color, Vec2, Xf, lerp, clamp01
//   easing .................... ease::outCubic, ease::outBack, ease::spring, tween()
//   shapes .................... circle, ellipse, rect, roundRect, polygon, capsule, blob, curve
//   canvas .................... fill, stroke, line, part (outline + toon shading), outlined, shadow, clip
//   camera .................... Cam, CamPath (every move starts at the speed the last one ended with)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

namespace toon {

// ---------------------------------------------------------------- maths
constexpr float PI = 3.14159265358979f;
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float clamp01(float v) { return clampf(v, 0, 1); }
inline float lerp(float a, float b, float u) { return a + (b - a) * u; }
inline float rad(float degrees) { return degrees * PI / 180; }

struct Vec2 {
  float x = 0, y = 0;
  Vec2() {}
  Vec2(float x_, float y_) : x(x_), y(y_) {}
  Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
  Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
  Vec2 operator*(float s) const { return {x * s, y * s}; }
};
inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float length(Vec2 a) { return std::sqrt(dot(a, a)); }
inline Vec2 lerp(Vec2 a, Vec2 b, float u) { return a + (b - a) * u; }
inline Vec2 normalize(Vec2 a) { float l = length(a); return l > 1e-6f ? a * (1 / l) : Vec2(0, 0); }
inline Vec2 fromAngle(float degrees, float len = 1) { return {std::cos(rad(degrees)) * len, std::sin(rad(degrees)) * len}; }

// ---------------------------------------------------------------- colour
struct Color { float r = 0, g = 0, b = 0, a = 1; };
inline Color rgb(unsigned hex, float alpha = 1) {            // rgb(0xF2B84B)
  return {((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f, alpha};
}
inline Color mix(Color a, Color b, float u) {
  return {lerp(a.r, b.r, u), lerp(a.g, b.g, u), lerp(a.b, b.b, u), lerp(a.a, b.a, u)};
}
inline Color alpha(Color c, float a) { c.a *= a; return c; }
const Color WHITE{1, 1, 1, 1}, BLACK{0, 0, 0, 1};

// ---------------------------------------------------------------- easing
// Every function maps 0..1 to 0..1 (outBack, outElastic and spring go past 1 on the way).
namespace ease {
inline float linear(float u) { return u; }
// (back, elastic and bounce are the curves known from Robert Penner's easing equations)
inline float inQuad(float u) { return u * u; }
inline float outQuad(float u) { return 1 - (1 - u) * (1 - u); }
inline float inOutQuad(float u) { return u < .5f ? 2 * u * u : 1 - 2 * (1 - u) * (1 - u); }
inline float inCubic(float u) { return u * u * u; }
inline float outCubic(float u) { float v = 1 - u; return 1 - v * v * v; }
inline float inOutCubic(float u) { return u < .5f ? 4 * u * u * u : 1 - 4 * (1 - u) * (1 - u) * (1 - u); }
inline float inOutSine(float u) { return 0.5f - 0.5f * std::cos(PI * u); }
inline float smooth(float u) { return u * u * (3 - 2 * u); }
inline float inBack(float u) { const float s = 1.70158f; return u * u * ((s + 1) * u - s); }
inline float outBack(float u) { const float s = 1.70158f; float v = u - 1; return 1 + v * v * ((s + 1) * v + s); }
inline float outElastic(float u) {
  if (u <= 0) return 0;
  if (u >= 1) return 1;
  return std::pow(2.f, -10 * u) * std::sin((u * 10 - 0.75f) * (2 * PI / 3)) + 1;
}
inline float outBounce(float u) {
  const float n = 7.5625f, d = 2.75f;
  if (u < 1 / d) return n * u * u;
  if (u < 2 / d) { u -= 1.5f / d; return n * u * u + 0.75f; }
  if (u < 2.5f / d) { u -= 2.25f / d; return n * u * u + 0.9375f; }
  u -= 2.625f / d; return n * u * u + 0.984375f;
}
// Overshoot, then settle: the "bounce" for a change of expression or a pop-in.
// bounces = how many swings, damping = how fast they die (higher = calmer).
inline float spring(float u, float bounces = 1.5f, float damping = 5.5f) {
  if (u <= 0) return 0;
  if (u >= 1) return 1;
  float tail = std::exp(-damping) * std::cos(2 * PI * bounces);          // remove the small step at u = 1
  return 1 - (std::exp(-damping * u) * std::cos(2 * PI * bounces * u) - tail * u);
}
}  // namespace ease

typedef float (*EaseFn)(float);
// 0 before t0, 1 after t0 + dur
inline float seg(double t, double t0, double dur) { return dur <= 0 ? (t >= t0 ? 1.f : 0.f) : clamp01((float)((t - t0) / dur)); }
// value that goes from a to b between t0 and t0 + dur with the given easing
inline float tween(double t, double t0, double dur, float a, float b, EaseFn fn = ease::inOutCubic) { return lerp(a, b, fn(seg(t, t0, dur))); }
// smooth, repeatable noise between -1 and 1: idle sway, breathing, hand-held drift
inline float noise1(float x, unsigned seed = 0) {
  auto h = [&](int i) { unsigned n = (unsigned)i * 374761393u + seed * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; return ((n ^ (n >> 16)) & 0xffff) / 32767.5f - 1; };
  int i = (int)std::floor(x); float f = x - i; return lerp(h(i), h(i + 1), ease::smooth(f));
}

// ---------------------------------------------------------------- transform
struct Xf {                                   // x' = a x + c y + e,  y' = b x + d y + f
  float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
  Vec2 apply(Vec2 p) const { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
  float unit() const { return std::sqrt(std::fabs(a * d - b * c)); }       // length of one local unit in pixels
};
inline Xf operator*(const Xf& m, const Xf& n) {       // n first, then m
  return {m.a * n.a + m.c * n.b, m.b * n.a + m.d * n.b, m.a * n.c + m.c * n.d, m.b * n.c + m.d * n.d,
          m.a * n.e + m.c * n.f + m.e, m.b * n.e + m.d * n.f + m.f};
}
inline Xf xfTranslate(float x, float y) { return {1, 0, 0, 1, x, y}; }
inline Xf xfScale(float sx, float sy) { return {sx, 0, 0, sy, 0, 0}; }
inline Xf xfRotate(float degrees) { float c = std::cos(rad(degrees)), s = std::sin(rad(degrees)); return {c, s, -s, c, 0, 0}; }

// ---------------------------------------------------------------- paths
struct Path {
  struct Cmd { char op; Vec2 p[3]; };          // M move, L line, Q quadratic, C cubic, Z close
  std::vector<Cmd> cmds;
  Path& moveTo(float x, float y) { cmds.push_back({'M', {{x, y}, {}, {}}}); return *this; }
  Path& lineTo(float x, float y) { cmds.push_back({'L', {{x, y}, {}, {}}}); return *this; }
  Path& quadTo(float cx, float cy, float x, float y) { cmds.push_back({'Q', {{cx, cy}, {x, y}, {}}}); return *this; }
  Path& cubicTo(float c1x, float c1y, float c2x, float c2y, float x, float y) { cmds.push_back({'C', {{c1x, c1y}, {c2x, c2y}, {x, y}}}); return *this; }
  Path& close() { cmds.push_back({'Z', {}}); return *this; }
  Path& add(const Path& o) { cmds.insert(cmds.end(), o.cmds.begin(), o.cmds.end()); return *this; }
  Path transformed(const Xf& m) const { Path r = *this; for (auto& c : r.cmds) for (auto& p : c.p) p = m.apply(p); return r; }
};

inline Path ellipse(float cx, float cy, float rx, float ry, float rotDegrees = 0) {
  const float k = 0.5522848f; Path p;
  p.moveTo(rx, 0).cubicTo(rx, k * ry, k * rx, ry, 0, ry).cubicTo(-k * rx, ry, -rx, k * ry, -rx, 0)
   .cubicTo(-rx, -k * ry, -k * rx, -ry, 0, -ry).cubicTo(k * rx, -ry, rx, -k * ry, rx, 0).close();
  return p.transformed(xfTranslate(cx, cy) * xfRotate(rotDegrees));
}
inline Path circle(float cx, float cy, float r) { return ellipse(cx, cy, r, r); }
inline Path rect(float x, float y, float w, float h) { Path p; p.moveTo(x, y).lineTo(x + w, y).lineTo(x + w, y + h).lineTo(x, y + h).close(); return p; }
inline Path roundRect(float x, float y, float w, float h, float r) {
  r = std::min(r, std::min(w, h) / 2); const float k = 0.5522848f * r; Path p;
  p.moveTo(x + r, y).lineTo(x + w - r, y).cubicTo(x + w - r + k, y, x + w, y + r - k, x + w, y + r)
   .lineTo(x + w, y + h - r).cubicTo(x + w, y + h - r + k, x + w - r + k, y + h, x + w - r, y + h)
   .lineTo(x + r, y + h).cubicTo(x + r - k, y + h, x, y + h - r + k, x, y + h - r)
   .lineTo(x, y + r).cubicTo(x, y + r - k, x + r - k, y, x + r, y).close();
  return p;
}
inline Path polygon(std::initializer_list<Vec2> pts) {
  Path p; bool first = true;
  for (Vec2 q : pts) { if (first) p.moveTo(q.x, q.y); else p.lineTo(q.x, q.y); first = false; }
  return p.close();
}
// A limb: two circles (radius ra at a, rb at b) and the skin between them.
inline Path capsule(Vec2 a, Vec2 b, float ra, float rb) {
  Vec2 d = b - a; float L = length(d);
  if (L < 1e-3f || L <= std::fabs(ra - rb)) return circle(ra >= rb ? a.x : b.x, ra >= rb ? a.y : b.y, std::max(ra, rb));
  float base = std::atan2(d.y, d.x), off = std::acos(clampf((ra - rb) / L, -1, 1));
  Path p; const int N = 14;
  for (int i = 0; i <= N; i++) { float an = base + off + (2 * PI - 2 * off) * i / N; Vec2 q = a + Vec2(std::cos(an), std::sin(an)) * ra; if (i == 0) p.moveTo(q.x, q.y); else p.lineTo(q.x, q.y); }
  for (int i = 0; i <= N; i++) { float an = base - off + (2 * off) * i / N; Vec2 q = b + Vec2(std::cos(an), std::sin(an)) * rb; p.lineTo(q.x, q.y); }
  return p.close();
}
// A smooth closed shape through the given points (tension 0 = corners, 1 = very round).
inline Path blob(const std::vector<Vec2>& q, float tension = 1) {
  Path p; int n = (int)q.size(); if (n < 3) return p; float k = tension / 6;
  p.moveTo(q[0].x, q[0].y);
  for (int i = 0; i < n; i++) {
    Vec2 p0 = q[(i + n - 1) % n], p1 = q[i], p2 = q[(i + 1) % n], p3 = q[(i + 2) % n];
    Vec2 c1 = p1 + (p2 - p0) * k, c2 = p2 - (p3 - p1) * k;
    p.cubicTo(c1.x, c1.y, c2.x, c2.y, p2.x, p2.y);
  }
  return p.close();
}
// A smooth open line through the given points (for stroke() and line()).
inline Path curve(const std::vector<Vec2>& q, float tension = 1) {
  Path p; int n = (int)q.size(); if (n < 2) return p; float k = tension / 6;
  p.moveTo(q[0].x, q[0].y);
  for (int i = 0; i + 1 < n; i++) {
    Vec2 p0 = q[std::max(0, i - 1)], p1 = q[i], p2 = q[i + 1], p3 = q[std::min(n - 1, i + 2)];
    Vec2 c1 = p1 + (p2 - p0) * k, c2 = p2 - (p3 - p1) * k;
    p.cubicTo(c1.x, c1.y, c2.x, c2.y, p2.x, p2.y);
  }
  return p;
}
inline Path segment(Vec2 a, Vec2 b) { Path p; p.moveTo(a.x, a.y).lineTo(b.x, b.y); return p; }

// ---------------------------------------------------------------- picture and rasteriser
struct Image {
  int w = 0, h = 0; std::vector<uint8_t> px;                 // RGB, 8 bit
  Image() {}
  Image(int w_, int h_) : w(w_), h(h_), px((size_t)w_ * h_ * 3, 0) {}
};

struct Contour { std::vector<Vec2> pts; bool closed = false; };

inline void flatten(const Path& path, const Xf& m, std::vector<Contour>& out, float tol = 0.2f) {
  Vec2 cur, start; Contour* c = nullptr;
  auto begin = [&](Vec2 p) { out.emplace_back(); c = &out.back(); c->pts.push_back(p); cur = start = p; };
  for (const auto& cmd : path.cmds) {
    if (cmd.op == 'M') { begin(m.apply(cmd.p[0])); continue; }
    if (cmd.op == 'Z') { if (c) { c->closed = true; cur = start; c = nullptr; } continue; }
    if (!c) begin(cur);
    if (cmd.op == 'L') { cur = m.apply(cmd.p[0]); c->pts.push_back(cur); }
    else if (cmd.op == 'Q') {
      Vec2 p1 = m.apply(cmd.p[0]), p2 = m.apply(cmd.p[1]); Vec2 dd = cur - p1 * 2 + p2;
      int n = (int)std::ceil(std::sqrt(length(dd) / (4 * tol))); n = std::max(1, std::min(n, 200));
      for (int i = 1; i <= n; i++) { float t = (float)i / n, u = 1 - t; c->pts.push_back(cur * (u * u) + p1 * (2 * u * t) + p2 * (t * t)); }
      cur = p2;
    } else if (cmd.op == 'C') {
      Vec2 p1 = m.apply(cmd.p[0]), p2 = m.apply(cmd.p[1]), p3 = m.apply(cmd.p[2]);
      float dd = std::max(length(cur - p1 * 2 + p2), length(p1 - p2 * 2 + p3));
      int n = (int)std::ceil(std::sqrt(0.75f * dd / tol)); n = std::max(1, std::min(n, 300));
      for (int i = 1; i <= n; i++) { float t = (float)i / n, u = 1 - t; c->pts.push_back(cur * (u * u * u) + p1 * (3 * u * u * t) + p2 * (3 * u * t * t) + p3 * (t * t * t)); }
      cur = p3;
    }
  }
}

// Coverage (0..1 per pixel) of something that was drawn, limited to a box of the picture.
struct Mask {
  int x0 = 0, y0 = 0, w = 0, h = 0; std::vector<float> v;
  bool empty() const { return w <= 0 || h <= 0; }
  float at(int x, int y) const { x -= x0; y -= y0; return (x < 0 || y < 0 || x >= w || y >= h) ? 0.f : v[(size_t)y * w + x]; }
};

// margin > 0 lets the mask reach that far beyond the picture (needed to shade shapes the picture edge cuts off)
inline Mask maskFor(const std::vector<Contour>& cs, float grow, int W, int H, int margin = 0) {
  float minx = 1e9f, miny = 1e9f, maxx = -1e9f, maxy = -1e9f;
  for (auto& c : cs) for (Vec2 p : c.pts) { minx = std::min(minx, p.x); miny = std::min(miny, p.y); maxx = std::max(maxx, p.x); maxy = std::max(maxy, p.y); }
  Mask m; if (minx > maxx) return m;
  int ax = std::max(-margin, (int)std::floor(minx - grow - 1)), ay = std::max(-margin, (int)std::floor(miny - grow - 1));
  int bx = std::min(W + margin, (int)std::ceil(maxx + grow + 1)), by = std::min(H + margin, (int)std::ceil(maxy + grow + 1));
  if (bx <= ax || by <= ay) return m;
  m.x0 = ax; m.y0 = ay; m.w = bx - ax; m.h = by - ay; m.v.assign((size_t)m.w * m.h, 0.f);
  return m;
}

// Exact area coverage of the filled contours. Overlapping pieces join; a contour that
// runs the other way round cuts a hole (that is how the letters "o" and "a" work).
//
// How it works: an edge that climbs by h covers everything to its right by h. Every edge is
// cut into pieces that each stay inside one pixel. The pixel a piece is in gets h times the
// share of that pixel lying right of the piece, the pixel after it gets the rest of h, and a
// running sum along the row carries h on to all pixels further right.
inline void fillInto(Mask& m, const std::vector<Contour>& cs) {
  if (m.empty()) return;
  static thread_local std::vector<float> sums;
  const int W = m.w, H = m.h, stride = W + 2;                 // two spare cells per row, so a piece at the right border has room
  sums.assign((size_t)stride * H, 0.f);
  auto addEdge = [&](Vec2 from, Vec2 to) {
    from.x -= m.x0; from.y -= m.y0; to.x -= m.x0; to.y -= m.y0;
    float turn = 1;                                           // +1 for an edge that runs down the picture, -1 for one that runs up
    if (from.y > to.y) { std::swap(from, to); turn = -1; }
    if (to.y == from.y || to.y <= 0 || from.y >= H) return;
    const float run = (to.x - from.x) / (to.y - from.y);      // x per y
    const float top = std::max(from.y, 0.f), bottom = std::min(to.y, (float)H);
    for (int line = (int)top; line < H && (float)line < bottom; line++) {
      const float ya = std::max(top, (float)line), yb = std::min(bottom, (float)line + 1);
      if (yb <= ya) continue;
      // the part of the edge inside this line of pixels, kept inside the mask
      float xa = clampf(from.x + (ya - from.y) * run, 0, (float)W), xb = clampf(from.x + (yb - from.y) * run, 0, (float)W);
      if (xa > xb) std::swap(xa, xb);
      const float climb = (yb - ya) * turn, span = xb - xa;
      float* row = sums.data() + (size_t)line * stride;
      int cell = (int)xa;
      if (xb <= (float)cell + 1) {                            // stays in one pixel
        const float mid = (xa + xb) * 0.5f - cell;
        row[cell] += climb * (1 - mid); row[cell + 1] += climb * mid;
        continue;
      }
      for (; (float)cell < xb; cell++) {                      // crosses several pixels: one piece per pixel
        const float left = std::max(xa, (float)cell), right = std::min(xb, (float)cell + 1);
        const float h = climb * (right - left) / span, mid = (left + right) * 0.5f - cell;
        row[cell] += h * (1 - mid); row[cell + 1] += h * mid;
      }
    }
  };
  for (auto& c : cs) { size_t n = c.pts.size(); if (n < 3) continue; for (size_t i = 0; i < n; i++) addEdge(c.pts[i], c.pts[(i + 1) % n]); }
  for (int y = 0; y < H; y++) {
    const float* row = sums.data() + (size_t)y * stride; float* out = m.v.data() + (size_t)y * W; float total = 0;
    for (int x = 0; x < W; x++) { total += row[x]; const float cover = std::min(1.f, std::fabs(total)); if (cover > out[x]) out[x] = cover; }
  }
}

// A line of round brush stamps along the contours. r0 and r1 are the brush radius at the start
// and the end; swell = true makes the line thin at both ends and r0 thick in the middle.
inline void strokeInto(Mask& m, const std::vector<Contour>& cs, float r0, float r1, bool swell = false) {
  if (m.empty()) return;
  for (auto& c : cs) {
    size_t n = c.pts.size(); if (n == 0) continue;
    size_t segs = c.closed ? n : n - 1; float total = 0;
    for (size_t i = 0; i < segs; i++) total += length(c.pts[(i + 1) % n] - c.pts[i]);
    auto radius = [&](float u) { if (c.closed) return r0; return swell ? r0 * (0.30f + 0.70f * std::sin(PI * clamp01(u))) : lerp(r0, r1, u); };
    auto stamp = [&](Vec2 a, Vec2 b, float ra, float rb) {
      float R = std::max(ra, rb) + 1;
      int ax = std::max(m.x0, (int)std::floor(std::min(a.x, b.x) - R)), bx = std::min(m.x0 + m.w, (int)std::ceil(std::max(a.x, b.x) + R));
      int ay = std::max(m.y0, (int)std::floor(std::min(a.y, b.y) - R)), by = std::min(m.y0 + m.h, (int)std::ceil(std::max(a.y, b.y) + R));
      Vec2 d = b - a; float L2 = dot(d, d);
      for (int y = ay; y < by; y++) {
        float* o = m.v.data() + (size_t)(y - m.y0) * m.w - m.x0;
        for (int x = ax; x < bx; x++) {
          Vec2 p(x + 0.5f, y + 0.5f); float t = L2 > 1e-9f ? clamp01(dot(p - a, d) / L2) : 0;
          float cov = lerp(ra, rb, t) - length(p - (a + d * t)) + 0.5f;
          if (cov > o[x]) o[x] = std::min(1.f, cov);
        }
      }
    };
    if (segs == 0) { stamp(c.pts[0], c.pts[0], r0, r0); continue; }
    float run = 0;
    for (size_t i = 0; i < segs; i++) {
      Vec2 a = c.pts[i], b = c.pts[(i + 1) % n]; float L = length(b - a);
      int pieces = std::max(1, (int)std::ceil(L / 24));                  // short pieces keep the boxes small
      for (int k = 0; k < pieces; k++) {
        float u0 = (float)k / pieces, u1 = (float)(k + 1) / pieces;
        float ra = radius(total > 0 ? (run + L * u0) / total : 0), rb = radius(total > 0 ? (run + L * u1) / total : 0);
        stamp(lerp(a, b, u0), lerp(a, b, u1), ra, rb);
      }
      run += L;
    }
  }
}

// ---------------------------------------------------------------- paint
struct Paint {
  int kind = 0;                 // 0 flat, 1 linear, 2 radial
  Color c0, c1; Vec2 p0, p1;    // linear: from p0 to p1; radial: centre p0, radius = distance to p1
  int steps = 0;                // 0 = smooth, n = n hard bands (toon)
  Paint() {}
  Paint(Color c) : c0(c), c1(c) {}
};
inline Paint linear(Vec2 from, Color a, Vec2 to, Color b, int steps = 0) { Paint p; p.kind = 1; p.c0 = a; p.c1 = b; p.p0 = from; p.p1 = to; p.steps = steps; return p; }
inline Paint radial(Vec2 centre, float radius, Color inner, Color outer, int steps = 0) { Paint p; p.kind = 2; p.c0 = inner; p.c1 = outer; p.p0 = centre; p.p1 = centre + Vec2(radius, 0); p.steps = steps; return p; }

// ---------------------------------------------------------------- look
struct Style {
  Color ink = rgb(0x1E1A26);          // line colour
  float outer = 9;                    // line around a whole figure, in the figure's own units
  float inner = 3.5f;                 // lines inside a figure
  Vec2 light = {-0.62f, -0.78f};      // direction towards the light (here: upper left)
  float shadeDepth = 0.17f;           // width of the shadow step, as a share of the part's size
  float shadeDark = 0.76f;            // shadow tone = base x this ...
  Color shadeTint = rgb(0x3A2E6B);    // ... pulled a little towards this
  float shadeTintAmount = 0.16f;
  float lightDepth = 0.055f;          // width of the light step (0 = none)
  float lightAmount = 0.26f;          // light tone = base mixed this far towards lightTint
  Color lightTint = rgb(0xFFF6DC);
  Color groundShadow = rgb(0x1E1A26, 0.30f);
};
inline Color shadeTone(const Style& s, Color base) {
  Color d{base.r * s.shadeDark, base.g * s.shadeDark, base.b * s.shadeDark, base.a};
  Color t = mix(d, s.shadeTint, s.shadeTintAmount); t.a = base.a; return t;
}
inline Color lightTone(const Style& s, Color base) { Color t = mix(base, s.lightTint, s.lightAmount); t.a = base.a; return t; }

// ---------------------------------------------------------------- camera
struct Cam { float x = 540, y = 960, zoom = 1, rot = 0; };      // x, y = the point of the scene in the middle of the picture

// A camera that never stands still. Give it key frames; between them it moves on a smooth
// curve, and each move starts with the speed the one before ended with.
struct CamPath {
  struct Key { double t; Cam c; };
  std::vector<Key> keys;
  CamPath& key(double t, float x, float y, float zoom = 1, float rot = 0) { keys.push_back({t, Cam{x, y, zoom, rot}}); return *this; }
  Cam at(double t) const {
    int n = (int)keys.size(); if (n == 0) return Cam(); if (n == 1) return keys[0].c;
    int i = 0; while (i + 2 < n && t > keys[i + 1].t) i++;
    const Key &k0 = keys[std::max(0, i - 1)], &k1 = keys[i], &k2 = keys[i + 1], &k3 = keys[std::min(n - 1, i + 2)];
    double h = k2.t - k1.t; if (h <= 0) return k1.c;
    float u = (float)((t - k1.t) / h);                                   // may run past 0..1: the camera keeps drifting
    auto val = [](const Cam& c, int f) { return f == 0 ? c.x : f == 1 ? c.y : f == 2 ? std::log(c.zoom) : c.rot; };
    auto slope = [&](const Key& a, const Key& b, int f) { return b.t > a.t ? (float)((val(b.c, f) - val(a.c, f)) / (b.t - a.t)) : 0.f; };
    float out[4];
    for (int f = 0; f < 4; f++) {
      float m1 = (i == 0) ? slope(k1, k2, f) : slope(k0, k2, f), m2 = (i + 2 >= n) ? slope(k1, k2, f) : slope(k1, k3, f);
      float p1 = val(k1.c, f), p2 = val(k2.c, f), u2 = u * u, u3 = u2 * u;
      if (u < 0) { out[f] = p1 + m1 * (float)(t - k1.t); continue; }       // before the first key: keep the starting speed
      if (u > 1) { out[f] = p2 + m2 * (float)(t - k2.t); continue; }       // after the last key: keep drifting
      out[f] = (2 * u3 - 3 * u2 + 1) * p1 + (u3 - 2 * u2 + u) * (float)h * m1 + (-2 * u3 + 3 * u2) * p2 + (u3 - u2) * (float)h * m2;
    }
    return Cam{out[0], out[1], std::exp(out[2]), out[3]};
  }
  // how fast the picture moves at time t, in pixels per second at the edge of a 1080 wide frame
  float speed(double t) const {
    const double h = 0.01; Cam a = at(t - h), b = at(t + h), c = at(t);
    float vx = (b.x - a.x) * c.zoom, vy = (b.y - a.y) * c.zoom, vz = std::log(b.zoom / a.zoom) * 960;
    return std::sqrt(vx * vx + vy * vy + vz * vz) / (float)(2 * h);
  }
};

// ---------------------------------------------------------------- canvas
struct Canvas {
  Image* img = nullptr;
  Style style;
  Xf base;                         // design pixels (1080 x 1920) to picture pixels: the draft is base = half size
  Xf xf;                           // current transform
  Cam cam;                         // camera of this frame (set by the runner)
  float designW = 1080, designH = 1920;
  std::vector<Xf> saved;
  std::vector<Mask> clips;
  int pass = 0;                    // 1 while outlined() collects the thick outer line

  explicit Canvas(Image& im, float dw = 1080, float dh = 1920) : img(&im), designW(dw), designH(dh) {
    base = xfScale(im.w / dw, im.h / dh); xf = base;
  }

  // ---- transforms (they nest: what you call last is applied to the shape first)
  void save() { saved.push_back(xf); }
  void restore() { if (!saved.empty()) { xf = saved.back(); saved.pop_back(); } }
  void translate(float x, float y) { xf = xf * xfTranslate(x, y); }
  void scale(float s) { xf = xf * xfScale(s, s); }
  void scale(float sx, float sy) { xf = xf * xfScale(sx, sy); }
  void rotate(float degrees) { xf = xf * xfRotate(degrees); }
  // Picture coordinates without camera: captions, titles.
  void screen() { xf = base; }
  // Scene coordinates seen through the camera. depth 1 = where the figures stand,
  // below 1 = further away (moves less), above 1 = in front (moves more).
  void layer(float depth = 1) {
    float cx = designW / 2, cy = designH / 2, z = std::pow(cam.zoom, depth);
    float px = cx + (cam.x - cx) * depth, py = cy + (cam.y - cy) * depth;
    xf = base * xfTranslate(cx, cy) * xfScale(z, z) * xfRotate(cam.rot * depth) * xfTranslate(-px, -py);
  }

  // ---- plain drawing (no outline, no shading)
  void clear(Color c) { for (size_t i = 0; i < img->px.size(); i += 3) { img->px[i] = to8(c.r); img->px[i + 1] = to8(c.g); img->px[i + 2] = to8(c.b); } }
  void fill(const Path& p, const Paint& paint) {
    if (pass == 1) return;
    std::vector<Contour> cs; flatten(p, xf, cs); Mask m = maskFor(cs, 0, img->w, img->h); fillInto(m, cs); composite(m, devicePaint(paint));
  }
  // width in the current units; taper: thin at both ends
  void stroke(const Path& p, float width, Color c, bool taper = false) {
    if (pass == 1) return;
    std::vector<Contour> cs; flatten(p, xf, cs); float r = width * xf.unit() / 2; Mask m = maskFor(cs, r, img->w, img->h); strokeInto(m, cs, r, r, taper); composite(m, Paint(c));
  }
  // a brush line that changes its width from w0 at the start to w1 at the end (eyebrows, hair, speed lines)
  void brush(const Path& p, float w0, float w1, Color c) {
    if (pass == 1) return;
    std::vector<Contour> cs; flatten(p, xf, cs); float u = xf.unit() / 2; Mask m = maskFor(cs, std::max(w0, w1) * u, img->w, img->h); strokeInto(m, cs, w0 * u, w1 * u); composite(m, Paint(c));
  }
  // a shape made fatter by `grow` on every side (the dark edge behind caption letters)
  void fillGrown(const Path& p, float grow, Color c) {
    if (pass == 1) return;
    std::vector<Contour> cs; flatten(p, xf, cs); float r = grow * xf.unit(); Mask m = maskFor(cs, r, img->w, img->h);
    fillInto(m, cs);
    for (auto& k : cs) k.closed = true;
    strokeInto(m, cs, r, r); composite(m, Paint(c));
  }

  // ---- cartoon drawing
  // One part of a figure or prop: thick line where it is the edge of the whole figure, fill,
  // shadow and light as hard steps, thin line around it. shading: 0 = flat, 1 = normal, 2 = deep.
  void part(const Path& p, Color fillColor, float shading = 1) {
    std::vector<Contour> cs; flatten(p, xf, cs); float u = xf.unit();
    if (pass == 1) {
      float r = style.outer * u; Mask m = maskFor(cs, r, img->w, img->h);
      fillInto(m, cs);
      for (auto& k : cs) k.closed = true;
      strokeInto(m, cs, r, r); composite(m, Paint(style.ink)); return;
    }
    Mask m = maskFor(cs, 0, img->w, img->h); fillInto(m, cs); composite(m, Paint(fillColor));
    if (shading > 0 && !m.empty()) {
      // the step is as wide as a share of the whole part, also when the picture edge cuts the part off
      float minx = 1e9f, miny = 1e9f, maxx = -1e9f, maxy = -1e9f;
      for (auto& k : cs) for (Vec2 q : k.pts) { minx = std::min(minx, q.x); miny = std::min(miny, q.y); maxx = std::max(maxx, q.x); maxy = std::max(maxy, q.y); }
      float size = std::min(std::min(maxx - minx, maxy - miny), 1.5f * (float)std::max(img->w, img->h));
      Vec2 sh = style.light * (-style.shadeDepth * shading * size), li = style.light * (style.lightDepth * shading * size);
      bool cut = minx < 0 || miny < 0 || maxx > img->w || maxy > img->h; Mask whole;
      if (cut) { int margin = (int)std::ceil(std::max(std::max(std::fabs(sh.x), std::fabs(sh.y)), std::max(std::fabs(li.x), std::fabs(li.y)))) + 2; whole = maskFor(cs, 0, img->w, img->h, margin); fillInto(whole, cs); }
      toonStep(m, cut ? whole : m, sh, shadeTone(style, fillColor));
      if (style.lightDepth > 0) toonStep(m, cut ? whole : m, li, lightTone(style, fillColor));
    }
    float r = style.inner * u / 2; Mask e = maskFor(cs, r, img->w, img->h);
    for (auto& k : cs) k.closed = true;
    strokeInto(e, cs, r, r); composite(e, Paint(style.ink));
  }
  // An ink line inside a figure (a fold, a wrinkle, a strand of hair). Thin at both ends.
  void line(const Path& p, float width = 0) { stroke(p, width > 0 ? width : style.inner, style.ink, true); }
  // Draws a whole figure: first the thick outer line of everything, then the parts.
  //   c.outlined([&] { c.part(body, RED); c.part(head, SKIN); c.fill(eye, WHITE); });
  void outlined(const std::function<void()>& drawParts) { pass = 1; drawParts(); pass = 0; drawParts(); }
  // The flat shadow on the ground that makes a figure stand instead of float.
  void shadow(float cx, float cy, float rx, float ry) { fill(ellipse(cx, cy, rx, ry), style.groundShadow); }

  // ---- clipping: after clip(shape) everything is drawn only inside shape, until unclip()
  void clip(const Path& p) {
    std::vector<Contour> cs; flatten(p, xf, cs); Mask m = maskFor(cs, 0, img->w, img->h); fillInto(m, cs);
    if (!clips.empty()) for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) m.v[(size_t)y * m.w + x] *= clips.back().at(m.x0 + x, m.y0 + y);
    clips.push_back(std::move(m));
  }
  void unclip() { if (!clips.empty()) clips.pop_back(); }

 private:
  static uint8_t to8(float v) { return (uint8_t)std::lround(clamp01(v) * 255); }
  Paint devicePaint(Paint p) const { if (p.kind) { p.p0 = xf.apply(p.p0); p.p1 = xf.apply(p.p1); } return p; }
  // m = the visible part, whole = the same shape including what lies beyond the picture edge
  void toonStep(const Mask& m, const Mask& whole, Vec2 shift, Color c) {
    int sx = (int)std::lround(shift.x), sy = (int)std::lround(shift.y); if (sx == 0 && sy == 0) return;
    Mask s; s.x0 = m.x0; s.y0 = m.y0; s.w = m.w; s.h = m.h; s.v.resize(m.v.size());
    for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) s.v[(size_t)y * m.w + x] = m.v[(size_t)y * m.w + x] * (1 - whole.at(m.x0 + x + sx, m.y0 + y + sy));
    composite(s, Paint(c));
  }
  void composite(const Mask& m, const Paint& p) {
    if (m.empty()) return;
    const Mask* clipMask = clips.empty() ? nullptr : &clips.back();
    Vec2 d = p.p1 - p.p0; float dd = std::max(1e-6f, dot(d, d)), rr = std::max(1e-3f, length(d));
    for (int y = 0; y < m.h; y++) {
      const float* cov = m.v.data() + (size_t)y * m.w; uint8_t* o = img->px.data() + ((size_t)(m.y0 + y) * img->w + m.x0) * 3;
      for (int x = 0; x < m.w; x++, o += 3) {
        float a = cov[x]; if (a <= 0) continue;
        if (clipMask) { a *= clipMask->at(m.x0 + x, m.y0 + y); if (a <= 0) continue; }
        Color c = p.c0;
        if (p.kind) {
          Vec2 q(m.x0 + x + 0.5f, m.y0 + y + 0.5f);
          float u = p.kind == 1 ? dot(q - p.p0, d) / dd : length(q - p.p0) / rr; u = clamp01(u);
          if (p.steps > 1) u = std::min((float)(p.steps - 1), std::floor(u * p.steps)) / (p.steps - 1);
          c = mix(p.c0, p.c1, u);
        }
        a *= c.a; if (a <= 0) continue;
        o[0] = (uint8_t)(o[0] + (c.r * 255 - o[0]) * a + 0.5f);
        o[1] = (uint8_t)(o[1] + (c.g * 255 - o[1]) * a + 0.5f);
        o[2] = (uint8_t)(o[2] + (c.b * 255 - o[2]) * a + 0.5f);
      }
    }
  }
};

}  // namespace toon
