# Step 9: save corrections, then the next short

Goal: every correction the user makes is kept, so they never have to say it twice. After that a new short needs only a story and a voice file.

## `corrections.md`

The file sits in the project folder. You read it at the start of every conversation and before every new short.

**When to write:** whenever the user corrects something or states a preference ("the captions are too big", "he should never smile in the first scene", "less music"). Write it the moment it happens, not at the end.

**How to write:** one line per rule, as a rule for next time, with a number where there is one. Put it under the fitting heading.

```
## Captions
- Letter size 110, not 124. All capitals.

## Figures
- The baker never wears the hat indoors.

## Sound
- Music level 0.12. No whoosh on normal cuts, only on jumps in time.

## Story
- No questions as the first sentence. First sentence names the year.
```

Rules for the rules:

- A general preference goes in. A one-off fix ("scene 6: the trunk is too far left") does not, unless it shows a pattern ("props never touch the edge of the picture").
- If a new correction contradicts an old line, replace the old line. The file holds the current truth, not a history.
- If the correction changes the look (a line width, a colour, the caption size), also change the number in `stil.md` and in the code that sets it (`library/style.h`, or the caption lines in `shorts/blank/short.cpp` so every new short starts with it).
- Tell the user in one sentence that you saved it: "Noted for all future shorts: captions at size 110."

## The next short

With the look, the figures and the rules in place, the user brings two things: a story (or just a topic) and, later, a recording.

1. Read `corrections.md` and `stil.md`.
2. Copy `shorts/blank` to `shorts/<name>`: the source files only, not its `out/` folder or a compiled program.
3. Story: `story.txt` with source, 90 words at most. Tension curve. Yes from the user. (`reference/story.md`)
4. `szenen.md`, yes from the user. Guessed word times.
5. Library: list what exists (`library/figures`, `props`, `sets`) and reuse it. Build only what is missing, each as a new file. A new person is usually the existing figure file copied, with other hair, clothes and colours.
6. `scenes.h`, `info`, contact sheet, draft. User watches.
7. Recording in, real word times, draft. (`reference/voice.md`)
8. Critic pass, two rounds at most. (`reference/motion.md`)
9. Final render, sound check, hand over. (`reference/render.md`)
10. New corrections into `corrections.md`.

Ask for approval at three points only: the story text, the scene list, the draft. Everything between those you decide yourself, following `stil.md` and `corrections.md`.

## Keeping the project tidy

- `out/` folders hold only results and can be deleted at any time. Everything else is source.
- The compiled programs (`short`, `short.exe`, `tools/measure`, ...) can be rebuilt at any time.
- A copy of the whole project folder is a full backup: text files and the voice recordings.
- If the user wants a second channel with another look, copy the whole project folder and change `stil.md` and `library/` there.
