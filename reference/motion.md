# Step 7: draft, motion and the critic

Goal: a half-size draft that moves well, checked by the user's eyes and by a second agent, in two rounds at most.

## The draft

```
./short info
./short contact out/contact.jpg
./short draft
```

- `info` lists every scene with its length and the slowest moment of its camera. It marks a camera that stands still and a scene that is too long (over 3.5 s) or too short (under 1.2 s). Fix those first.
- `contact` puts three frames of every scene (start, middle, end) on one sheet. Open it and go through it scene by scene.
- `draft` renders at half size, which is about four times faster than the final render: `out/draft.mp4`.

After a change to one scene, `./short scene 4 --draft` renders only that scene again and joins the video.

## The camera never stands still

Each scene has its own camera path. Give it two to four key frames: time in seconds since the scene started, the point of the scene that sits in the middle of the picture (x, y), and the zoom.

```cpp
sc.cam.key(0, 540, 960, 1.0f).key(1.2, 560, 930, 1.15f).key(2.6, 600, 900, 1.22f);
```

- The picture is 1080 x 1920 design units. `key(t, 540, 960, 1)` shows the scene exactly as drawn. Zoom 2 shows half of it, twice as big.
- Between the keys the camera moves on a smooth curve. Each part of the move starts at the speed at which the part before ended, so there is no jerk at a key. After the last key the camera keeps drifting.
- Keep every scene moving until the cut: put the last key at or after the end of the scene.
- Keep faces clear of the captions: `cam.y = headY + 192 / zoom` puts a head centre at 40 % of the height (see `reference/voice.md`, also for groups, animals and lying figures).
- A speed that feels calm: zoom 4 to 8 % per second, or a drift of 20 to 60 units per second. The measured numbers of the user's style are in `stil.md`.
- A fast move (a whip to another figure, a punch-in on a shock) takes 0.25 to 0.4 s and happens on a word. Before and after it the camera goes on drifting slowly.
- Never cut between two scenes whose cameras move in opposite directions at speed.

Typical moves: slow push in on a face while tension rises; pull out to reveal what the figure does not see; drift sideways with a walking figure; a small rotation (`key(t, x, y, zoom, 1.5f)`, in degrees) for unease.

Depth comes for free: sets draw far things on `c.layer(0.3f)` and near things on `c.layer(1)`, so far layers move less when the camera moves.

## Easing

Nothing in a cartoon moves at constant speed. Every move gets an easing curve:

```
./short curves out/curves.png        all curves on one sheet
```

| Move | Curve |
|---|---|
| something arrives and should feel snappy (a hand, a prop, a caption) | `ease::outBack` (small overshoot) |
| a face or body reacts | `ease::spring` (swings past and settles) |
| a calm move from A to B | `ease::inOutCubic` |
| something falls or leaves | `ease::inQuad`, `ease::inCubic` |
| something lands and bounces | `ease::outBounce` |
| something wobbles to rest | `ease::outElastic` |

```cpp
float y = tween(f.t, 0.8, 0.35, -400, 0, ease::outBounce);     // from -400 to 0, starting at 0.8 s, taking 0.35 s
```

Timing that works: most moves take 0.2 to 0.4 s. Under 0.12 s is a pop. Over 0.6 s feels slow unless it is the camera.

## What you ask the user

You see stills; the user sees motion. After each draft ask two or three pointed questions, never "how is it?":

- "Is there a moment where the picture stands still or jumps?"
- "Do you understand each scene before it is gone? Which one is too fast?"
- "Does a face change at the wrong moment?"

Take the answers by scene number. Fix only what they name.

## The critic pass

Before the final render, a second agent looks at the draft with fresh eyes. It did not build the scenes, so it sees what you no longer see.

**If you can start a sub-agent** (the Task or Agent tool), give it only these things and nothing about your own opinion:

- `out/contact.jpg` and four to six full stills of key moments (first frame, the twist, the last frame)
- `stil.md`, `szenen.md`, `corrections.md`
- the output of `./short info`

and this brief:

> You are the critic for a vertical cartoon short of about 30 seconds. Look at the contact sheet (three frames per scene, in order) and the stills. Compare them with the style numbers and the scene list. Check: (1) Is the first scene clear and striking within one second? (2) Can each scene be understood at a glance: who, where, what happens? (3) Does any caption cover a face or sit outside the middle band? (4) Do the figures keep the same look, line and colours in every scene? (5) Do faces show the right feeling for their line? (6) Do two scenes in a row have the same framing? (7) Is anything cut off, floating without a ground shadow, or left empty? (8) Does the output of the info command mark a camera that stands still or a scene that is too long? (9) Does the last frame pay off the story? Return at most seven findings, the worst first. Each one: scene number, what is wrong in one sentence, and one concrete fix with a number. Do not praise. If something cannot be judged from stills, say so instead of guessing.

**If you cannot start a sub-agent**, run the same nine checks yourself against the contact sheet, one scene at a time, and write the findings down before you change anything.

Then:

1. Fix the findings you agree with. If you leave one out, note why in one line. Critic findings are fixed in this short; they do not go into `corrections.md`, which is for what the user says.
2. Round two: render the changed scenes again and give the critic only those, with the list of what you changed.
3. **Stop after two rounds.** More rounds polish what nobody will notice. Remaining doubts go to the user as a short list.

Tell the user in a few lines what the critic found and what you changed, and that they should watch the new draft once more.
