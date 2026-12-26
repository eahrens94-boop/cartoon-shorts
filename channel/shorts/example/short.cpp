// short.cpp - the example short: "The man who made the Mona Lisa famous".
//
// build (in this folder):   g++ -std=c++17 -O2 -pthread short.cpp -o short
//        on Windows:        g++ -std=c++17 -O2 -static short.cpp -o short.exe
// run:   ./short draft      half size, fast          ./short render     1080 x 1920
#include "scenes.h"

int main(int argc, char** argv) {
  toon::Short s;
  s.style = look::style();
  if (!s.loadWords("words.txt")) { std::fprintf(stderr, "words.txt not found: start the program from the folder of this short\n"); return 1; }
  s.voiceFile = "voice.wav";                       // record the lines of story.txt and put the file here
  s.captions.style.hot = look::GOLD;
  scenes::build(s);
  scenes::sound(s);
  s.addSheet(handyman::figure());                  // ./short character out/sheet.png
  return toon::run(s, argc, argv);
}
