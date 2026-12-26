# Step 4: expressions and acting

Goal: the figure can show what it feels, and it moves like something alive. The proof is the character sheet and a handful of stills.

## A face is three separate parts

Brows, eyes and mouth move on their own. An expression is a set of numbers (`Expr`), so any face can be mixed and any face can glide into another.

| Field | Meaning |
|---|---|
| `browLift[2]` | brow up (+) or down (-). Index 0 is the eye on the left of the picture |
| `browTilt[2]` | degrees: + inner end down (angry), - inner end up (sad, worried) |
| `browBend` | arch of the brow |
| `eyeOpen[2]` | 1 normal, 0 shut, up to 1.4 torn open |
| `lidSlant` | + upper lid slopes to the nose (angry), - to the outside (sad) |
| `lowerLid` | 0 to 1, lower lid pushed up (laughing, doubting) |
| `pupil` | size of the pupil; small reads as shock |
| `mouthWidth`, `mouthCurve` | width; +1 broad smile, -1 corners far down |
| `mouthOpen`, `mouthSkew`, `teeth` | open 0 to 1; pulled to one side -1 to 1; upper teeth 0 to 1 |

Six faces are ready: `face::neutral()`, `happy()`, `angry()`, `scared()`, `sad()`, `suspicious()`.

More faces without drawing anything new:

```cpp
Expr e = mixParts(face::angry(), face::scared(), face::happy());   // brows of one, eyes of the second, mouth of the third
Expr f = mixExpr(face::neutral(), face::sad(), 0.5f);               // halfway between two faces
Expr g = face::happy(); g.browLift[1] = 0.7f; g.mouthSkew = 0.5f;   // or set single numbers
```

Six brows, six eyes and six mouths give 216 combinations. Asymmetry (one brow up, mouth to one side) makes a face look alive.

## The character sheet

```
./short character out/sheet.png
```

Look at it. The six faces must be told apart at a glance, also at the small size they have on a phone. If two look alike, push the numbers further: cartoon faces are exaggerated. Then show the sheet to the user and ask which faces feel wrong.

A figure with its own face proportions sets them in its `faceLook()` (eye size and spacing, brow width, where nose and mouth sit, colours).

## Faces over time

```cpp
p.face = ExprTrack().at(0, face::neutral()).at(tWord, face::scared()).at(tWord + 1.2, face::suspicious(), 0.4).get(f.t);
```

`ExprTrack` changes at the given second and swings a little past the new face before it settles (a bounce). The third argument is how long the change takes (0.30 s if left out).

Rules:

- **Change on the word.** The face changes when the word that causes it starts, or two to three frames (0.1 s) before. Take the time from `s.word("...")`.
- **One change at a time.** Hold a new face for at least 0.6 s before the next change, so it can be read.
- **Blink.** `p.lids = blink(f.T);` gives a blink every three to four seconds, now and then a double one. A figure that never blinks looks dead.

## Eyes first, then the head

```cpp
p.look(LookTrack().at(0, -0.6f).at(tWord, 0.8f).get(f.t));    // looks left, then right at the word
```

`LookTrack` moves the pupils first; the head starts 0.09 s later and follows with a small overshoot. x runs from -1 (left) to 1 (right), y from -1 (up) to 1 (down). A head that turns with the eyes locked in the middle looks like a robot.

## The body acts too

`Pose` holds everything about how the figure stands:

| Field | Use |
|---|---|
| `x`, `y`, `size`, `facing` | where the feet are, how big, mirrored or not |
| `lean` | degrees, turns the whole figure around its feet: lean into a move, lean back in surprise; 90 or -90 lays it flat |
| `squash` | + flatter and wider, - taller and thinner |
| `walk` | step phase 0 to 1 for a walk cycle, -1 stands |
| `armL`, `armR`, `foreL`, `foreR` | upper arm (0 hangs, 90 forward, 180 up) and forearm |
| `headTurn`, `headTilt` | head turned -1 (left) to 1 (right); tilted in degrees |
| `eyeX`, `eyeY` | where the pupils look, -1 to 1 |
| `face`, `lids` | the expression; the blink (1 open, 0 shut) |
| `look(...)` | sets head and eyes together from a `LookTrack`; `p.look({0.5f, -0.2f})` sets only the eyes |

Movement that reads:

- **Anticipation.** Before a jump or a start, 0.1 to 0.15 s in the opposite direction: down before up (`squash` +0.08), back before forward (`lean`).
- **Overshoot and settle.** Use `ease::outBack` or `ease::spring` for anything that arrives: an arm that goes up, a prop that pops in. Use `ease::inOutCubic` for calm moves. See `./short curves out/curves.png`.
- **Squash and stretch.** Stretch (`squash` -0.06) while rising, squash (+0.08) for two or three frames on landing.
- **Arcs.** Hands and heads travel on curves. Add a little `sin` to the height while something moves sideways.
- **Never frozen.** A figure that only stands still breathes: `p.squash = 0.012f * std::sin(f.T * 2.2);`
- **Walks.** `p.walk = (float)std::fmod(f.t * 1.8, 1.0);` and move `p.x` at the same time, about 150 to 200 units per step, or the feet slide. Inside a figure, `walk(phase, stride)` turns the phase into leg and arm angles; a bigger stride (26 is the default) is a run.

`tween(f.t, start, duration, from, to, ease::outBack)` is the workhorse for all of this: it returns `from` before `start`, `to` after, and the eased value between.

## Staging

- **Holding something.** `limb()` returns the point where the hand is. Draw the prop there, after the arm and before or after the hand, depending on what should be in front. A figure that carries something in several scenes gets a hook for it (see `Extra` and `carry` in `library/figures/handyman.h`).
- **Sitting in or behind something** (a car, a desk, a wall). Draw the figure first and the thing in front of it afterwards, so it covers the legs. If the front part cannot cover everything, limit the figure to a region: `c.clip(path); figure::draw(c, p); c.unclip();`
- **Lying.** `p.lean = 90` (or -90) lays the figure down around its feet; move `p.x` so the body is where you want it, and draw a long flat ground shadow under the whole body.
- **Mirroring.** `p.facing = -1` mirrors everything, also letters and numbers on clothes. Leave writing off a figure that gets mirrored, or draw it after the figure in scene space.
- **Groups.** Draw from back to front. Figures further back are smaller and higher in the picture (`size` 0.8, `y` 60 units up), and a little paler if needed.
- **Angles.** For `limb()` and the arm fields 0 hangs straight down. `fromAngle(degrees, length)` is different: 0 points right, 90 points down.

## Check with stills

Motion cannot be judged from one frame, so check it in threes: a still just before the change, in the middle, and after. For example for a change at 4.20 s: `still 4.15`, `still 4.30`, `still 4.60`. The middle frame should be clearly between the other two or beyond the last (overshoot). Then let the user watch the draft.
