// scenes.h - the scenes of this short, one block per row of szenen.md.
// Cuts and changes of expression sit on spoken words: s.word("works") is the moment that word starts.
#pragma once
#include "../../library/figures/dog.h"
#include "../../library/figures/person.h"
#include "../../library/sets/outdoors.h"

namespace scenes {
using namespace toon;
using namespace look;

inline void build(Short& s) {
  auto W = [&](const char* w, int nth = 0) { return s.word(w, nth); };

  // 1  It works!
  { double tWorks = W("works");
    Scene& sc = s.cut("hello", 0, [tWorks](Canvas& c, const Frame& f) {
      outdoors::draw(c, f.T);
      c.layer(1);
      Pose p; p.x = 640; p.y = 1490; p.size = 0.95f;
      p.armR = tween(f.t, tWorks, 0.3, 14, 150, ease::outBack) + 14 * std::sin((float)f.t * 11) * seg(f.t, tWorks + 0.3, 0.1);     // the arm goes up and waves
      p.foreR = tween(f.t, tWorks, 0.3, 8, 24, ease::outBack);
      p.face = ExprTrack().at(0, face::neutral()).at(tWorks, face::happy()).get(f.t);                                             // changes with a bounce
      p.look(LookTrack().at(0, -0.6f).at(tWorks - 0.2, 0).get(f.t));                                                              // eyes first, then the head
      p.lids = blink(f.T);
      p.squash = -0.06f * (float)std::sin(PI * seg(f.t, tWorks, 0.35));                                                           // a little hop
      c.shadow(p.x, p.y + 4, 205, 34);
      person::draw(c, p);
      Pose d; d.x = 250; d.y = 1730; d.size = 0.66f;                                                                             // the dog looks up at the person
      d.face = ExprTrack().at(0, face::neutral()).at(tWorks + 0.1, face::happy()).get(f.t);
      d.look(LookTrack().at(0, 0.2f, -0.2f).at(tWorks, 0.6f, -0.6f).get(f.t)); d.lids = blink(f.T, 5);
      dog::Extra wag; wag.tail = 24 * std::sin((float)f.t * 16) * seg(f.t, tWorks, 0.2);
      c.shadow(d.x + 10, d.y + 4, 190, 26);
      dog::draw(c, d, wag);
    });
    sc.cam.key(0, 500, 1080, 1.0f).key(1.5, 530, 1060, 1.10f).key(3.0, 570, 1045, 1.2f); }                                       // never stands still

  s.finish(3.0);
}

inline void sound(Short& s) {
  s.sound = [&s](Mix& m, double seconds) {
    m.setMusic(music(seconds));
    m.fx(sfx::whoosh(0.4f), 0.0, 0.5f);
    m.fx(sfx::pop(), s.word("works"), 0.8f);
  };
}
}  // namespace scenes
