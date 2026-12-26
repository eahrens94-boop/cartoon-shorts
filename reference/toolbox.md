# The toolbox

Everything the C++ toolbox offers. Include one file, `toolbox/toon_run.h`, and use `namespace toon`. The headers are short and commented; when in doubt, read the function there.

## Contents

- Files
- Coordinates
- Colours and numbers
- Shapes
- Drawing on the canvas
- The cartoon look: outline, shading, ground shadow
- Camera and layers
- Easing and timing
- Text
- Figures, poses, faces
- Scenes and the short
- Captions and word times
- Sound
- Commands of the finished program
- Helper programs in `tools/`

## Files

| File | Content |
|---|---|
| `toon.h` | vectors, colours, easing, paths and shapes, the rasteriser, style, camera, canvas |
| `toon_text.h` | font reader, text drawing, word times, captions |
| `toon_font.h` | the built-in font as data (Lilita One, SIL Open Font License, see `font/OFL.txt`) |
| `toon_figure.h` | expressions, looks, blinking, faces, poses, limbs, walk, character sheet |
| `toon_audio.h` | sound effects, music, voice, mix, WAV writer |
| `toon_run.h` | scenes, the short, rendering on all cores, the pipe to FFmpeg, the commands |

No library has to be installed. The only outside program is FFmpeg.

## Coordinates

The picture is 1080 wide and 1920 high in design units, origin top left, y grows downwards. A draft at half size uses the same numbers. Angles are in degrees. Times are in seconds.

## Colours and numbers

```cpp
Color c = rgb(0xD9503F);            // from a hex value
Color d = rgb(0x1E1A26, 0.30f);     // with opacity
mix(a, b, 0.5f)                     // between two colours
alpha(c, 0.5f)                      // same colour, more transparent
Vec2 p{100, 200};                   // a point; + - * work
lerp(a, b, u)   clamp01(u)   clampf(v, lo, hi)   noise1(x, seed)   PI
fromAngle(degrees, length)          // a vector: 0 points right, 90 points down
```

## Shapes

All return a `Path`.

```cpp
circle(cx, cy, r)                    ellipse(cx, cy, rx, ry, rotationDegrees = 0)
rect(x, y, w, h)                     roundRect(x, y, w, h, radius)
polygon({{x, y}, {x, y}, ...})       straight edges, closed
capsule(a, b, ra, rb)                a rounded bar from point a to b with two radii: arms, legs, fingers
blob({{x, y}, ...}, tension = 1)     a closed smooth shape through the points: heads, bodies, hills
curve({{x, y}, ...}, tension = 1)    an open smooth line through the points: a smile, a seam
segment(a, b)                        one straight line
```

Build a path by hand when needed:

```cpp
Path p; p.moveTo(x, y).lineTo(x, y).quadTo(cx, cy, x, y).cubicTo(c1x, c1y, c2x, c2y, x, y).close();
```

A second closed contour inside a path, drawn the other way round, cuts a hole. `p.add(other)` joins two paths.

## Drawing on the canvas

A drawing function receives `Canvas& c`.

```cpp
c.fill(path, colour);                          // flat fill; later things cover earlier ones
c.fill(path, linear({x0, y0}, colA, {x1, y1}, colB, steps));    // gradient; steps > 0 gives hard bands
c.fill(path, radial({cx, cy}, radius, inner, outer, steps));
c.stroke(path, width, colour, taper = false);  // a line; taper thins both ends
c.brush(path, widthStart, widthEnd, colour);   // a line that changes width: hair, a moustache, a tail
c.clear(colour);                               // whole picture
c.clip(path); ... c.unclip();                  // draw only inside the path
c.save(); c.translate(x, y); c.rotate(deg); c.scale(s); ... c.restore();   // move, turn, scale what follows
```

## The cartoon look: outline, shading, ground shadow

```cpp
c.outlined([&] {
  c.part(blob({...}), look::TEAL);             // a filled part: fill + shadow step + light edge + thin line
  c.part(circle(0, -600, 150), look::SKIN);    // parts are drawn in order: later ones lie on top
  c.part(path, colour, 0.5f);                  // third argument: strength of the shading, 0 = flat
  c.line(curve({...}));                        // a detail line in ink (thin, tapered); optional width
});
c.shadow(x, y, rx, ry);                        // the ground shadow: call it before the figure
```

