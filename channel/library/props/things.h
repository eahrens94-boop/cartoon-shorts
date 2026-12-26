// props/things.h - small props, first drawn for the example short: trunk, newspaper, calendar page,
// wall clock, rope post. Props for your own shorts go into files of their own next to this one.
#pragma once
#include "../style.h"

namespace things {
using namespace toon;
using namespace look;

// A travel trunk standing on the ground at (x, y). open: 0 shut .. 1 lid up.
inline void trunk(Canvas& c, float x, float y, float open = 0) {
  c.save(); c.translate(x, y);
  c.outlined([&] {
    c.part(roundRect(-190, -210, 380, 210, 16), BROWN);
    c.save(); c.translate(-190, -210); c.rotate(-open * 58);
    c.part(roundRect(0, -78, 380, 84, 26), mix(BROWN, GOLD, 0.18f));
    c.fill(rect(16, -44, 348, 12), INK);
    c.restore();
    for (float s : {-1.f, 1.f}) c.part(roundRect(s * 120 - 20, -210, 40, 210, 4), mix(BROWN, INK, 0.35f), 0.5f);     // straps
    c.part(roundRect(-26, -150, 52, 60, 8), GOLD, 0.6f); c.fill(circle(0, -116, 8), INK);                                // lock
  });
  c.restore();
}
// A newspaper with a headline, centre at (x, y). name: the title of the paper, in the language of the story.
inline void newspaper(Canvas& c, float x, float y, float size, float angle, const std::string& top, const std::string& bottom, const std::string& name = "THE DAILY POST") {
  c.save(); c.translate(x, y); c.rotate(angle); c.scale(size);
  c.outlined([&] {
    c.part(rect(-330, -430, 660, 860), PAPER, 0.5f);
    c.fill(rect(-290, -390, 580, 10), INK); drawText(c, name, 0, -318, std::min(58.f, 58 * 560 / std::max(1.f, textWidth(name, 58))), INK, 0.5f); c.fill(rect(-290, -290, 580, 10), INK);
    auto fit = [](const std::string& s) { return std::min(132.f, 132 * 560 / std::max(1.f, textWidth(s, 132))); };          // long headlines get smaller, they never leave the page
    drawText(c, top, 0, -150, fit(top), RED, 0.5f); drawText(c, bottom, 0, -20, fit(bottom), INK, 0.5f);
    c.fill(rect(-290, 40, 270, 300), mix(PAPER, INK, 0.22f));                                    // the photo: an empty frame
    c.stroke(rect(-250, 80, 190, 220), 14, mix(PAPER, INK, 0.55f));
    for (int i = 0; i < 9; i++) c.fill(rect(20, 50 + i * 34, i % 4 == 3 ? 180.f : 270.f, 12), mix(PAPER, INK, 0.35f));     // lines of text
  });
  c.restore();
}
// One page of a tear-off calendar, centre at (x, y).
inline void calendarPage(Canvas& c, float x, float y, float size, float angle, const std::string& big, const std::string& small) {
  c.save(); c.translate(x, y); c.rotate(angle); c.scale(size);
  c.outlined([&] {
    c.part(roundRect(-230, -270, 460, 540, 26), PAPER, 0.5f);
    c.part(roundRect(-230, -270, 460, 130, 26), RED, 0.4f);
    drawText(c, small, 0, -178, 76, PAPER, 0.5f); drawText(c, big, 0, 150, textWidth(big, 250) > 400 ? 250 * 400 / textWidth(big, 250) : 250, INK, 0.5f);
    for (float s : {-1.f, 1.f}) c.fill(circle(s * 120, -270, 16), INK);
  });
  c.restore();
}
// A wall clock, centre at (x, y). hours: time shown, e.g. 13.5 = half past one.
inline void clock(Canvas& c, float x, float y, float r, float hours) {
  c.save(); c.translate(x, y);
  c.outlined([&] { c.part(circle(0, 0, r), BROWN); c.part(circle(0, 0, r * 0.82f), PAPER, 0.4f); });
  for (int i = 0; i < 12; i++) { Vec2 d = fromAngle(i * 30.f); c.stroke(segment(d * (r * 0.64f), d * (r * 0.74f)), r * 0.05f, INK); }
  c.stroke(segment({0, 0}, fromAngle(hours * 30 - 90, r * 0.40f)), r * 0.09f, INK);
  c.stroke(segment({0, 0}, fromAngle(hours * 360 - 90, r * 0.62f)), r * 0.06f, RED);
  c.fill(circle(0, 0, r * 0.07f), INK);
  c.restore();
}
// A brass post with a red rope to the next post, standing at (x, y).
inline void ropePost(Canvas& c, float x, float y, float ropeTo = 0) {
  c.save(); c.translate(x, y);
  if (ropeTo != 0) { c.stroke(curve({{0, -250}, {ropeTo / 2, -170}, {ropeTo, -250}}), 30, INK); c.stroke(curve({{0, -250}, {ropeTo / 2, -170}, {ropeTo, -250}}), 16, RED); }
  c.outlined([&] { c.part(ellipse(0, -8, 54, 20), GOLD); c.part(roundRect(-13, -250, 26, 244, 8), GOLD); c.part(circle(0, -268, 26), GOLD); });
  c.restore();
}
}  // namespace things
