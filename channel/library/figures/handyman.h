// figures/handyman.h - the handyman: flat cap, moustache, work smock.
// Drawn in his own space: the origin is between his feet, up is negative y, he is about 900 high.
#pragma once
#include "../style.h"

namespace handyman {
using namespace toon;

const Color CAP = look::NAVY, HAIR = look::BROWN, SMOCK = look::CREAM, TROUSERS = look::NAVY, SHOE = look::BROWN, SCARF = look::RED;

struct Extra {
  float bulge = 0;                                 // 0..1: something flat and square hidden under the smock
  std::function<void(Canvas&, Vec2 leftHand, Vec2 rightHand)> carry;     // draws what he holds, in his space, in front of the body
};

inline FaceLook faceLook() {
  FaceLook f; f.eyeWhite = look::PAPER; f.teeth = look::PAPER; f.nose = mix(look::SKIN, look::RED, 0.22f);
  f.eyeSpacing = 0.40f; f.eyeY = 0.02f; f.noseY = 0.29f; f.mouthY = 0.60f; f.mouthW = 0.26f;
  return f;
}

inline void draw(Canvas& c, const Pose& p, const Extra& x = Extra()) {
  enterPose(c, p);
  Step st = p.walk >= 0 ? walk(p.walk) : Step{0, 0, 0, 0, 0, 0, 0};
  const float R = 150, bob = st.bob, turn = p.headTurn;
  Vec2 handL, handR;
  c.outlined([&] {
    // legs and shoes
    for (int i = 0; i < 2; i++) {
      float s = i ? 1.f : -1.f; Vec2 foot = limb(c, {s * 56, -250 + bob}, i ? st.legR : st.legL, 118, i ? st.kneeR : st.kneeL, 108, 46, 40, 36, TROUSERS);
      c.part(ellipse(foot.x + s * 14, foot.y + 6, 58, 30), SHOE);
    }
    // smock
    c.save(); c.translate(0, bob);
    Path smock; smock.moveTo(-104, -520).cubicTo(-150, -500, -150, -330, -146, -196).cubicTo(-60, -176, 60, -176, 146, -196).cubicTo(150, -330, 150, -500, 104, -520).cubicTo(50, -548, -50, -548, -104, -520).close();
    c.part(smock, SMOCK);
    if (x.bulge > 0.02f) { float b = x.bulge; c.part(roundRect(-78 * b, -452, 156 * b, 214, 10), SMOCK, 0.6f); }
    c.line(curve({{0, -500}, {4, -360}, {0, -200}}));                                             // button line
    for (int i = 0; i < 3; i++) c.fill(circle(16, -440 + i * 84, 8), c.style.ink);
    c.line(curve({{-112, -300}, {-78, -290}, {-50, -300}}));                                     // pocket
    c.part(polygon({{-52, -528}, {52, -528}, {0, -452}}), SCARF, 0.5f);                          // neckerchief
    // arms, mirrored for the left one
    for (int i = 0; i < 2; i++) {
      float s = i ? 1.f : -1.f, up = (i ? p.armR : p.armL) + (i ? st.armR : st.armL), bend = i ? p.foreR : p.foreL;
      c.save(); c.scale(s, 1);
      Vec2 h = limb(c, {112, -486}, up, 132, bend, 118, 40, 34, 30, SMOCK);
      c.part(circle(h.x, h.y, 34), look::SKIN);
      c.restore();
      (i ? handR : handL) = Vec2(h.x * s, h.y);
    }
    if (x.carry) x.carry(c, handL, handR);
    // head
    c.translate(0, -662); c.rotate(p.headTilt);
    float shift = turn * 0.30f * R;
    for (int i = 0; i < 2; i++) { float s = i ? 1.f : -1.f, hide = std::max(0.f, s * turn); c.part(ellipse(s * (R - 6) * (1 - 0.30f * hide) + shift * 0.3f, 14, 32 * (1 - 0.5f * hide), 40), look::SKIN, 0.6f); }
    c.part(blob({{-R * 0.98f, -30}, {-R * 0.72f, -R * 0.74f}, {0, -R * 1.02f}, {R * 0.72f, -R * 0.74f}, {R * 0.98f, -30}, {R * 0.86f, R * 0.62f}, {0, R * 1.0f}, {-R * 0.86f, R * 0.62f}}), look::SKIN);
    // hair at the sides, cap on top
    for (int i = 0; i < 2; i++) { float s = i ? 1.f : -1.f, hide = std::max(0.f, s * turn); c.part(blob({{s * R * 0.99f, -100}, {s * R * 0.94f, -18}, {s * R * (0.82f + 0.10f * hide), -40}, {s * R * (0.80f + 0.12f * hide), -104}}), HAIR, 0.5f); }
    c.part(blob({{-R * 1.03f, -92}, {-R * 0.90f, -R * 1.06f}, {-R * 0.2f + shift, -R * 1.36f}, {R * 0.6f + shift, -R * 1.28f}, {R * 1.03f, -R * 0.86f}, {R * 1.03f, -92}, {0, -118}}), CAP);
    c.part(blob({{-R * 0.50f + shift * 2.2f, -124}, {R * 0.50f + shift * 2.2f, -124}, {R * 0.76f + shift * 2.6f, -96}, {shift * 2.6f, -80}, {-R * 0.76f + shift * 2.6f, -96}}), CAP, 0.5f);     // peak
    c.fill(circle(shift * 0.6f, -R * 1.30f, 12), c.style.ink);                                   // button on the cap
    drawFace(c, faceLook(), p.face, R, turn, p.eyeX, p.eyeY, p.lids, ALL_PARTS);
    // moustache: two brush strokes from under the nose
    float mx = shift * 1.25f, my = R * 0.43f;
    for (float s : {-1.f, 1.f}) c.brush(curve({{mx + s * 4, my}, {mx + s * 46, my + 2}, {mx + s * 88 * (1 - 0.25f * std::max(0.f, s * turn)), my - 20}}), 30, 9, HAIR);
    c.restore();
  });
  c.restore();
}

inline Figure figure() {
  Figure f; f.name = "The handyman"; f.height = 900; f.headCentre = 662; f.headRadius = 150; f.face = faceLook();
  f.draw = [](Canvas& c, const Pose& p) { draw(c, p); };
  f.palette = {{"skin", look::SKIN}, {"cream", look::CREAM}, {"navy", look::NAVY}, {"brown", look::BROWN}, {"red", look::RED}, {"gold", look::GOLD}, {"teal", look::TEAL}, {"paper", look::PAPER}, {"ink", look::INK}};
  return f;
}
}  // namespace handyman