`outlined` draws its content twice: first every part a little bigger in ink (that makes the thick line around the whole group), then the parts themselves. So everything inside must be drawn with `part`, `line`, `fill` or `stroke` and must not depend on being called once.

The look is set by `c.style` (a `Style`), filled from `library/style.h`:

| Field | Meaning | Default |
|---|---|---|
| `ink` | line colour | #1E1A26 |
| `outer` | line around a figure, in the figure's units | 9 |
| `inner` | lines inside | 3.5 |
| `light` | direction towards the light | {-0.62, -0.78} = upper left |
| `shadeDepth` | width of the shadow step, share of the part's size | 0.17 |
| `shadeDark`, `shadeTint`, `shadeTintAmount` | shadow tone = base x shadeDark, pulled towards the tint | 0.76 |
| `lightDepth`, `lightAmount`, `lightTint` | the light edge; depth 0 switches it off | 0.055, 0.26 |
| `groundShadow` | colour of `c.shadow` | ink at 30 % |

## Camera and layers

```cpp
sc.cam.key(t, x, y, zoom = 1, rotation = 0);   // at second t of the scene, point (x, y) is in the middle
c.layer(1);       // normal: moves fully with the camera (figures, the ground they stand on)
c.layer(0.3f);    // far away: moves less (sky, hills). Values between 0 and 1.
c.layer(1.3f);    // in front of the figures: moves more
c.screen();       // fixed to the picture, ignores the camera: titles, overlays
```

A set starts with a far layer and ends with `c.layer(1)`. After `c.screen()` call `c.layer(1)` to go back. `sc.cam.at(t)` gives the camera at a time, `sc.cam.speed(t)` its speed in pixels per second.

## Easing and timing

```cpp
seg(t, start, duration)                        // 0 before, 1 after, rising in between
tween(t, start, duration, from, to, ease::outBack)    // the eased value; the curve is optional
```

Curves in `ease::`: `linear`, `inQuad`, `outQuad`, `inOutQuad`, `inCubic`, `outCubic`, `inOutCubic`, `inOutSine`, `smooth`, `inBack`, `outBack`, `outElastic`, `outBounce`, `spring(u, bounces, damping)`. Each takes and returns 0 to 1 (some go a little beyond on purpose). `./short curves out/curves.png` draws them.

## Text

```cpp
drawText(c, "Paris, 1911", x, y, size, colour, align = 0, tracking = 0);        // align: 0 left, 0.5 centred, 1 right; y is the baseline
drawTextOutlined(c, "CLOSED", x, y, size, fill, edgeColour, edgeWidth, align);
textWidth("text", size)
toon::setFont("path/to/font.ttf");             // another TrueType font for everything, call once at the start of main
```

Text is UTF-8. The built-in font has Latin letters with accents and umlauts, digits and punctuation.

## Figures, poses, faces

See `reference/acting.md` for how to use them well.

```cpp
Pose p; p.x = 540; p.y = 1500; p.size = 1;     // feet position and size; more fields in acting.md
enterPose(c, p); ... c.restore();              // inside a figure: go into the figure's own space
Vec2 hand = limb(c, {108, -482}, angle, len1, bend, len2, r0, r1, r2, colour);   // arm or leg with one joint; angle 0 hangs down, + swings to +x; returns the end point
Step st = walk(phase, stride = 26);            // leg and arm angles and body bob for a walk cycle, phase 0..1; a bigger stride runs
drawFace(c, faceLook, p.face, headRadius, p.headTurn, p.eyeX, p.eyeY, p.lids);   // at the head centre
Expr, face::neutral() happy() angry() scared() sad() suspicious(), mixExpr(a, b, u), mixParts(brows, eyes, mouth)
ExprTrack().at(t, expr, duration).get(t)       // faces over time, with a bounce
LookTrack().at(t, x, y).get(t)                 // eyes first, then the head;  p.look(...)
blink(T)                                       // 1 open .. 0 shut;  p.lids = blink(f.T)
drawSheet(c, figure)                           // the character sheet (the program's `character` command calls it)
s.addSheet(name::figure());                    // register a figure's sheet; `character out.png 2` draws the second one
```

