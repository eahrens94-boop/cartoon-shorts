// toon_figure.h - what makes a figure act.
//   Expr ............ a face as numbers: brows, eyes and mouth are separate, so they can be mixed
//   ExprTrack ....... changes of expression over time, with a bounce
//   LookTrack ....... where the figure looks: the eyes go first, the head follows
//   blink() ......... a blink every three to four seconds
//   drawFace() ...... draws brows, eyes, nose and mouth into a head
//   Pose, Figure .... how a figure stands; limb() and walk() help to build one
//   drawSheet() ..... the character sheet: front, three-quarter view, six expressions, all parts
#pragma once
#include "toon_text.h"

namespace toon {

// ---------------------------------------------------------------- expression
// Index 0 is the eye on the left of the picture, 1 the one on the right.
struct Expr {
  float browLift[2] = {0, 0};     // + up, - down (in eye heights)
  float browTilt[2] = {0, 0};     // degrees: + inner end down (angry), - inner end up (sad, worried)
  float browBend = 0.25f;         // arch of the brow
  float eyeOpen[2] = {1, 1};      // 1 normal, 0 shut, up to 1.4 torn open
  float lidSlant = 0;             // + upper lid slopes down to the nose (angry), - slopes down to the outside (sad)
  float lowerLid = 0;             // 0..1 lower lid pushed up (laughing, doubting)
  float pupil = 1;                // size of the pupil
  float mouthWidth = 1;           // 1 normal
  float mouthCurve = 0.15f;       // +1 broad smile, -1 corners far down
  float mouthOpen = 0;            // 0 shut .. 1 wide open
  float mouthSkew = 0;            // -1..1 mouth pulled to one side
  float teeth = 0;                // 0..1 upper teeth show
};
inline Expr mixExpr(const Expr& a, const Expr& b, float u) {
  Expr e;
  for (int i = 0; i < 2; i++) { e.browLift[i] = lerp(a.browLift[i], b.browLift[i], u); e.browTilt[i] = lerp(a.browTilt[i], b.browTilt[i], u); e.eyeOpen[i] = lerp(a.eyeOpen[i], b.eyeOpen[i], u); }
  e.browBend = lerp(a.browBend, b.browBend, u); e.lidSlant = lerp(a.lidSlant, b.lidSlant, u); e.lowerLid = lerp(a.lowerLid, b.lowerLid, u);
  e.pupil = lerp(a.pupil, b.pupil, u); e.mouthWidth = lerp(a.mouthWidth, b.mouthWidth, u); e.mouthCurve = lerp(a.mouthCurve, b.mouthCurve, u);
  e.mouthOpen = lerp(a.mouthOpen, b.mouthOpen, u); e.mouthSkew = lerp(a.mouthSkew, b.mouthSkew, u); e.teeth = lerp(a.teeth, b.teeth, u);
  return e;
}
// brows of one expression, eyes of another, mouth of a third: 6 x 6 x 6 = 216 faces
inline Expr mixParts(const Expr& brows, const Expr& eyes, const Expr& mouth) {
  Expr e = eyes;
  for (int i = 0; i < 2; i++) { e.browLift[i] = brows.browLift[i]; e.browTilt[i] = brows.browTilt[i]; }
  e.browBend = brows.browBend; e.mouthWidth = mouth.mouthWidth; e.mouthCurve = mouth.mouthCurve; e.mouthOpen = mouth.mouthOpen; e.mouthSkew = mouth.mouthSkew; e.teeth = mouth.teeth;
  return e;
}
namespace face {
inline Expr neutral() { return Expr(); }
inline Expr happy() { Expr e; e.browLift[0] = e.browLift[1] = 0.35f; e.browTilt[0] = e.browTilt[1] = -7; e.browBend = 0.5f; e.lowerLid = 0.55f; e.mouthWidth = 1.25f; e.mouthCurve = 1; e.mouthOpen = 0.55f; e.teeth = 1; return e; }
inline Expr angry() { Expr e; e.browLift[0] = e.browLift[1] = -0.55f; e.browTilt[0] = e.browTilt[1] = 24; e.browBend = 0; e.eyeOpen[0] = e.eyeOpen[1] = 0.85f; e.lidSlant = 0.8f; e.pupil = 0.9f; e.mouthWidth = 0.95f; e.mouthCurve = -0.8f; e.mouthOpen = 0.22f; e.teeth = 1; return e; }
inline Expr scared() { Expr e; e.browLift[0] = e.browLift[1] = 0.8f; e.browTilt[0] = e.browTilt[1] = -16; e.browBend = 0.5f; e.eyeOpen[0] = e.eyeOpen[1] = 1.38f; e.pupil = 0.6f; e.mouthWidth = 0.7f; e.mouthCurve = -0.25f; e.mouthOpen = 0.95f; return e; }
inline Expr sad() { Expr e; e.browLift[0] = e.browLift[1] = 0.1f; e.browTilt[0] = e.browTilt[1] = -24; e.browBend = 0.1f; e.eyeOpen[0] = e.eyeOpen[1] = 0.72f; e.lidSlant = -0.7f; e.mouthWidth = 0.85f; e.mouthCurve = -0.9f; return e; }
inline Expr suspicious() { Expr e; e.browLift[0] = -0.5f; e.browLift[1] = 0.55f; e.browTilt[0] = 14; e.browTilt[1] = -6; e.browBend = 0.15f; e.eyeOpen[0] = 0.5f; e.eyeOpen[1] = 0.8f; e.lidSlant = 0.25f; e.lowerLid = 0.5f; e.mouthWidth = 0.75f; e.mouthCurve = -0.2f; e.mouthSkew = 0.8f; return e; }
inline const char* const NAMES[6] = {"neutral", "happy", "angry", "scared", "sad", "suspicious"};
inline Expr byIndex(int i) { switch (i) { case 1: return happy(); case 2: return angry(); case 3: return scared(); case 4: return sad(); case 5: return suspicious(); default: return neutral(); } }
}  // namespace face

// Expression over time. Every change swings a little past the new face and settles.
struct ExprTrack {
  struct Key { double t; Expr e; double dur; };
  std::vector<Key> keys;
  ExprTrack& at(double t, const Expr& e, double dur = 0.30) { keys.push_back({t, e, dur}); return *this; }
  Expr get(double t) const {
    if (keys.empty()) return Expr();
    Expr e = keys[0].e;
    for (size_t i = 1; i < keys.size(); i++) { if (t <= keys[i].t) break; e = mixExpr(e, keys[i].e, ease::spring(seg(t, keys[i].t, keys[i].dur), 1.0f, 4.5f)); }
    return e;
  }
};

// Where a figure looks. x: -1 left .. 1 right, y: -1 up .. 1 down.
struct Look { float eyeX = 0, eyeY = 0, headTurn = 0, headTilt = 0; };
struct LookTrack {
  struct Key { double t; float x, y; };
  std::vector<Key> keys;
  double eyeTime = 0.10, headDelay = 0.09, headTime = 0.34;      // the eyes arrive before the head even starts
  LookTrack& at(double t, float x, float y = 0) { keys.push_back({t, x, y}); return *this; }
  Look get(double t) const {
    Look l; if (keys.empty()) return l;
    float ex = keys[0].x, ey = keys[0].y, hx = keys[0].x, hy = keys[0].y;
    for (size_t i = 1; i < keys.size(); i++) {
      if (t <= keys[i].t) break;
      float ue = ease::outCubic(seg(t, keys[i].t, eyeTime)), uh = ease::outBack(seg(t, keys[i].t + headDelay, headTime));
      ex = lerp(ex, keys[i].x, ue); ey = lerp(ey, keys[i].y, ue); hx = lerp(hx, keys[i].x, uh); hy = lerp(hy, keys[i].y, uh);
    }
    l.headTurn = hx * 0.85f; l.headTilt = hy * 6;
    l.eyeX = clampf((ex - hx) * 1.6f + hx * 0.35f, -1, 1); l.eyeY = clampf((ey - hy) * 1.4f + hy * 0.4f, -1, 1);    // the eyes run ahead, then rest
    return l;
  }
};

// 1 = open, 0 = shut. A blink every three to four seconds, now and then a double one.
inline float blink(double t, unsigned seed = 1) {
  auto h = [&](int n) { unsigned v = (unsigned)n * 2654435761u + seed * 40503u; v ^= v >> 15; v *= 2246822519u; v ^= v >> 13; return (v & 0xffff) / 65535.f; };
  double next = 1.1 + h(0) * 1.5; int n = 1; float open = 1;
  while (next < t + 0.2 && n < 400) {
    for (int k = 0; k < (h(n * 7) > 0.82f ? 2 : 1); k++) {
      double d = t - (next + k * 0.24);
      if (d > -0.07 && d < 0.11) open = std::min(open, d < 0 ? (float)(-d / 0.07) : (float)(d / 0.11));
    }
    next += 3.0 + h(n) * 1.1; n++;
  }
  return open * open;
}

// ---------------------------------------------------------------- face
struct FaceLook {                       // sizes are shares of the head radius
  Color eyeWhite = rgb(0xFFFFFF), pupil = rgb(0x1E1A26), brow = rgb(0x1E1A26);
  Color mouthInside = rgb(0x6E1F2B), tongue = rgb(0xE8707A), teeth = rgb(0xFFFFFF), nose = rgb(0xE9A77C);
  float eyeSpacing = 0.40f, eyeY = -0.06f, eyeRx = 0.20f, eyeRy = 0.25f, pupilSize = 0.50f;
  float browGap = 0.13f, browLen = 0.30f, browWidth = 0.095f;
  float noseY = 0.24f, noseSize = 0.13f;
  float mouthY = 0.56f, mouthW = 0.30f;
  float chin = 0.92f;             // lowest point an open mouth may reach
};
enum FaceParts { BROWS = 1, EYES = 2, MOUTH = 4, NOSE = 8, ALL_PARTS = 15 };

// Draws the face into a head whose centre is the origin and whose radius is R.
// turn: -1 the head is turned to the left of the picture .. 1 to the right. eyeX, eyeY: where the pupils look. lids: result of blink().
inline void drawFace(Canvas& c, const FaceLook& L, const Expr& e, float R, float turn = 0, float eyeX = 0, float eyeY = 0, float lids = 1, int parts = ALL_PARTS) {
  if (c.pass == 1) return;
  const Color ink = c.style.ink; float lineW = c.style.inner, shift = turn * 0.30f * R, absTurn = std::fabs(turn);
  for (int i = 0; i < 2; i++) {
    float s = i == 0 ? -1.f : 1.f, far = std::max(0.f, s * turn);                  // the eye on the side the head turns to gets narrower
    float rx = L.eyeRx * R * (1 - 0.30f * far), ry = L.eyeRy * R;
    float ex = s * L.eyeSpacing * R * (1 - 0.16f * absTurn) + shift, ey = L.eyeY * R;
    float open = e.eyeOpen[i] * lids, o = clamp01(open), wide = 1 + 0.22f * std::max(0.f, open - 1);
    if (parts & EYES) {
      float meet = 0.30f * ry, corner = meet * (1 - o) * 0.6f;
      float slantIn = 1 - 0.60f * std::max(0.f, e.lidSlant), slantOut = 1 - 0.60f * std::max(0.f, -e.lidSlant);
      float topL = -ry * wide * (s < 0 ? slantOut : slantIn), topR = -ry * wide * (s < 0 ? slantIn : slantOut);
      float bottom = ry * wide * (1 - 0.62f * e.lowerLid);
      auto ctl = [&](float peak) { return corner + (lerp(meet, peak, o) - corner) * 4 / 3; };
      c.save(); c.translate(ex, ey);
      if (o < 0.10f) c.stroke(curve({{-rx, corner}, {0, meet + 0.1f * ry}, {rx, corner}}), lineW * 1.5f, ink, true);
      else {
        Path eye; eye.moveTo(-rx, corner).cubicTo(-rx, ctl(topL), rx, ctl(topR), rx, corner).cubicTo(rx, ctl(bottom), -rx, ctl(bottom), -rx, corner).close();
        Path lid; lid.moveTo(-rx, corner).cubicTo(-rx, ctl(topL), rx, ctl(topR), rx, corner);
        c.fill(eye, L.eyeWhite);
        c.clip(eye);
        float pr = L.pupilSize * L.eyeRx * R * e.pupil, px = eyeX * rx * 0.46f, py = eyeY * ry * 0.40f + 0.04f * ry;
        c.fill(circle(px, py, pr), L.pupil);
        c.fill(circle(px - pr * 0.34f, py - pr * 0.36f, pr * 0.30f), L.eyeWhite);
        c.unclip();
        c.stroke(eye, lineW, ink);
        c.stroke(lid, lineW * 1.9f, ink, true);
      }
      c.restore();
    }
    if (parts & BROWS) {
      float len = L.browLen * R * (1 - 0.25f * far), by = ey - ry - L.browGap * R - e.browLift[i] * ry * 0.55f;
      c.save(); c.translate(ex, by); c.rotate(-s * e.browTilt[i]);
      float w = L.browWidth * R;                                                   // thick at the nose, thin outside
      c.brush(curve({{-s * len * 0.85f, 0.02f * R}, {0, -e.browBend * 0.16f * R}, {s * len, 0.05f * R}}), w, w * 0.45f, L.brow);
      c.restore();
    }
  }
  if (parts & NOSE) {
    float nx = shift * 1.55f, ny = L.noseY * R, n = L.noseSize * R;
    c.fill(ellipse(nx, ny, n * 1.05f, n * 0.82f), L.nose);
    c.stroke(curve({{nx - n * 0.95f, ny - n * 0.15f}, {nx - n * 0.55f, ny + n * 0.72f}, {nx + n * 0.55f, ny + n * 0.72f}, {nx + n * 0.95f, ny - n * 0.15f}}), lineW, ink, true);
  }
  if (parts & MOUTH) {
    float w = L.mouthW * R * e.mouthWidth * (1 - 0.14f * absTurn), k = e.mouthCurve;
    c.save(); c.translate(shift * 0.95f + e.mouthSkew * 0.07f * R, L.mouthY * R); c.rotate(-e.mouthSkew * 9);
    float yc = -k * 0.08f * R, open = clamp01(e.mouthOpen);
    if (open < 0.06f) c.stroke(curve({{-w, yc}, {0, yc + k * 0.17f * R}, {w, yc}}), lineW * 1.5f, ink, true);
    else {
      float top = yc + k * 0.05f * R - open * 0.04f * R, depth = open * 0.50f * R + std::max(0.f, k) * 0.10f * R;
      depth = std::max(0.10f * R, std::min(depth, (L.chin - L.mouthY) * R - top));                 // a wide open mouth stays inside the chin
      float bot = top + depth;
      Path m; m.moveTo(-w, yc).quadTo(0, 2 * top - yc, w, yc).quadTo(0, 2 * bot - yc, -w, yc).close();
      c.fill(m, L.mouthInside);
      c.clip(m);
      c.fill(ellipse(0, bot + depth * 0.10f, w * 0.62f, depth * 0.42f), L.tongue);
      if (e.teeth > 0.05f) c.fill(rect(-w, top - R, 2 * w, R + depth * 0.30f * e.teeth), L.teeth);
      c.unclip();
      c.stroke(m, lineW * 1.2f, ink);
    }
    c.restore();
  }
}

// ---------------------------------------------------------------- pose
struct Pose {
  float x = 540, y = 1500;        // where the feet stand
  float size = 1;                 // 1 = as designed
  int facing = 1;                 // 1 = as drawn, -1 = mirrored
  float lean = 0;                 // degrees, whole body
  float squash = 0;               // + flatter and wider, - taller and thinner (landing, jumping, a start)
  float walk = -1;                // step phase 0..1, -1 = standing
  float armL = 12, armR = 12;     // upper arm: 0 hangs down, 90 points forward (to the right as drawn), 180 up
  float foreL = 8, foreR = 8;     // forearm, relative to the upper arm
  float headTurn = 0, headTilt = 0, eyeX = 0, eyeY = 0, lids = 1;
  Expr face;
  void look(const Look& l) { headTurn = l.headTurn; headTilt = l.headTilt; eyeX = l.eyeX; eyeY = l.eyeY; }
};

// A figure of the library: how to draw it and where its head is (needed for the sheet and close-ups).
struct Figure {
  std::string name;
  std::function<void(Canvas&, const Pose&)> draw;
  float height = 900;             // design height, feet to top
  float width = 0;                // set it for a figure that is wider than tall (an animal from the side)
  float headCentre = 700;         // height of the head centre above the feet
  float headRadius = 150;
  float headX = 0;                // head centre to the side of the feet (an animal seen from the side)
  int faceParts = ALL_PARTS;      // which parts drawFace draws for this figure; a beak replaces MOUTH: BROWS | EYES
  FaceLook face;
  std::vector<std::pair<std::string, Color>> palette;
};

// Puts the canvas into the figure's own space: origin at the feet, y up is negative. Call c.restore() afterwards.
inline void enterPose(Canvas& c, const Pose& p) {
  c.save(); c.translate(p.x, p.y); c.rotate(p.lean);
  c.scale(p.size * p.facing * (1 + 0.5f * p.squash), p.size * (1 - p.squash));
}
// An arm or leg with one joint. angle 0 hangs straight down, positive swings forward (towards +x).
// Returns the end point (hand or foot). r0, r1, r2 = half thickness at shoulder, joint and end.
inline Vec2 limb(Canvas& c, Vec2 from, float angle, float len1, float bend, float len2, float r0, float r1, float r2, Color col, float shading = 1) {
  Vec2 joint = from + fromAngle(90 - angle, len1), end = joint + fromAngle(90 - angle - bend, len2);
  c.part(capsule(from, joint, r0, r1), col, shading); c.part(capsule(joint, end, r1, r2), col, shading);
  return end;
}
// Leg and arm swing and the bob of the body for a step phase 0..1 (one full phase = two steps).
struct Step { float legL, legR, kneeL, kneeR, armL, armR, bob; };
inline Step walk(float phase, float stride = 26) {
  float a = std::sin(phase * 2 * PI), b = std::sin(phase * 2 * PI + PI);
  return {a * stride, b * stride, -std::max(0.f, -std::cos(phase * 2 * PI)) * stride * 1.1f, -std::max(0.f, std::cos(phase * 2 * PI)) * stride * 1.1f,
          b * stride * 0.9f, a * stride * 0.9f, std::fabs(std::cos(phase * 2 * PI)) * -10};
}

// ---------------------------------------------------------------- character sheet
// One picture with everything about a figure: front and three-quarter view, the six expressions,
// brows, eyes and mouths as separate parts, and the palette. Draw it into a 1920 x 1080 canvas.
inline void drawSheet(Canvas& c, const Figure& fig, Color paper = rgb(0xF3EDE2)) {
  const Color ink = c.style.ink, soft = mix(paper, ink, 0.55f), tile = mix(paper, ink, 0.07f);
  c.screen(); c.clear(paper);
  drawText(c, fig.name, 70, 96, 62, ink);
  auto label = [&](const std::string& s, float x, float y, float sz = 26) { drawText(c, s, x, y, sz, soft, 0.5f); };
  // full figure, front and three-quarter view (a wide figure: from the side and with the head turned, one above the other)
  bool wide = fig.width > 0.8f * fig.height;
  float fs = wide ? std::min(470 / fig.width, 300 / fig.height) : 560 / fig.height;
  for (int v = 0; v < 2; v++) {
    Pose p; p.x = wide ? 330 - fig.headX * fs * 0.3f : 160 + v * 290; p.y = wide ? 440 + v * 420 : 860; p.size = fs; p.headTurn = v ? 0.9f : 0; p.eyeX = v ? 0.25f : 0;
    c.shadow(p.x, p.y + 4, (wide ? fig.width * 0.42f : 200) * fs, 24); fig.draw(c, p);
    label(wide ? (v ? "head turned" : "from the side") : (v ? "three-quarter" : "front"), wide ? 330 : p.x, p.y + (wide ? 62 : 80));
  }
  // six expressions
  float hx0 = 760, hs = 92 / fig.headRadius;
  for (int i = 0; i < 6; i++) {
    float cx = hx0 + i * 196, cy = 230;
    c.fill(roundRect(cx - 90, cy - 110, 180, 230, 22), tile);
    c.clip(roundRect(cx - 90, cy - 110, 180, 230, 22));
    Pose p; p.x = cx - fig.headX * hs * 0.72f; p.y = cy + 8 + fig.headCentre * hs * 0.72f; p.size = hs * 0.72f; p.face = face::byIndex(i); fig.draw(c, p);
    c.unclip(); label(face::NAMES[i], cx, cy + 152, 24);
  }
  // the parts on their own
  const char* rows[3] = {"brows", "eyes", "mouth"}; const int bits[3] = {BROWS, EYES, MOUTH};
  for (int r = 0; r < 3; r++) {
    if (!(fig.faceParts & bits[r])) continue;                    // this figure has no such part (a bird has no lips)
    float cy = 520 + r * 150; drawText(c, rows[r], 650, cy + 9, 26, soft, 1);
    for (int i = 0; i < 6; i++) {
      float cx = hx0 + i * 196; Color skin = fig.palette.empty() ? rgb(0xF2C6A0) : fig.palette[0].second;
      c.fill(roundRect(cx - 90, cy - 62, 180, 124, 22), skin);
      c.clip(roundRect(cx - 90, cy - 62, 180, 124, 22));
      c.save(); c.translate(cx, cy + (r == 0 ? 52 : r == 1 ? 6 : -64)); drawFace(c, fig.face, face::byIndex(i), 120, 0, 0, 0, 1, bits[r]); c.restore();
      c.unclip(); c.stroke(roundRect(cx - 90, cy - 62, 180, 124, 22), 3, ink);
    }
  }
  // palette
  float px = 760; int n = (int)fig.palette.size();
  for (int i = 0; i < n; i++) {
    float x = px + i * (1090.f / std::max(1, n));
    c.fill(roundRect(x, 950, 1090.f / std::max(1, n) - 14, 56, 12), fig.palette[i].second); c.stroke(roundRect(x, 950, 1090.f / std::max(1, n) - 14, 56, 12), 3, ink);
    drawText(c, fig.palette[i].first, x + (1090.f / std::max(1, n) - 14) / 2, 1038, 20, soft, 0.5f);
  }
}

}  // namespace toon
