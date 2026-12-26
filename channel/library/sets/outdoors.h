// sets/outdoors.h - a plain place to start from: sky in hard steps, sun, hills, ground.
// Scene coordinates: the ground line is at y = 1380; the set runs from x = -900 to 2000.
#pragma once
#include "../style.h"

namespace outdoors {
using namespace toon;
using namespace look;

const float GROUND = 1380;

inline void draw(Canvas& c, double t = 0) {
  const Color sky = mix(TEAL, PAPER, 0.45f);
  c.layer(0.3f);                                                                         // far away: moves least
  c.fill(rect(-900, -900, 2900, 3400), linear({0, -200}, mix(sky, TEAL, 0.5f), {0, 1300}, mix(sky, PAPER, 0.5f), 5));
  c.fill(circle(800, 420, 150), alpha(PAPER, 0.35f)); c.fill(circle(800, 420, 104), GOLD);
  for (int i = 0; i < 3; i++) { float x = 140 + i * 430 + 40 * (float)std::sin(t * 0.3 + i); c.fill(ellipse(x, 300 + i * 120, 150, 44), alpha(PAPER, 0.85f)); c.fill(ellipse(x + 90, 284 + i * 120, 90, 40), alpha(PAPER, 0.85f)); }
  c.layer(0.6f);
  c.fill(blob({{-900, 1250}, {-300, 1050}, {200, 1190}, {700, 1010}, {1300, 1180}, {2000, 1060}, {2000, 2400}, {-900, 2400}}, 0.9f), mix(MOSS, TEAL, 0.45f));
  c.layer(0.85f);
  c.fill(blob({{-900, 1330}, {-200, 1230}, {500, 1320}, {1100, 1220}, {2000, 1310}, {2000, 2400}, {-900, 2400}}, 0.9f), MOSS);
  c.layer(1);
  c.fill(rect(-900, GROUND, 2900, 1200), linear({0, GROUND}, mix(MOSS, GOLD, 0.35f), {0, GROUND + 560}, mix(MOSS, BROWN, 0.45f), 4));
  c.fill(rect(-900, GROUND - 4, 2900, 10), INK);
}
}  // namespace outdoors
