// props/painting.h - framed pictures for a gallery wall. Centre at (x, y), w and h are the picture without frame.
#pragma once
#include "../style.h"

namespace painting {
using namespace toon;
enum Kind { LADY, LANDSCAPE, FRUIT, SHIP, CUBIST };

// eyeX: where the lady looks (-1..1). glow: 0..1 brightens the frame.
inline void draw(Canvas& c, float x, float y, float w, float h, Kind kind, float eyeX = 0, float glow = 0) {
  using namespace look;
  const float f = std::min(w, h) * 0.16f;                         // frame width
  c.save(); c.translate(x, y);
  c.outlined([&] {
    c.part(roundRect(-w / 2 - f, -h / 2 - f, w + 2 * f, h + 2 * f, f * 0.35f), mix(GOLD, PAPER, glow * 0.5f));
    c.part(rect(-w / 2, -h / 2, w, h), kind == LADY ? MOSS : kind == LANDSCAPE ? mix(TEAL, PAPER, 0.55f) : kind == FRUIT ? mix(BROWN, INK, 0.35f) : kind == SHIP ? mix(NAVY, TEAL, 0.5f) : CREAM, 0);
    c.clip(rect(-w / 2, -h / 2, w, h));
    float u = std::min(w, h) / 200;                               // picture units
    if (kind == LADY) {
      c.fill(blob({{-w / 2, h * 0.05f}, {-w * 0.2f, -h * 0.08f}, {w * 0.1f, h * 0.02f}, {w / 2, -h * 0.06f}, {w / 2, h / 2}, {-w / 2, h / 2}}, 0.8f), mix(MOSS, NAVY, 0.45f));   // far hills
      c.fill(blob({{0, -78 * u}, {56 * u, -52 * u}, {66 * u, 30 * u}, {84 * u, 140 * u}, {-84 * u, 140 * u}, {-66 * u, 30 * u}, {-56 * u, -52 * u}}), mix(BROWN, INK, 0.45f));        // hair and veil
      c.fill(blob({{-70 * u, 60 * u}, {0, 34 * u}, {70 * u, 60 * u}, {92 * u, 150 * u}, {-92 * u, 150 * u}}), mix(NAVY, INK, 0.35f));                                             // dress
      c.fill(ellipse(0, -18 * u, 40 * u, 50 * u), SKIN);
      c.fill(blob({{-18 * u, 30 * u}, {18 * u, 30 * u}, {26 * u, 62 * u}, {-26 * u, 62 * u}}), SKIN);                                                                           // neck
      c.fill(ellipse(0, 112 * u, 46 * u, 16 * u), SKIN);                                                                                                                       // folded hands
      for (float s : {-1.f, 1.f}) { c.fill(ellipse(s * 16 * u, -24 * u, 8 * u, 5 * u), PAPER); c.fill(circle(s * 16 * u + eyeX * 4 * u, -24 * u, 4 * u), INK); }
      c.stroke(curve({{-14 * u, 6 * u}, {0, 11 * u}, {15 * u, 4 * u}}), 2.6f * u, INK, true);                                                                                   // the smile
    } else if (kind == LANDSCAPE) {
      c.fill(circle(w * 0.22f, -h * 0.18f, 22 * u), GOLD);
      c.fill(blob({{-w / 2, h * 0.1f}, {-w * 0.15f, -h * 0.12f}, {w * 0.15f, h * 0.12f}, {w / 2, 0}, {w / 2, h / 2}, {-w / 2, h / 2}}, 0.8f), MOSS);
      c.fill(blob({{-w / 2, h * 0.3f}, {0, h * 0.18f}, {w / 2, h * 0.32f}, {w / 2, h / 2}, {-w / 2, h / 2}}, 0.8f), mix(MOSS, NAVY, 0.4f));
    } else if (kind == FRUIT) {
      c.fill(rect(-w / 2, h * 0.22f, w, h), BROWN);
      c.fill(circle(-22 * u, 18 * u, 30 * u), RED); c.fill(circle(26 * u, 24 * u, 26 * u), GOLD); c.fill(ellipse(4 * u, -14 * u, 22 * u, 28 * u), MOSS);
    } else if (kind == SHIP) {
      c.fill(rect(-w / 2, h * 0.18f, w, h), NAVY);
      c.fill(polygon({{-46 * u, 16 * u}, {46 * u, 16 * u}, {30 * u, 44 * u}, {-30 * u, 44 * u}}), BROWN);
      c.fill(polygon({{-4 * u, -64 * u}, {-4 * u, 8 * u}, {-44 * u, 8 * u}}), PAPER); c.fill(polygon({{6 * u, -44 * u}, {6 * u, 8 * u}, {38 * u, 8 * u}}), CREAM);
    } else {                                                        // a face out of blocks
      c.fill(polygon({{-50 * u, -70 * u}, {30 * u, -84 * u}, {56 * u, 30 * u}, {-10 * u, 90 * u}, {-60 * u, 20 * u}}), GOLD);
      c.fill(polygon({{30 * u, -84 * u}, {56 * u, 30 * u}, {4 * u, 4 * u}}), TEAL); c.fill(polygon({{-60 * u, 20 * u}, {-10 * u, 90 * u}, {4 * u, 4 * u}}), RED);
      c.fill(circle(-22 * u, -26 * u, 13 * u), PAPER); c.fill(circle(-20 * u, -26 * u, 6 * u), INK);
      c.fill(ellipse(28 * u, -2 * u, 10 * u, 15 * u), PAPER); c.fill(circle(28 * u, 2 * u, 5 * u), INK);
      c.stroke(polygon({{2 * u, -44 * u}, {16 * u, 22 * u}, {-8 * u, 24 * u}}), 5 * u, INK);
      c.stroke(curve({{-28 * u, 50 * u}, {-6 * u, 44 * u}, {12 * u, 58 * u}}), 6 * u, INK, true);
    }
    c.unclip();
    c.stroke(rect(-w / 2, -h / 2, w, h), c.style.inner, c.style.ink);
  });
  c.restore();
}
}  // namespace painting
