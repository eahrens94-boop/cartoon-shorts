# Step 3: one still, then the library

Goal: one picture that holds up next to the reference. Then the parts of it become a library: one file per figure, prop and set.

## Contents

- One still first
- Compare side by side
- One fix per round
- What makes a figure look drawn, not built
- How a figure file is made
- Animals and other creatures
- The library
- Proof: the character sheet

## One still first

Do not start with a film. Start with one frame: one figure standing in one set, in the palette of `stil.md`.

Work in a copy of `shorts/blank` (for example `shorts/lookdev`). Draw the figure in `library/figures/<name>.h` and the set in `library/sets/<name>.h`, and call both from the one scene in `scenes.h`.

```
./short still 1.0 out/still.png --half      quick and small while you work
./short still 1.0 out/still.png             full size before you show it
```

Open the picture and look at it before you do anything else.

## Compare side by side

Put a reference frame and your still next to each other and open the result:

```
ffmpeg -y -i ref_04.png -i out/still.png -filter_complex "[0]scale=-2:960[a];[1]scale=-2:960[b];[a][b]hstack" out/compare.png
```

Show the comparison to the user as well. Name the biggest difference in one sentence and with a number.

## One fix per round

Change one thing, render, compare. Then the next. Several changes at once hide which one helped. Keep this order, because each step depends on the one before:

1. **Outline.** Thickness of the line around the figure and of the lines inside (`s.outer`, `s.inner`), line colour. Compare at the size the figure has in a typical scene.
2. **Palette.** Few tones. Each surface takes its colour from `library/style.h`, never a new hex value inside a figure file.
3. **Light in hard steps.** One light direction for everything. Each part gets a shadow step with a hard edge, and if the style has it a thin light edge. No soft gradients on figures.
4. **Ground shadow.** A flat dark ellipse under everything that stands. Without it figures float.

After each round, write the new number into `stil.md`. Three to six rounds are normal. Stop when the user says yes.

## What makes a figure look drawn, not built

Check every figure against this list on a full-size still:

- **Volume.** Body, arms and legs are closed shapes with thickness (`blob`, `capsule`, `limb`), never single lines.
- **Two line weights.** Draw all parts inside `c.outlined([&]{ ... })`: the whole silhouette gets the thick line, the parts inside get thin ones.
- **Big head.** A head of about a third of the figure's height reads well on a phone. Eyes large, far enough apart, with a white, a pupil and a small light dot.
- **Overlap.** The far arm behind the body, the near arm in front. Draw from back to front.
- **Not symmetric.** A fringe to one side, a tilted cap, one raised brow, a pocket on one side.
- **Curves, not rulers.** `blob` and `curve` instead of `rect` and `polygon` for anything alive. Straight edges are for buildings and furniture.
- **Hands and feet.** Round hands, shoes with a shape. Arms that end in nothing look unfinished.
- **Three-quarter view.** The face shifts with `headTurn`; the far ear and far hair get narrower. Check it on the character sheet.
- **One accent.** One strong colour per figure (a red scarf), the rest calm.
- **People differ.** `library/style.h` has three skin tones (`SKIN`, `SKIN_TAN`, `SKIN_DEEP`); a figure takes its skin, hair and clothes from a small `Colors` struct, so one figure file gives many people. A new tone is a new line in `style.h`, never a hex value inside a figure.
- **Small details last.** Buttons, seams, a pocket: thin lines with `c.line(...)`.

## How a figure file is made

Copy `library/figures/person.h`, rename the file and the namespace, then change shapes and colours. Read it once before you start: it is short and shows the whole pattern.

- The figure is drawn in its own space: the origin is between the feet, up is negative y, the figure is about 880 units high.
- `enterPose(c, p)` moves the canvas into that space (position, size, mirroring, lean, squash). End with `c.restore()`.
- Inside `c.outlined([&]{ ... })`: `c.part(path, colour)` for every filled part (it gets fill, shadow step and line), `c.line(path)` for a detail line, `limb(...)` for arms and legs, `drawFace(...)` for the face.
- `figure()` returns the data for the character sheet: name, height, where the head is, palette.
- Things the figure can hold or wear in only some scenes go into a small struct passed to `draw` (see `Extra` in `library/figures/handyman.h`).

All drawing functions are in `reference/toolbox.md`.

## Animals and other creatures

`library/figures/dog.h` is the pattern for anything that is not an upright person. Read it before you draw an animal. What it shows:

- **Seen from the side.** The body lies across, the animal looks to the right; `p.facing = -1` turns it round. The origin is on the ground under the middle of the body.
- **Legs from `limb()`.** The two legs on the far side are drawn first and a little darker, then the body, then the near legs. Angle 0 hangs straight down, a positive angle swings towards +x (forward), and `bend` turns the lower part further the same way; a negative bend makes the backward knee of a hind leg or a bird's leg. `walk()` gives the swing; diagonal legs move together.
- **A head to the side.** The head has its own centre (`headX`, `headCentre` in `figure()`), so the character sheet and close-ups find it.
- **Its own mouth.** A snout or beak is drawn from shapes and reads `p.face.mouthOpen` and `p.face.mouthCurve`, so the six expressions still work. The face itself draws brows and eyes only: `drawFace(..., BROWS | EYES)`, and `faceParts = BROWS | EYES` in `figure()`.
- **Brows carry the feeling.** Animals get brows even though real ones have none. Without them an animal cannot look angry or sad.
- **Extras.** A tail, wings or ears that move go into a small `Extra` struct with an angle, driven by the scene.

Birds: two legs with a negative bend, a long neck from one `capsule`, a beak from two triangles that open with `mouthOpen`. Objects that come alive (a car, a lamp) work the same way: the thing's own shape, plus `drawFace` on it.

## The library

```
library/style.h        palette, line, light: the only place for colours
library/figures/       one file per figure
library/props/         one file per thing (or one file for a few small things that belong together)
library/sets/          one file per place
```

Rules:

- One figure, one file. A scene includes what it needs.
- A prop or set takes position and size as arguments, so it can be reused anywhere.
- Sets use layers: `c.layer(0.3f)` for far away, up to `c.layer(1)` for where the figures stand. Far layers move less when the camera moves, which gives depth.
- Background tones are calmer and less detailed than the figures.
- When the still is approved, do not leave drawing code in `scenes.h`. Move it into the library.

## Proof: the character sheet

```
./short character out/sheet.png
```

One picture with the figure from the front and in three-quarter view, six expressions, the brows, eyes and mouths as separate rows, and the palette. Look at it, then show it to the user. If a face part is hidden (a cap over the brows, hair over an eye), fix the figure now. The scared face shows whether the open mouth stays inside the chin: if not, make `mouthY` or `chin` in the face smaller. Step 4 builds on this sheet.

Several figures: register each with `s.addSheet(name::figure());` in `short.cpp`. `./short character out/sheet2.png 2` draws the sheet of the second one.
