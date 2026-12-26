// figures/person.h - a plain person to start from. Copy this file, rename the namespace,
// change shapes and colours: that is a new figure. One figure per file.
// Other people from the same file: person::Colors k; k.skin = look::SKIN_DEEP; k.top = look::RED; person::draw(c, p, k);
// Drawn in its own space: the origin is between the feet, up is negative y, about 880 high.
#pragma once
#include "../style.h"

namespace person {
using namespace toon;

struct Colors { Color skin = look::SKIN, hair = look::BROWN, top = look::TEAL, trousers = look::NAVY, shoes = look::BROWN; };

inline FaceLook faceLook(Color skin = look::SKIN) {
  FaceLook f; f.eyeWhite = look::PAPER; f.teeth = look::PAPER; f.nose = mix(skin, look::RED, 0.22f);
  f.eyeY = 0.04f; f.noseY = 0.30f; f.mouthY = 0.60f;
  return f;
}

inline void draw(Canvas& c, const Pose& p, const Colors& col = Colors()) {
  enterPose(c, p);
  Step st = p.walk >= 0 ? walk(p.walk) : Step{0, 0, 0, 0, 0, 0, 0};
  const float R = 150, bob = st.bob, turn = p.headTurn, shift = turn * 0.30f * R;
  c.outlined([&] {
    for (int i = 0; i < 2; i++) {                                                       // legs and shoes
      float s = i ? 1.f : -1.f; Vec2 foot = limb(c, {s * 54, -250 + bob}, i ? st.legR : st.legL, 118, i ? st.kneeR : st.kneeL, 108, 44, 38, 34, col.trousers);
      c.part(ellipse(foot.x + s * 14, foot.y + 6, 56, 30), col.shoes);
    }
    c.save(); c.translate(0, bob);
    Path top; top.moveTo(-100, -516).cubicTo(-140, -500, -138, -340, -130, -222).cubicTo(-60, -204, 60, -204, 130, -222).cubicTo(138, -340, 140, -500, 100, -516).cubicTo(50, -540, -50, -540, -100, -516).close();
    c.part(top, col.top);
    c.line(curve({{-70, -300}, {0, -286}, {70, -300}}));                                // pocket of the hoodie
    for (int i = 0; i < 2; i++) {                                                       // arms, mirrored for the left one
      float s = i ? 1.f : -1.f, up = (i ? p.armR : p.armL) + (i ? st.armR : st.armL), bend = i ? p.foreR : p.foreL;
      c.save(); c.scale(s, 1);
      Vec2 h = limb(c, {108, -482}, up, 130, bend, 116, 38, 33, 29, col.top);
      c.part(circle(h.x, h.y, 33), col.skin);
      c.restore();
    }
    c.translate(0, -652); c.rotate(p.headTilt);                                         // head
    for (int i = 0; i < 2; i++) { float s = i ? 1.f : -1.f, hide = std::max(0.f, s * turn); c.part(ellipse(s * (R - 6) * (1 - 0.30f * hide) + shift * 0.3f, 14, 30 * (1 - 0.5f * hide), 38), col.skin, 0.6f); }
    c.part(blob({{-R * 0.98f, -30}, {-R * 0.72f, -R * 0.74f}, {0, -R * 1.02f}, {R * 0.72f, -R * 0.74f}, {R * 0.98f, -30}, {R * 0.86f, R * 0.62f}, {0, R * 1.0f}, {-R * 0.86f, R * 0.62f}}), col.skin);
    c.part(blob({{-R * 1.04f, -24}, {-R * 0.96f, -R * 0.92f}, {-R * 0.2f, -R * 1.26f}, {R * 0.7f, -R * 1.12f}, {R * 1.04f, -R * 0.52f}, {R * 1.02f, -24}, {R * 0.84f, -84}, {0, -112}, {-R * 0.84f, -84}}), col.hair);
    c.part(blob({{-R * 0.80f + shift, -120}, {-R * 0.30f + shift * 1.6f, -R * 0.50f}, {R * 0.20f + shift * 1.6f, -R * 0.62f}, {R * 0.78f + shift, -118}, {R * 0.5f, -R * 0.96f}, {-R * 0.5f, -R * 0.96f}}), col.hair, 0.4f);      // fringe
    drawFace(c, faceLook(col.skin), p.face, R, turn, p.eyeX, p.eyeY, p.lids);
    c.restore();
  });
  c.restore();
}

inline Figure figure() {
  Figure f; f.name = "Person"; f.height = 880; f.headCentre = 652; f.headRadius = 150; f.face = faceLook();
  f.draw = [](Canvas& c, const Pose& p) { draw(c, p); };
  f.palette = {{"skin", look::SKIN}, {"teal", look::TEAL}, {"navy", look::NAVY}, {"brown", look::BROWN}, {"red", look::RED}, {"gold", look::GOLD}, {"cream", look::CREAM}, {"paper", look::PAPER}, {"ink", look::INK}};
  return f;
}
}  // namespace person
