// figures/dog.h - an animal seen from the side: the pattern for dogs, cats, horses, birds.
// What differs from a person: the body lies across, the head sits to one side (headX), four legs
// come from limb(), and the snout with its own mouth replaces the human mouth (the face draws
// brows and eyes only). Copy the file, rename the namespace, change shapes and colours.
// Own space: the origin is on the ground under the middle of the body, the dog looks to the right.
#pragma once
#include "../style.h"

namespace dog {
using namespace toon;

struct Colors { Color coat = mix(look::GOLD, look::BROWN, 0.30f), dark = look::BROWN, light = look::CREAM, collar = look::RED; };
struct Extra { float tail = 0; };              // degrees: wag it with a sine of the time

inline FaceLook faceLook() {
  FaceLook f; f.eyeWhite = look::PAPER; f.eyeSpacing = 0.30f; f.eyeY = -0.16f; f.eyeRx = 0.19f; f.eyeRy = 0.24f; f.browGap = 0.12f; f.browLen = 0.26f;
  return f;
}

inline void draw(Canvas& c, const Pose& p, const Extra& x = Extra(), const Colors& col = Colors()) {
  enterPose(c, p);
  Step st = p.walk >= 0 ? walk(p.walk, 22) : Step{0, 0, 0, 0, 0, 0, 0};
  const float R = 125, bob = st.bob * 0.6f; const Color far = mix(col.coat, look::INK, 0.16f);
  const Vec2 head{232, -468 + bob};
  c.outlined([&] {
    // the two legs on the far side first, a little darker
    Vec2 f1 = limb(c, {-150, -200 + bob}, 6 + st.legR, 96, -14, 96, 40, 30, 24, far, 0.5f); c.part(ellipse(f1.x + 14, f1.y + 4, 40, 22), far, 0.5f);
    Vec2 f2 = limb(c, {150, -210 + bob}, 2 + st.legL, 104, -4, 96, 36, 28, 24, far, 0.5f); c.part(ellipse(f2.x + 14, f2.y + 4, 40, 22), far, 0.5f);
    c.save(); c.translate(0, bob);
    c.part(capsule({-205, -330}, Vec2{-205, -330} + fromAngle(-128 + x.tail, 150), 30, 13), col.coat);                       // tail
    c.part(blob({{-250, -300}, {-170, -392}, {20, -396}, {170, -400}, {250, -330}, {236, -214}, {90, -150}, {-120, -150}, {-236, -200}}), col.coat);     // body
    c.part(blob({{-150, -168}, {0, -196}, {150, -176}, {110, -146}, {-110, -146}}), col.light, 0.4f);                        // belly
    c.restore();
    // near legs
    Vec2 n1 = limb(c, {-190, -210 + bob}, 6 + st.legL, 100, -14, 100, 46, 32, 26, col.coat); c.part(ellipse(n1.x + 16, n1.y + 4, 44, 24), col.light);
    Vec2 n2 = limb(c, {110, -214 + bob}, 2 + st.legR, 108, -4, 100, 40, 30, 26, col.coat); c.part(ellipse(n2.x + 16, n2.y + 4, 44, 24), col.light);
    // neck, collar, head
    c.part(capsule({176, -350 + bob}, {218, -430 + bob}, 84, 80), col.coat);
    c.part(capsule({150, -372 + bob}, {246, -338 + bob}, 20, 20), col.collar, 0.5f);
    c.part(circle(206, -318 + bob, 17), look::GOLD, 0.5f);                                                                   // tag
    c.save(); c.translate(head.x, head.y); c.rotate(p.headTilt - 4);
    float turn = clampf(0.45f + p.headTurn * 0.4f, -1, 1);
    c.part(blob({{-R, -10}, {-R * 0.74f, -R * 0.78f}, {0, -R * 1.04f}, {R * 0.76f, -R * 0.74f}, {R, 0}, {R * 0.7f, R * 0.8f}, {0, R}, {-R * 0.72f, R * 0.78f}}), col.coat);
    // snout with its own mouth: a smile line, or an open mouth with a tongue
    float open = p.face.mouthOpen, smile = p.face.mouthCurve;
    if (open > 0.15f) { c.part(blob({{40, 52}, {96, 56 + 60 * open}, {170, 50}, {150, 30}, {60, 30}}), rgb(0x6E1F2B), 0); c.part(ellipse(104, 54 + 40 * open, 34, 16 + 18 * open), rgb(0xE8707A), 0.3f); }
    c.part(blob({{30, -8}, {70, -52}, {150, -48}, {196, -6}, {176, 44}, {100, 62}, {40, 44}}), col.light, 0.6f);
    c.part(ellipse(176, -22, 30, 23, 12), look::INK, 0);                                                                     // nose
    c.line(curve({{56, 40}, {100, 50 + 12 * smile}, {150, 44}, {178, 30 - 12 * smile}}));
    c.part(blob({{-112, -92}, {-58, -118}, {-28, -74}, {-40, 10}, {-66, 92}, {-112, 104}, {-134, 20}}), col.dark, 0.7f);     // ear, flops down at the back of the head
    c.save(); c.translate(26, 0); drawFace(c, faceLook(), p.face, R, turn * 0.5f, p.eyeX, p.eyeY, p.lids, BROWS | EYES); c.restore();
    c.restore();
  });
  c.restore();
}

inline Figure figure() {
  Figure f; f.name = "Dog"; f.height = 600; f.width = 720; f.headCentre = 468; f.headX = 232; f.headRadius = 125; f.face = faceLook(); f.faceParts = BROWS | EYES;
  f.draw = [](Canvas& c, const Pose& p) { draw(c, p); };
  f.palette = {{"coat", Colors().coat}, {"brown", look::BROWN}, {"cream", look::CREAM}, {"red", look::RED}, {"gold", look::GOLD}, {"paper", look::PAPER}, {"ink", look::INK}};
  return f;
}
}  // namespace dog
