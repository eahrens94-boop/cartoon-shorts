// scenes.h - the scenes of this short. One function per scene; every cut and every change of
// expression sits on a spoken word (s.word("...") is the moment that word starts).
#pragma once
#include "../../library/figures/handyman.h"
#include "../../library/sets/gallery.h"

namespace scenes {
using namespace toon;
using namespace look;

// rays turning slowly behind something important
inline void sunburst(Canvas& c, float x, float y, float radius, Color a, Color b, float turn) {
  c.fill(rect(x - radius, y - radius, 2 * radius, 2 * radius), a);
  for (int i = 0; i < 12; i++) { Vec2 p = fromAngle(turn + i * 30.f, radius * 1.5f), q = fromAngle(turn + i * 30.f + 15, radius * 1.5f); c.fill(polygon({{x, y}, {x + p.x, y + p.y}, {x + q.x, y + q.y}}), b); }
}
// heads and raised arms seen from behind
inline void crowd(Canvas& c, double t, float rise) {
  for (int i = 0; i < 9; i++) {
    float x = 60 + i * 120 + 30 * noise1(i * 3.1f), up = ease::outBack(seg(t, 0.15 + 0.07 * ((i * 5) % 9), 0.4)) * rise, y = 2060 - up * (470 + 70 * noise1(i * 1.7f, 3)) + 8 * std::sin((float)t * 5 + i);
    Color col = mix(NAVY, INK, 0.25f + 0.2f * (i % 3));
    c.outlined([&] {
      c.part(roundRect(x - 85, y + 40, 170, 400, 60), col, 0.5f); c.part(circle(x, y, 62), col, 0.5f);
      if (i % 2 == 0) { c.part(capsule({x + 70, y + 90}, {x + 96, y - 110}, 24, 20), col, 0.5f); c.part(roundRect(x + 66, y - 170, 62, 84, 10), i % 4 == 0 ? PAPER : GOLD, 0.4f); }
    });
  }
}
inline void bars(Canvas& c, float drop) {                      // prison bars falling in from above; drop 0..1
  float y = -2100 * (1 - drop);
  for (int i = 0; i < 6; i++) { float x = 90 + i * 180; c.outlined([&] { c.part(roundRect(x - 22, y - 200, 44, 2400, 20), mix(NAVY, PAPER, 0.35f)); }); }
}
inline Expr whistle() { Expr e; e.browLift[0] = e.browLift[1] = 0.5f; e.eyeOpen[0] = e.eyeOpen[1] = 0.8f; e.mouthWidth = 0.34f; e.mouthOpen = 0.42f; e.mouthCurve = 0; return e; }

inline void build(Short& s) {
  auto W = [&](const char* w, int nth = 0) { return s.word(w, nth); };
  const double lead = 0.27;                                     // a cut that belongs to "The museum" starts with the "The"

  // 1  In 1911,
  { Scene& sc = s.cut("the hall", 0, [](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyEye = std::sin((float)f.t * 2.4f); gallery::draw(c, o);
    });
    sc.cam.key(0, 540, 1040, 1.0f).key(1.2, 540, 990, 1.22f).key(2.4, 540, 940, 1.5f); }

  // 2  a handyman walked out of the Louvre
  { Scene& sc = s.cut("he walks", W("handyman") - 0.2, [](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyOnWall = false; o.rope = false; gallery::draw(c, o);
      Pose p; p.x = tween(f.t, 0, f.dur, 60, 760, ease::linear); p.y = 1490; p.size = 0.95f; p.walk = (float)f.t * 1.9f; p.armR = 8; p.foreR = -70; p.armL = 10;
      p.face = face::suspicious(); p.look(LookTrack().at(0, 0.8f).at(0.9, -0.9f).at(1.7, 0.8f).get(f.t)); p.lids = blink(f.T);
      handyman::Extra x; x.bulge = 1;
      c.shadow(p.x, p.y + 4, 210, 34); handyman::draw(c, p, x);
    });
    sc.cam.key(0, 330, 1040, 1.12f).key(1.3, 560, 1025, 1.22f).key(2.6, 800, 1010, 1.3f); }

  // 3  with the Mona Lisa under his smock.
  { double t0 = W("with the"), tSmock = W("smock") - t0;
    Scene& sc = s.cut("under the smock", t0, [tSmock](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyOnWall = false; o.rope = false; gallery::draw(c, o);
      Pose p; p.x = 540; p.y = 1490; p.size = 0.95f; p.armL = 14; p.armR = 20; p.foreR = -104 + 10 * std::sin((float)f.t * 9);      // he pats the bulge
      p.face = ExprTrack().at(0, face::suspicious()).at(tSmock, face::happy()).get(f.t);
      p.look(LookTrack().at(0, -0.9f).at(0.7, 0.9f).at(tSmock - 0.1, 0).get(f.t)); p.lids = blink(f.T);
      p.squash = -0.05f * ease::outBack(seg(f.t, tSmock, 0.3)) * (1 - seg(f.t, tSmock + 0.3, 0.3));
      handyman::Extra x; x.bulge = 1;
      c.shadow(p.x, p.y + 4, 210, 34); handyman::draw(c, p, x);
    });
    sc.cam.key(0, 520, 1030, 1.7f).key(1.4, 545, 1010, 1.95f).key(2.8, 560, 992, 2.2f); }

  // 4  It was a Monday.
  { Scene& sc = s.cut("monday", W("It was"), [](Canvas& c, const Frame& f) {
      c.layer(0.5f); sunburst(c, 540, 760, 2600, TEAL, mix(TEAL, PAPER, 0.10f), (float)f.t * 14);
      c.layer(1); float pop = ease::outBack(seg(f.t, 0.05, 0.35));
      things::calendarPage(c, 540, 700 + 30 * (1 - pop), 1.25f * pop, -5 + 3 * std::sin((float)f.t * 3), "MON", "AUGUST 21");
    });
    sc.cam.key(0, 540, 960, 1.0f).key(1.6, 540, 930, 1.14f); }

  // 5  The museum was closed.
  { Scene& sc = s.cut("closed", W("museum") - lead, [](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyEye = -0.6f; gallery::draw(c, o);
      float swing = 5 * std::sin((float)f.t * 3.2f) * (float)std::exp(-f.t * 0.8);
      c.save(); c.translate(540, 1300); c.rotate(swing);                                        // the sign on the rope
      c.outlined([&] { c.part(roundRect(-170, 0, 340, 130, 16), PAPER, 0.5f); }); drawText(c, "CLOSED", 0, 94, 84, RED, 0.5f);
      c.restore();
      Pose p; p.x = tween(f.t, 0.3, 0.7, 1330, 1120, ease::outBack); p.y = 1490; p.size = 0.95f; p.lean = -9; p.face = face::suspicious(); p.armL = 30; p.foreL = 60;
      p.look(LookTrack().at(0, -0.9f).get(f.t + 1)); p.lids = blink(f.T);
      c.shadow(p.x, p.y + 4, 210, 34); handyman::draw(c, p);
    });
    sc.cam.key(0, 500, 1050, 1.0f).key(1.0, 560, 1040, 1.06f).key(2.0, 640, 1030, 1.14f); }

  // 6  He lifted her off the wall and left.
  { double t0 = W("He lifted"), tOff = W("off") - t0, tLeft = W("left") - t0 - 0.25;
    Scene& sc = s.cut("he takes her", t0, [tOff, tLeft](Canvas& c, const Frame& f) {
      bool taken = f.t >= tOff; float hide = ease::inOutCubic(seg(f.t, tOff + 0.35, 0.45));     // into the smock
      gallery::Options o; o.ladyOnWall = !taken; o.rope = false; o.ladyEye = -1; gallery::draw(c, o);
      Pose p; p.x = 236 - 520 * ease::inCubic(seg(f.t, tLeft, 1.0)); p.y = 1490; p.size = 0.95f; p.armL = 12;
      p.armR = tween(f.t, 0.05, 0.4, 20, 118, ease::outBack) - 96 * hide; p.foreR = tween(f.t, 0.05, 0.4, 0, 22) - 110 * hide;
      p.face = ExprTrack().at(0, face::suspicious()).at(tOff, face::scared(), 0.25).at(tOff + 0.5, face::happy()).get(f.t);
      p.look(LookTrack().at(0, 0.9f).at(tOff + 0.5, 0).at(tLeft, -0.9f).get(f.t)); p.lids = blink(f.T);
      if (f.t >= tLeft) p.walk = (float)(f.t - tLeft) * 2.2f;
      handyman::Extra x; x.bulge = hide;
      if (taken && hide < 0.98f) x.carry = [hide](Canvas& c, Vec2, Vec2 hand) { painting::draw(c, hand.x + 30 * (1 - hide), hand.y - 60 * (1 - hide), 200 * (1 - 0.3f * hide), 284 * (1 - 0.3f * hide), painting::LADY, -1); };
      c.shadow(p.x, p.y + 4, 210, 34); handyman::draw(c, p, x);
    });
    sc.cam.key(0, 440, 1010, 1.25f).key(1.2, 410, 1000, 1.36f).key(2.6, 330, 1020, 1.22f); }

  // 7  Nobody noticed for a whole day.
  { Scene& sc = s.cut("nobody noticed", W("Nobody"), [](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyOnWall = false; gallery::draw(c, o);
      c.layer(0.9f); things::clock(c, 540, 400, 96, 9 + (float)f.t * 8.5f);
    });
    sc.cam.key(0, 540, 900, 1.25f).key(1.4, 540, 880, 1.5f).key(2.8, 540, 860, 1.8f); }

  // 8  Then Paris went wild.
  { Scene& sc = s.cut("the news", W("Then"), [](Canvas& c, const Frame& f) {
      c.layer(0.5f); sunburst(c, 540, 760, 2600, RED, mix(RED, GOLD, 0.25f), (float)f.t * 40);
      c.layer(1); float in = ease::outBack(seg(f.t, 0, 0.45));
      things::newspaper(c, 540, 660, 0.25f + 1.0f * in, -6 + 540 * (1 - ease::outCubic(seg(f.t, 0, 0.45))), "MONA LISA", "GONE!");
    });
    sc.cam.key(0, 540, 960, 1.0f).key(1.5, 540, 900, 1.16f); }

  // 9  Police questioned Picasso.
  { double t0 = W("Police"), tName = W("Picasso") - t0;
    Scene& sc = s.cut("the suspect", t0, [tName](Canvas& c, const Frame& f) {
      c.layer(1); c.fill(rect(-900, -400, 2900, 2800), mix(NAVY, INK, 0.45f));
      float sway = 60 * std::sin((float)f.t * 2.2f);                                             // one lamp, swinging
      c.fill(polygon({{540 + sway * 0.2f, -200}, {540 + sway + 520, 1700}, {540 + sway - 520, 1700}}), alpha(GOLD, 0.16f));
      c.fill(polygon({{540 + sway * 0.2f, -200}, {540 + sway + 330, 1700}, {540 + sway - 330, 1700}}), alpha(PAPER, 0.12f));
      c.save(); c.translate(540, 720); c.rotate(1.6f * std::sin((float)f.t * 21));              // he trembles
      painting::draw(c, 0, 0, 440, 560, painting::CUBIST);
      c.restore();
      float q = ease::outBack(seg(f.t, tName, 0.3));
      if (q > 0.01f) { c.save(); c.translate(860, 330); c.scale(q); c.rotate(12); drawTextOutlined(c, "?", 0, 0, 420, GOLD, INK, 22, 0.5f); c.restore(); }
    });
    sc.cam.key(0, 540, 1000, 1.0f).key(1.3, 555, 950, 1.12f).key(2.6, 580, 900, 1.26f); }

  // 10  For two years she lay in a trunk in his room.
  { double t0 = W("For two"), tTrunk = W("trunk") - t0;
    Scene& sc = s.cut("the trunk", t0, [tTrunk](Canvas& c, const Frame& f) {
      gallery::room(c);
      float peek = ease::outBack(seg(f.t, tTrunk - 0.9, 0.3)) * (1 - ease::inCubic(seg(f.t, tTrunk, 0.12)));       // the lid lifts, he slams it
      c.shadow(380, 1500, 250, 34);
      if (peek > 0.02f) { c.fill(rect(210, 1500 - 250, 340, 60), INK); for (float sx : {-1.f, 1.f}) { c.fill(ellipse(380 + sx * 34, 1500 - 222, 20, 13 * peek), PAPER); c.fill(circle(380 + sx * 34 + 6, 1500 - 222, 7 * peek), INK); } }
      things::trunk(c, 380, 1500, 0.22f * peek);
      Pose p; p.x = 760; p.y = 1500; p.size = 0.95f; p.armR = 14; p.armL = tween(f.t, tTrunk - 0.05, 0.14, 24, 74, ease::outCubic); p.foreL = tween(f.t, tTrunk - 0.05, 0.14, 20, -34, ease::outCubic);
      p.lean = -6 * seg(f.t, tTrunk - 0.05, 0.14);
      p.face = ExprTrack().at(0, whistle()).at(tTrunk - 0.75, face::scared(), 0.22).at(tTrunk + 0.35, whistle()).get(f.t);
      p.look(LookTrack().at(0, 0.5f, -0.6f).at(tTrunk - 0.8, -0.95f, 0.5f).at(tTrunk + 0.5, 0.4f, -0.5f).get(f.t)); p.lids = blink(f.T);
      c.shadow(p.x, p.y + 4, 210, 34); handyman::draw(c, p);
      c.layer(1.15f);                                                                           // the years fly past in front
      const char* years[3] = {"1911", "1912", "1913"};
      for (int i = 0; i < 3; i++) { float u = seg(f.t, 0.15 + i * 0.75, 1.5); if (u > 0 && u < 1) things::calendarPage(c, 1250 - 1500 * u, 330 + 60 * std::sin(u * 6 + i), 0.52f, 30 - 70 * u, years[i], "YEAR"); }
    });
    sc.cam.key(0, 600, 1090, 1.0f).key(1.6, 570, 1085, 1.1f).key(3.3, 520, 1075, 1.24f); }

  // 11  He was caught trying to sell her in Florence.
  { double t0 = W("He was"), tSell = W("sell") - t0;
    Scene& sc = s.cut("caught", t0, [tSell](Canvas& c, const Frame& f) {
      c.layer(0.9f); c.fill(rect(-900, -400, 2900, 2800), mix(GOLD, PAPER, 0.45f));
      for (int i = -1; i < 4; i++) { float x = 100 + i * 440; c.fill(roundRect(x, 300, 300, 1200, 150), mix(GOLD, BROWN, 0.25f)); c.fill(roundRect(x + 30, 330, 240, 1200, 120), mix(TEAL, PAPER, 0.55f)); }      // arcades
      c.layer(1); c.fill(rect(-900, gallery::FLOOR, 2900, 800), linear({0, gallery::FLOOR}, mix(BROWN, GOLD, 0.45f), {0, gallery::FLOOR + 560}, mix(BROWN, GOLD, 0.15f), 4)); c.fill(rect(-900, gallery::FLOOR - 4, 2900, 10), INK);
      float drop = ease::outBounce(seg(f.t, tSell + 0.1, 0.55)); bool caught = f.t > tSell + 0.3;
      Pose p; p.x = 500; p.y = 1490; p.size = 0.95f; p.armL = 16; p.armR = caught ? 150 : 84 + 6 * std::sin((float)f.t * 7); p.foreR = caught ? 20 : 26; if (caught) { p.armL = 150; p.foreL = 20; }
      p.face = ExprTrack().at(0, face::happy()).at(tSell + 0.3, face::scared(), 0.25).get(f.t); p.lids = blink(f.T);
      p.squash = 0.10f * (float)std::sin(PI * seg(f.t, tSell + 0.3, 0.3));
      handyman::Extra x;
      if (!caught) x.carry = [](Canvas& c, Vec2, Vec2 hand) {
        painting::draw(c, hand.x + 40, hand.y - 150, 200, 284, painting::LADY, 0.8f);
        c.save(); c.translate(hand.x + 150, hand.y + 40); c.rotate(14); c.outlined([&] { c.part(roundRect(-74, -40, 148, 80, 12), RED, 0.4f); }); drawText(c, "SALE", 0, 22, 56, PAPER, 0.5f); c.restore();
      };
      c.shadow(p.x, p.y + 4, 210, 34); handyman::draw(c, p, x);
      c.layer(1.12f); if (drop > 0) bars(c, drop);
    });
    sc.cam.key(0, 600, 1050, 1.18f).key(1.5, 580, 1065, 1.1f).key(3.0, 540, 1080, 1.0f); }

  // 12  Here is the twist:
  { double t0 = W("Here is"), tTwist = W("twist") - t0;
    Scene& sc = s.cut("the twist", t0, [tTwist](Canvas& c, const Frame& f) {
      c.layer(0.9f); c.fill(rect(-900, -400, 2900, 2800), mix(NAVY, INK, 0.2f));
      c.layer(1);
      Pose p; p.x = 540; p.y = 1490; p.size = 0.95f; p.armL = p.armR = 14;
      p.face = ExprTrack().at(0, face::sad()).at(tTwist, face::suspicious(), 0.25).get(f.t);
      p.look(LookTrack().at(0, 0, 0.6f).at(tTwist, 0.9f, -0.3f).get(f.t)); p.lids = blink(f.T + 0.4);
      handyman::draw(c, p);
      c.layer(1.12f); bars(c, 1);
    });
    sc.cam.key(0, 540, 1000, 1.7f).key(0.7, 545, 980, 1.95f).key(1.4, 555, 962, 2.3f); }

  // 13  before the theft,
  { Scene& sc = s.cut("before", W("before"), [](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyEye = std::sin((float)f.t * 3.3f); o.rope = false; gallery::draw(c, o);
    });
    sc.cam.key(0, 540, 874, 2.6f).key(0.7, 540, 884, 2.35f).key(1.4, 540, 896, 2.0f); }

  // 14  few people outside the art world knew her.
  { Scene& sc = s.cut("nobody cares", W("few"), [](Canvas& c, const Frame& f) {
      gallery::Options o; o.ladyEye = -0.7f; gallery::draw(c, o);
      c.layer(1); float a = (float)f.t * 2.6f; Vec2 fly(700 + 190 * std::cos(a) + 50 * std::sin(a * 3.1f), 760 + 110 * std::sin(a * 1.7f));    // only a fly is interested
      c.fill(circle(fly.x, fly.y, 9), INK); c.fill(ellipse(fly.x - 8, fly.y - 9, 10, 5, 30 * std::sin((float)f.t * 60)), alpha(PAPER, 0.8f));
    });
    sc.cam.key(0, 430, 1050, 0.96f).key(1.5, 540, 1040, 1.0f).key(3.0, 660, 1030, 1.06f); }

  // 15  The thief made her the most famous painting on earth.
  { double t0 = W("thief") - lead, tFamous = W("famous") - t0;
    Scene& sc = s.cut("famous", t0, [tFamous](Canvas& c, const Frame& f) {
      float glow = ease::outCubic(seg(f.t, 0.1, 0.6));
      gallery::Options o; o.ladyGlow = glow; o.ladyEye = 0; o.rope = false; gallery::draw(c, o);
      c.layer(0.9f);
      for (int i = 0; i < 12; i++) { Vec2 p = fromAngle((float)f.t * 22 + i * 30.f, 760), q = fromAngle((float)f.t * 22 + i * 30.f + 13, 760); c.fill(polygon({{540, 800}, {540 + p.x, 800 + p.y}, {540 + q.x, 800 + q.y}}), alpha(GOLD, 0.34f * glow)); }
      painting::draw(c, 540, 800, 190, 270, painting::LADY, 0, glow);
      c.layer(1.1f); crowd(c, f.t, 1);
      c.layer(1.25f);
      Pose p; p.x = 860; p.y = 3000 - 640 * ease::outBack(seg(f.t, tFamous + 0.25, 0.4)); p.size = 1.25f; p.headTurn = -0.5f; p.eyeX = -0.4f; p.armR = 10; p.armL = 10;
      p.face = face::happy(); p.face.eyeOpen[1] = (f.t > tFamous + 0.95) ? 0.0f : 1.0f; p.lids = 1;
      handyman::draw(c, p);
    });
    sc.cam.key(0, 540, 900, 1.6f).key(1.2, 540, 980, 1.3f).key(2.4, 540, 1030, 1.1f).key(3.9, 540, 1050, 1.02f); }

  s.finish(s.wordsEnd() + 0.7);
}

// Music and effects. Every effect sits on a cut or on something that moves.
inline void sound(Short& s) {
  s.sound = [&s](Mix& m, double seconds) {
    MusicStyle ms; ms.bpm = 104; ms.key = 57; ms.minor = true; ms.chords = {0, 5, 3, 4}; m.setMusic(music(seconds, ms));
    auto W = [&](const char* w, int nth = 0) { return s.word(w, nth); };
    for (const char* w : {"It was", "For two", "Here is"}) m.fx(sfx::whoosh(0.32f, 0.35f), W(w) - 0.16, 0.4f);                                       // air only on the jumps in time
    for (int k = 0; k < 5; k++) m.fx(sfx::thud(0.3f, 10 + k), W("handyman") + 0.1 + k * 0.53, 0.45f, -0.5f + k * 0.25f);                            // steps
    m.fx(sfx::rustle(0.5f), W("smock") - 0.1, 0.8f);
    m.fx(sfx::pop(), W("It was") + 0.08, 0.7f);
    m.fx(sfx::knock(0.9f), W("off"), 0.9f, 0.2f); m.fx(sfx::rustle(0.6f, 9), W("off") + 0.35, 0.8f);
    for (int k = 0; k < 6; k++) m.fx(sfx::click(1.4f, 20 + k), W("Nobody") + 0.2 + k * 0.42, 0.35f);                                                // the clock
    m.fx(sfx::whoosh(0.5f, 0.8f, 30), W("Then") - 0.05, 0.9f); m.fx(sfx::thud(0.5f), W("Then") + 0.42, 0.7f);
    m.fx(sfx::pop(0.8f), W("Picasso"), 0.8f, 0.4f);
    m.fx(sfx::knock(0.7f, 40), W("trunk") - 0.85, 0.5f, -0.4f); m.fx(sfx::thud(0.9f, 41), W("trunk"), 1.0f, -0.4f);
    m.fx(sfx::riser(0.7f), W("sell") - 0.55, 0.6f); m.fx(sfx::knock(0.6f, 50), W("sell") + 0.35, 1.0f); m.fx(sfx::thud(1.0f, 51), W("sell") + 0.37, 1.0f);
    m.fx(sfx::ding(79, 1.4f), W("twist"), 0.8f);
    m.fx(sfx::riser(0.9f, 60), W("thief") - 1.1, 0.5f); m.fx(sfx::ding(84, 1.8f), W("famous"), 0.9f); m.fx(sfx::pop(1.2f), W("famous") + 0.3, 0.6f, 0.5f);
  };
}
}  // namespace scenes
