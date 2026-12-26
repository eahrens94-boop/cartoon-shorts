// style.h - the look of this channel in one place: palette, line, light.
// Every figure, prop and set takes its colours from here and nowhere else.
#pragma once
#include "../toolbox/toon_run.h"

namespace look {
using toon::Color; using toon::rgb;

// palette: eight tones plus ink and paper, and three skin tones
const Color INK    = rgb(0x1E1A26);   // lines
const Color PAPER  = rgb(0xF6EEDD);   // light surfaces, eyes, teeth
const Color SKIN   = rgb(0xF2C29B);
const Color SKIN_TAN  = rgb(0xCB9468);  // more skin tones: pass one to a figure's colours
const Color SKIN_DEEP = rgb(0x8C5B3D);
const Color RED    = rgb(0xD9503F);   // accent: one thing per picture
const Color GOLD   = rgb(0xE9B44C);   // frames, light
const Color TEAL   = rgb(0x3F8F8C);   // walls
const Color NAVY   = rgb(0x2F3A5F);   // trousers, night
const Color BROWN  = rgb(0x6B4530);   // wood, hair, shoes
const Color CREAM  = rgb(0xEADFC8);   // cloth
const Color MOSS   = rgb(0x7A9A5B);   // the odd green

inline toon::Style style() {
  toon::Style s;
  s.ink = INK;
  s.outer = 9;                        // line around a figure
  s.inner = 3.5f;                     // lines inside it
  s.light = {-0.62f, -0.78f};         // light from the upper left, always
  s.shadeDepth = 0.17f; s.shadeDark = 0.76f;
  s.lightDepth = 0.055f; s.lightAmount = 0.26f;
  s.groundShadow = rgb(0x1E1A26, 0.30f);
  return s;
}
}  // namespace look
