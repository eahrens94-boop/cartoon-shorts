// chart.cpp - draws a list of numbers as a curve: the tension of a story, scene by scene.
//
//   chart tension.txt out.png ["title"]
//
// tension.txt: one line per scene, a number from 0 to 10 and then a short label:
//   8 a handyman walks out with the Mona Lisa
//   3 it was a Monday
//
// build (in the folder tools): g++ -std=c++17 -O2 -pthread chart.cpp -o chart        needs: ffmpeg
#include "../toolbox/toon_run.h"
using namespace toon;

int main(int argc, char** argv) {
  if (argc < 3) { std::fprintf(stderr, "usage: chart numbers.txt out.png [\"title\"]\n"); return 1; }
  std::ifstream f(argv[1]); std::string line; std::vector<std::pair<float, std::string>> rows;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    std::istringstream is(line); float v; if (!(is >> v)) continue; std::string label; std::getline(is, label);
    size_t a = label.find_first_not_of(" \t"); rows.push_back({clampf(v, 0, 10), a == std::string::npos ? "" : label.substr(a)});
  }
  if (rows.size() < 2) { std::fprintf(stderr, "%s needs at least two lines like: 7 the door opens\n", argv[1]); return 1; }
  const Color paper = rgb(0xF3EDE2), ink = rgb(0x1E1A26), red = rgb(0xD9503F), soft = mix(paper, ink, 0.16f);
  Image im(1920, 1080); Canvas c(im, 1920, 1080); c.clear(paper);
  drawText(c, argc > 3 ? argv[3] : "Tension", 90, 110, 60, ink);
  const float x0 = 150, x1 = 1640, y0 = 200, y1 = 760; int n = (int)rows.size();
  for (int k = 0; k <= 10; k += 5) { float y = y1 - (y1 - y0) * k / 10; c.stroke(segment({x0, y}, {x1, y}), 3, soft); drawText(c, std::to_string(k), x0 - 30, y + 12, 34, mix(paper, ink, 0.6f), 1); }
  std::vector<Vec2> pts; for (int i = 0; i < n; i++) pts.push_back({x0 + (x1 - x0) * i / (n - 1), y1 - (y1 - y0) * rows[i].first / 10});
  Path area = curve(pts, 0.6f); area.lineTo(x1, y1).lineTo(x0, y1).close(); c.fill(area, alpha(red, 0.16f));
  c.stroke(curve(pts, 0.6f), 10, red);
  for (int i = 0; i < n; i++) {
    c.fill(circle(pts[i].x, pts[i].y, 15), ink); c.fill(circle(pts[i].x, pts[i].y, 8), paper);
    drawText(c, std::to_string(i + 1), pts[i].x, y1 + 50, 32, ink, 0.5f);
    std::string label = rows[i].second; if (label.size() > 24) label = label.substr(0, 22) + "...";
    c.save(); c.translate(pts[i].x + 6, y1 + 84); c.rotate(38); drawText(c, label, 0, 0, 26, mix(paper, ink, 0.7f), 0); c.restore();
  }
  return detail::writeStill(im, argv[2]) ? 0 : 1;
}
