# Step 6: voice and captions

Goal: the user's own recording of the story, a start time for every word, and captions of at most four words in the middle of the picture.

## The recording

The user reads `story.txt` aloud and records it. A phone is good enough. Tell them:

- a quiet room with soft things in it (curtains, a bed), the phone a hand's width from the mouth, slightly to the side
- brisk and clear, a little faster than feels natural, with a real pause only at full stops
- the exact text; one take from start to end; if they slip, start again
- any format is fine (m4a, mp3, wav); they send you the path of the file

All commands of this step run in the folder of the short. Bring the recording in as `voice.wav`, trimmed at both ends:

```
ffmpeg -y -i "path/to/recording.m4a" -af "silenceremove=start_periods=1:start_threshold=-45dB,areverse,silenceremove=start_periods=1:start_threshold=-45dB,areverse" -ar 48000 -ac 1 voice.wav
```

Do not add effects, noise filters or a different voice. If the recording is noisy or far too quiet, ask for a new take.

Until the recording exists, work with guessed times (way 3 below). Everything is cut on words, so real times can replace them later without rewriting scenes.

## A start time per word

`words.txt` has one line per word: `start end word`, in seconds. Three ways to make it. Use the first one that works.

### Way 1: recognise the speech on this computer (most exact)

Needs Python 3.9 or newer and the free package `faster-whisper`. It runs on the user's computer; nothing is uploaded. The first run downloads a speech model once (about 150 MB for `base`). Ask before you install, and install into a folder of the project, not system-wide:

```
python -m venv ../../.venv
../../.venv/bin/python -m pip install faster-whisper            (Windows: ..\..\.venv\Scripts\python -m pip install faster-whisper)
../../.venv/bin/python ../../tools/word_times.py voice.wav --script story.txt --out words.txt
```

On some systems the command is `python3`. If creating `.venv` fails (some Linux systems lack the venv module) or pip cannot install the package, do not fight it: use way 2. `--script` takes the words from the text (a recogniser mishears names and numbers) and only the times from the recording. Add `--language de` (or `en`, ...) if it guesses the language wrong, and `--model small` if many words were not found. The tool prints how many words of the text it found in the recording; under 90 % means the user read something else: compare and ask.

### Way 2: fit the text to the pauses (nothing to install)

```
../../tools/wordtimes align voice.wav story.txt -o words.txt
```

(`wordtimes` was built in step 1; if it is missing: `g++ -std=c++17 -O2 wordtimes.cpp -o wordtimes` in `tools`.)

It finds the pauses in the recording, matches them to full stops and commas, and spreads the words between them by their length. On a recording of half a minute expect most words within 0.1 to 0.3 s and a few up to 0.5 s off. It gets worse on recordings longer than about a minute, and with a reader who pauses in odd places. Good enough for cuts; captions may need touching up by hand.

### Way 3: guess from the text (no recording yet)

```
../../tools/wordtimes estimate story.txt -o words.txt
```

A number after the text file sets the speed in words per second (2.8 if left out; pauses at full stops and commas come on top).

## Check the times

You cannot hear the recording, so check what can be checked and ask the user for the rest:

1. `./short info`: the length must match the recording, and no scene may have become shorter than about 1.2 s or longer than 3.5 s. If the real voice is slower than the guess, scenes stretch: split a long one or tighten the text with the user.
2. Render the draft and ask the user: "Do the words on screen light up exactly when you say them? Tell me any word that is early or late."
3. Fix single words by hand in `words.txt` (it is a plain text file). A word that lights up late gets a smaller start time.

## Captions

Captions come from `words.txt` on their own. Their look is set in the short's `short.cpp`:

```cpp
s.captions.style.maxWords = 4;                 // never more words at once
s.captions.style.y = 0.60f;                    // baseline as a share of the picture height
s.captions.style.size = 124;                   // letter size at 1080 wide
s.captions.style.hot = look::GOLD;             // colour of the word being spoken
s.captions.style.upper = false;                // true = all capitals
```

Rules:

- **Four words at most**, shown as a group, with the spoken word in the accent colour. A group ends early at a pause or a full stop.
- **In the middle band.** The baseline sits between 0.55 and 0.65 of the height. The bottom fifth of a short is covered by buttons and the description, the top by the app's header.
- **Never across a face.** A caption of two lines covers the picture from 51 % to 65 % of the height. So every chin stays above the middle of the picture: the camera's y is never above the chin of the face that matters. A good default puts the head centre at 40 % of the height: `cam.y = headY + 192 / zoom` (headY = the head centre in the scene). In a big close-up the head is taller than that leaves room for: put its centre at 33 % (`cam.y = headY + 320 / zoom`). Check every scene on the contact sheet and move the camera, not the caption.
  - Several figures: the lowest face that matters sets the camera. Stagger a group upwards, not downwards.
  - An animal or a child next to a tall figure: its head is low in the scene. Either frame so its head is below the caption band (below 67 % of the height), or cut to it alone.
  - A lying figure: put the whole body below the band or above it, never through it.
  - Things someone holds up (a bottle, a sign with writing) follow the same rule as faces.
- **A caption ends at a cut.** Word groups are split where a scene ends, so no caption hangs over into the next picture (`captions.style.breakAtCuts`).
- **Readable on a phone.** White letters with a dark edge. Letter size 110 to 130 at 1080 wide.
- The built-in font covers Latin letters with accents and umlauts. For another script, or another look, load a TrueType file with `toon::setFont("path/to/font.ttf")` at the start of `main` (the user needs the right to use that font).

To see a scene without captions: `./short still 4.0 out/still.png --no-captions`.
