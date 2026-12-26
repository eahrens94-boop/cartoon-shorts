# Step 2: measure a style into `stil.md`

Goal: the look the user wants, written down as numbers. Later every figure and every scene is checked against this file.

## What you need from the user

One to three short videos whose look they like, as files on their computer. Ask for the file paths. Do not download videos yourself.

No reference? Two ways on:

- the user likes the look of the example: keep `stil.md` as it is and go to step 3, or
- the user describes a look in words: you turn the words into numbers ("thick lines" becomes "outer line 12 px at 1080 wide"), write them into `stil.md` and show a still.

Say this once: the references are for numbers only. Line width, palette, timing and camera can be measured and used. The characters of an existing channel are not copied.

## Measure

Build the measuring tool once (in the project's `tools` folder):

```
g++ -std=c++17 -O2 measure.cpp -o measure          (Windows: add -static, name it measure.exe)
./measure path/to/reference1.mp4 path/to/reference2.mp4 -o ../reference-numbers.md
```

It needs a few seconds per minute of video and prints, for every video:

| Line of the report | What it tells you |
|---|---|
| picture | size, frames per second, length |
| scenes, cuts at | how many cuts, median scene length, length of the first scene |
| brightness, saturation | how light and how colourful the picture is overall |
| palette | the main tones as hex values with their share of the picture |
| line | colour of the outlines and how much of the picture they cover |
| line width | thin, typical and thick lines in pixels at 1080 wide |
| light | from which side surfaces get brighter (a weak hint) |
| shading | share of hard edges between a tone and its shadow: over 70 % is toon shading |
| camera | zoom and pan per second, share of the time the camera stands still |

The numbers are measured from decoded frames. They are estimates: check each against real frames.

## Look at frames

Pull one frame from the middle of four to six scenes (use the cut times from the report) and open them:

```
ffmpeg -ss 4.2 -i path/to/reference1.mp4 -frames:v 1 ref_04.png
```

From the frames, note what the tool cannot measure. Estimate in shares of the picture or of the figure:

- figure: head height as a share of the whole figure, eye size as a share of the head, how many fingers, how the feet look
- line: one line weight or two (thick outside, thin inside)? Does it taper at the ends?
- shading: how many steps per surface (flat, 2 or 3)? How wide is the shadow step, as a share of the part?
- ground shadow: is there one, how dark, how flat
- background: how many layers, how detailed compared with the figures, gradients in hard bands or soft
- captions: baseline as a share of the height, letter height as a share of the width, words on screen at once, colours, capitals or not, how the spoken word is marked
- faces: how many parts move (brows, eyes, mouth)? How often is there a blink?

## Write `stil.md`

Fill the file in the project (it ships with the numbers of the example look). Keep its headings. Every line is a number with a unit, or a hex colour. Where the references disagree, pick one value and say which video it is from. Add at the end what you did not take over and why.

Show the user the five or six numbers that matter most (scene length, palette, line widths, light, camera) and three reference frames. Ask whether this is the look they mean.

## Put the numbers into the code

`library/style.h` is the one place for the look:

| In `stil.md` | In `library/style.h` |
|---|---|
| palette | the `const Color` lines (eight tones plus ink and paper is plenty) |
| line colour | `s.ink` |
| thick line, px at 1080 wide | `s.outer`: the line around a whole figure, in the figure's own units (a figure drawn at size 1 and zoom 1 shows it 1:1) |
| thin line | `s.inner` |
| light direction | `s.light`, a vector that points to the light (`{-0.62, -0.78}` is upper left) |
| width of the shadow step | `s.shadeDepth` (share of the part's size) |
| shadow tone | `s.shadeDark` (0.76 means 24 % darker) and `s.shadeTint` for its colour cast |
| light edge | `s.lightDepth`, `s.lightAmount` (0 switches it off) |
| ground shadow | `s.groundShadow` (colour with opacity) |

Captions are set in the short's `short.cpp` through `s.captions.style` (see `reference/voice.md`). Scene length and camera speed are used in step 5 and step 7.

Then go on to step 3 and prove the numbers on one still.