`Figure` (returned by a figure file's `figure()`) tells the sheet about the figure: `name`, `draw`, `height`, `headCentre` (height of the head centre above the feet), `headRadius`, `face`, `palette`, `width` for a stout figure or an animal (keeps the views on the sheet apart), and for animals `headX` (head centre to the side) and `faceParts` (for example `BROWS | EYES` when a beak replaces the mouth). The last argument of `drawFace` picks the parts to draw: `BROWS`, `EYES`, `MOUTH`, `NOSE`, joined with `|`.

`FaceLook` holds a figure's face proportions as shares of the head radius: `eyeSpacing`, `eyeY`, `eyeRx`, `eyeRy`, `pupilSize`, `browGap`, `browLen`, `browWidth`, `noseY`, `noseSize`, `mouthY`, `mouthW`, and the colours `eyeWhite`, `pupil`, `brow`, `mouthInside`, `tongue`, `teeth`, `nose`.

## Scenes and the short

```cpp
Short s;                                       // 1080 x 1920, 24 fps
s.style = look::style();
s.loadWords("words.txt");
s.voiceFile = "voice.wav";
Scene& sc = s.cut("name", startSecond, [=](Canvas& c, const Frame& f) { ... });   // a scene lasts until the next one starts
sc.cam.key(...);
s.finish(endSecond);                           // after the last cut
s.word("trunk")   s.word("He was")   s.word("the", 2)     // second at which a word or phrase starts; the number picks a later match (0 = first); capitals do not matter: "Und" also finds "und"
s.wordsEnd()                                   // second at which the last word ends
s.sound = [&s](Mix& m, double seconds) { ... };
s.addSheet(person::figure());                  // one call per figure
return toon::run(s, argc, argv);
```

In the drawing function `f.t` is the time since the scene started, `f.T` since the short started, `f.dur` the scene's length. The function is called from several threads at once, one frame each: compute everything from `f.t`, keep no state between frames, capture by value (`[=]`).

## Captions and word times

`words.txt`: one word per line, `start end word`. Lines starting with `#` are notes.

`s.captions.style` (a `CaptionStyle`): `y` 0.60 (baseline, share of the height), `size` 124, `maxWidth` 0.84, `maxWords` 4, `maxChars` 22, `gap` 0.35 (a pause this long ends a group), `fill`, `hot` (spoken word), `edge`, `edgeWidth` 0.10, `upper` false, `breakAtCuts` true (a group ends where a scene ends). Set `s.showCaptions = false` or pass `--no-captions` to hide them.

## Sound

```cpp
m.setMusic(music(seconds, musicStyle));        // MusicStyle: bpm, key, minor, chords, bright, seed
m.fx(sound, atSecond, loudness = 1, pan = 0);  // pan -1 left .. 1 right
m.musicLevel = 0.16f;  m.fxLevel = 0.45f;      // against the voice
```

Effects in `sfx::`, each returns a `Sound`:

| Call | Sound |
|---|---|
| `whoosh(seconds = 0.45, bright = 0.5)` | air: a fast move, a scene change |
| `thud(weight = 0.6)` | something heavy lands; weight 0 to 1 |
| `click(pitch = 1)` | a switch, a lock |
| `knock(pitch = 1)` | wood |
| `ding(note = 84, seconds = 1.2)` | a bell tone; note as MIDI number |
| `rustle(seconds = 0.5)` | paper, cloth |
| `pop(pitch = 1)` | something appears |
| `riser(seconds = 1.2)` | noise that builds up to a moment |

Build your own from `pluck(note, seconds, bright)`, `softBass(note, seconds)`, `room(sound, amount)` and `addTo(target, sound, atSecond, gain)`. A `Sound` is a `std::vector<float>` at 48,000 samples per second.

## Commands of the finished program

```
still <seconds> <out.png> [--half]     contact <out.jpg>     character <out.png> [number]     curves <out.png>
draft     render     scene <number> [--draft]     audio     info
options: --threads N   --no-captions   --no-sound
```

Results go into `out/` next to the program: `draft.mp4`, `short.mp4`, `audio.wav`, `scenes/`, `draft_scenes/`.

## Helper programs in `tools/`

| Program | Use |
|---|---|
| `measure.cpp` | `measure video.mp4 ... -o numbers.md` writes the style of reference videos in numbers |
| `wordtimes.cpp` | `wordtimes estimate story.txt [words per second] -o words.txt` and `wordtimes align voice.wav story.txt -o words.txt` |
| `word_times.py` | `python word_times.py voice.wav --script story.txt --out words.txt` exact word times with a local speech recogniser |
| `chart.cpp` | `chart tension.txt out.png "title"` draws the tension curve |

Build lines are at the top of each file.
