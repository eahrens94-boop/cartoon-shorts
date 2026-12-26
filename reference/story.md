# Step 5: story and scene list

Goal: `story.txt` with a true story of at most 90 words, and `szenen.md` with one row per scene of 2 to 3 seconds. Both are approved by the user before any scene is coded.

## A true story with a source

Strange true stories work best: one person, one odd act, a twist at the end.

- If the user brings a story, check the facts you can. If you can search the web, verify names, dates and the twist against two sources. If you cannot, say which facts you could not check and ask the user to confirm them.
- If the user has no story, offer three candidates in one line each and let them choose.
- Write the source into `story.txt` as a `#` line. Lines that start with `#` are notes and are not spoken.
- Do not invent details. If the story needs a detail that is not documented (what someone thought, what the weather was), leave it out or show it only in the picture.

## Ninety words

Ninety words are the upper limit: about 35 seconds when spoken briskly, because the pauses at full stops and commas come on top of the words. For a wish of "about 30 seconds" write about 75 words; for 20 seconds about 50.

All commands of this step run in the folder of the short; the helper programs are in `../../tools` (built in step 1). Count the words (the `#` lines do not count):

```
../../tools/wordtimes estimate story.txt -o words.txt       also prints the number of words and the length
```

How to write it:

- **The first sentence is the hook.** It states the strangest fact, with the year or a number, in the first two seconds. No greeting, no "did you know".
- **Short sentences.** Five to twelve words. One fact per sentence. Written for the ear: say it out loud.
- **Concrete.** "under his smock", not "secretly". Names, places, things.
- **Say the twist plainly**, and end on the strongest line. No summary, no "follow for more".
- Numbers as people say them. No brackets, no abbreviations: write "Saint Louis", not "St. Louis", so the reader does not stumble and no pause is guessed in the wrong place.

Show the text to the user and wait for a yes. It is their voice that will read it. If they change words, take their version.

## The tension curve

Split the story into beats, one per future scene. Give each a number from 0 (nothing at stake) to 10 (cannot look away). Write them into `tension.txt`:

```
8 a handyman walks out with the painting
4 it was a Monday
5 he lifts her off the wall
```

Draw the curve and look at it:

```
../../tools/chart tension.txt out/tension.png "Tension, scene by scene"
```

A curve that holds viewers:

- starts at 7 or higher (the hook),
- never stays below 5 for more than two beats in a row,
- has a second peak around the middle,
- reaches its highest point in the last two beats.

If the curve sags, cut or merge the flat beats, or move a fact forward. Change the text, then draw the curve again. Show the user the final curve with one sentence about what you changed.

## `szenen.md`

One row per scene. This list is the plan; the code follows it.

| Column | Content |
|---|---|
| # | scene number |
| starts at the word | the spoken word (or two) on which the cut falls |
| seconds | planned length: mostly 2 to 3, never under 1.2 or over 3.5 |
| what we see | one place, who is there, one action with a strong verb |
| expression | the face at the start and what it changes to, and on which word |
| camera | start framing and the move: "close on the face, push in", "wide, drifts right" |
| sound | at most one effect, tied to an action |

Rules for the list:

- **2 to 3 seconds per scene.** That is the middle, not a cage: a quick beat (a title card, a reaction) may take 1.2 s, a scene with a whole action 3.5 s. A 33-second short has 12 to 16 scenes. Only the last scene may run longer.
- **Cut on a word**, not in the middle of one and not in a pause.
- **One idea per scene.** If the row needs "and then", it is two scenes.
- **Show, do not repeat.** The picture adds something to the words: the narrator says "nobody noticed", the picture shows a guard asleep next to an empty hook.
- **Change the framing from scene to scene:** wide, close, detail, wide. Two scenes in a row with the same framing look like a mistake.
- **Reuse the set.** Three to five places are enough for a short. A new place costs time to build; a new framing of an old place costs nothing.
- **The last scene pays off the first.** Come back to the first picture, changed.

Check the times against the words: with `words.txt` in place, `./short info` prints every scene with its real length and marks the ones that are too long or too short. Guessed times are rough, most of all for numbers and names; the real recording will shift every cut a little, which is fine because cuts are tied to words.

Show `szenen.md` to the user as a short table and wait for a yes before you write `scenes.h` (not on the fast path of `SKILL.md`: there the user judges the draft).

The new figures of a short also go into its `short.cpp`: change the `#include` lines and the `addSheet` lines at the end.

## From the list to `scenes.h`

Read `shorts/example/scenes.h` once: it is a complete short and shows the pattern. Each row becomes one block:

```cpp
// 4  It was a Monday.
{ double tWord = W("Monday");                                      // when the word is spoken
  Scene& sc = s.cut("monday", W("It was"), [=](Canvas& c, const Frame& f) {
    // f.t = seconds since this scene started, f.T = seconds since the short started
    gallery::draw(c, ...);                                         // the set
    c.layer(1);
    Pose p; ...                                                    // the acting, see reference/acting.md
    c.shadow(p.x, p.y + 4, 205, 34);
    handyman::draw(c, p);
  });
  sc.cam.key(0, 540, 900, 1.0f).key(1.6, 560, 880, 1.12f); }       // the camera, see reference/motion.md
```

`s.word("...")` returns seconds since the short started. Inside the drawing function compare it with `f.T`, or subtract the scene start to compare with `f.t`. A phrase that is not unique takes more words (`W("He was")`) or a count (`W("the", 2)` is the third "the").

End with `s.finish(s.wordsEnd() + 0.7);` so the last picture stays a moment after the last word.
