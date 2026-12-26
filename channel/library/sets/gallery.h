// sets/gallery.h - the museum hall, and the same room at night for the scenes at home.
// Scene coordinates: the floor line is at y = 1380, the picture is 1080 wide, the hall runs from x = -700 to 1780.
#pragma once
#include "../props/painting.h"
#include "../props/things.h"

namespace gallery {
using namespace toon;
using namespace look;

const float FLOOR = 1380;
struct Options {
  bool ladyOnWall = true;        // false: only her four hooks are left
  float ladyEye = 0;             // where she looks
  float ladyGlow = 0;            // 0..1 her frame lights up
  bool night = false;            // lights off
  bool rope = true;
};

inline void draw(Canvas& c, const Options& o = Options()) {
  const Color wall = o.night ? mix(TEAL, NAVY, 0.72f) : TEAL, wallLow = mix(wall, INK, 0.28f), floorA = o.night ? mix(BROWN, NAVY, 0.6f) : mix(BROWN, GOLD, 0.28f), floorB = mix(floorA, INK, 0.22f);
  // back wall, a little behind the figures
  c.layer(0.9f);
  c.fill(rect(-900, -400, 2900, FLOOR + 1000), wall);
  if (!o.night) for (int i = 0; i < 3; i++) {                                                     // light from the skylights, in hard steps
    float x = -260 + i * 800;
    c.fill(polygon({{x - 90, -400}, {x + 90, -400}, {x + 330, FLOOR - 210}, {x - 330, FLOOR - 210}}), alpha(PAPER, 0.07f));
    c.fill(polygon({{x - 40, -400}, {x + 40, -400}, {x + 170, FLOOR - 210}, {x - 170, FLOOR - 210}}), alpha(PAPER, 0.07f));
  }
  c.fill(rect(-900, FLOOR - 210, 2900, 800), wallLow);                                          // runs on behind the floor, so no gap opens when the camera zooms
  c.fill(rect(-900, FLOOR - 222, 2900, 14), INK); c.fill(rect(-900, FLOOR - 30, 2900, 600), mix(wallLow, INK, 0.4f));
  // the pictures
  painting::draw(c, 60, 800, 300, 220, painting::LANDSCAPE);
  painting::draw(c, 1040, 790, 260, 320, painting::FRUIT);
  painting::draw(c, 1520, 820, 320, 230, painting::SHIP);
  painting::draw(c, -420, 800, 250, 320, painting::CUBIST);
  if (o.ladyOnWall) painting::draw(c, 540, 800, 190, 270, painting::LADY, o.ladyEye, o.ladyGlow);
  else {
    c.fill(rect(540 - 126, 800 - 166, 252, 332), alpha(PAPER, 0.10f));                           // the paler patch where she hung
    for (float sx : {-1.f, 1.f}) for (float sy : {-1.f, 1.f}) { c.fill(circle(540 + sx * 70, 800 + sy * 110, 9), INK); c.fill(circle(540 + sx * 70 - 2, 800 + sy * 110 - 2, 4), GOLD); }
  }
  c.fill(roundRect(540 - 60, 1010, 120, 34, 6), GOLD); c.stroke(roundRect(540 - 60, 1010, 120, 34, 6), 4, INK);      // her little brass plate
  // floor
  c.layer(1);
  c.fill(rect(-900, FLOOR, 2900, 800), linear({0, FLOOR}, floorA, {0, FLOOR + 560}, floorB, 4));
  c.fill(rect(-900, FLOOR - 4, 2900, 10), INK);
  for (int i = -8; i <= 8; i++) c.stroke(segment({540 + i * 150.f, FLOOR + 6}, {540 + i * 408.f, FLOOR + 800}), 4, alpha(INK, 0.30f));
  if (o.rope) { things::ropePost(c, 250, FLOOR + 96, 580); things::ropePost(c, 830, FLOOR + 96); }
}

// The handyman's room at night: bare wall, window with a moon, floorboards.
inline void room(Canvas& c) {
  const Color wall = mix(NAVY, INK, 0.25f);
  c.layer(0.9f);
  c.fill(rect(-900, -400, 2900, FLOOR + 1000), wall);
  c.outlined([&] { c.part(roundRect(640, 420, 330, 420, 14), BROWN); c.part(rect(668, 448, 274, 364), mix(NAVY, TEAL, 0.35f), 0); });
  c.fill(circle(860, 560, 58), PAPER); c.fill(circle(884, 544, 50), mix(NAVY, TEAL, 0.35f));
  c.fill(rect(799, 448, 12, 364), BROWN); c.fill(rect(668, 624, 274, 12), BROWN);
  c.fill(polygon({{668, 812}, {942, 812}, {700, FLOOR + 0}, {300, FLOOR + 0}}), alpha(PAPER, 0.06f));           // moonlight on the wall
  c.layer(1);
  c.fill(rect(-900, FLOOR, 2900, 800), linear({0, FLOOR}, mix(BROWN, NAVY, 0.55f), {0, FLOOR + 560}, mix(BROWN, INK, 0.6f), 4));
  c.fill(rect(-900, FLOOR - 4, 2900, 10), INK);
  for (int i = -8; i <= 8; i++) c.stroke(segment({540 + i * 150.f, FLOOR + 6}, {540 + i * 408.f, FLOOR + 800}), 4, alpha(INK, 0.35f));
}
}  // namespace gallery
