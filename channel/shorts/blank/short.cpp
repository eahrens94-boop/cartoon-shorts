// short.cpp - one short. Copy the folder "blank", then change story.txt, szenen.md and scenes.h.
//
// build (in this folder):   g++ -std=c++17 -O2 -pthread short.cpp -o short
//        on Windows:        g++ -std=c++17 -O2 -static short.cpp -o short.exe
// run:   ./short draft      half size, fast          ./short render     1080 x 1920
#include "scenes.h"
#include "../../library/figures/dog.h"          // for the two addSheet lines below: put your own figures here
#include "../../library/figures/person.h"

int main(int argc, char** argv) {
  toon::Short s;
  s.style = look::style();
  if (!s.loadWords("words.txt")) { std::fprintf(stderr, "words.txt not found: start the program from the folder of this short\n"); return 1; }
  s.voiceFile = "voice.wav";                       // the recording of story.txt; without it the short has music and effects only
  s.captions.style.hot = look::GOLD;
  scenes::build(s);
  scenes::sound(s);
  s.addSheet(person::figure());                    // ./short character out/sheet.png
  s.addSheet(dog::figure());                       // ./short character out/sheet2.png 2
  return toon::run(s, argc, argv);
}
