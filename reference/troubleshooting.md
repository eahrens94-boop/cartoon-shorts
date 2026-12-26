# When something fails

Find the line that matches, fix it, run again. Tell the user in one plain sentence what was wrong only if they have to do something.

## Tools

| What you see | Cause and fix |
|---|---|
| `g++: command not found` / "is not recognized" | No compiler, or installed after this shell started. Try `clang++` and `c++`. See `reference/setup.md`; on Windows a restart of the app makes a fresh install visible. |
| `ffmpeg` not found, or the program prints that it cannot start FFmpeg | Same as above for FFmpeg. The program needs `ffmpeg` on the `PATH`. |
| `error: 'filesystem' is not a member of 'std'` or errors about `inline` variables | The compiler is too old or runs in an old mode. Check that `-std=c++17` is in the command; needs GCC 8, Clang 7, Apple Clang 11 or newer. |
| `undefined reference to pthread_create` | `-pthread` is missing (macOS, Linux). |
| Windows: the `.exe` complains about a missing `.dll` | Build with `-static`. |
| Windows: "Access is denied" or the `.exe` vanishes after building | A virus scanner is checking the new file. Wait a few seconds and run again; build into the project folder, not a temp folder. |
| macOS: `xcrun: error: invalid active developer path` | The command line tools are missing or outdated after a system update: `xcode-select --install`. |

## Building a short

| What you see | Cause and fix |
|---|---|
| `fatal error: ../../library/...: No such file` | The short's folder is not two levels below the project root, or a library file was renamed. Shorts live in `shorts/<name>/`. |
| `'X' is not a member of 'look'` / `was not declared in this scope` | A colour or function name that does not exist. Colours are in `library/style.h`, functions in `reference/toolbox.md`. |
| `redefinition of ...` | Two library files use the same namespace or function name, or a header has no `#pragma once`. Every figure gets its own namespace. |
| an error deep inside `toon*.h` | Almost always a wrong argument in your call. Read the first error and the line of your own file it names; do not edit the toolbox. |
| the build takes more than 30 s | Normal builds take a few seconds. A very long `scenes.h` is fine; an endless build means a recursive include. |

## Running

| What you see | Cause and fix |
|---|---|
| `words.txt` looks fine but no word is found, or it shows strange characters | The file was written by a shell redirect (`>`) in PowerShell, which saves it in another encoding. The loaders cope with that, but prefer the `-o` option of the tools. |
| `words.txt not found` | The program was started from another folder. `cd` into the short's folder first. |
| `word("..."): not in the words file, using 0` | The word is not in `words.txt` in that form. Look at the file; use the exact word, or a phrase, or a count for repeats. A scene that starts at 0 by mistake shows up in `./short info`. |
| scenes are in the wrong order or one is 0 s long | Two cuts on the same word, or a word lookup that hit an earlier match. Check with `./short info`. |
| `info` prints "short scene" or "long scene" | Move the cut to another word, merge the scene with its neighbour or split it. Under 1.2 s nobody can read the picture. |
| `info` prints "stands still" | The scene's camera has one key or two equal ones. Give it at least two different keys that span the scene. |
| the video is black or has 0 seconds | FFmpeg stopped. Run `./short scene 1 --draft` and read FFmpeg's message. Often the disk is full or `out/` is not writable. |
| the picture is fine in stills but the video looks wrong | The drawing function keeps state between frames. Frames are rendered in parallel and out of order: compute everything from `f.t`. |
| captions cover a face | Move the camera so the face is at about 40 % of the height, or move the caption down: a larger `captions.style.y`, 0.65 at most. |
| letters show as empty boxes or are missing | The built-in font does not have these characters. Load a font that does with `toon::setFont(...)`. Emoji are not supported. |
| the voice starts late or early against the picture | `voice.wav` has silence at the start that the word times do not know about, or the other way round. Trim the file as shown in `reference/voice.md` and make the word times again from the trimmed file. |
| rendering is slow | Is `-O2` in the build line? Is another heavy program running? Use `draft` and `scene N` while working. Very large filled areas at high zoom cost the most. |
| "no voice" in the output though a file exists | It must be named as in `s.voiceFile` (normally `voice.wav`) and lie in the short's folder. Any format FFmpeg reads works if the name matches. |

## Word times

| What you see | Cause and fix |
|---|---|
| "the file name contains ...; rename the file" | The tools hand file names to FFmpeg through the shell and refuse names that cannot be passed safely: a line break anywhere, and on Windows `%` or a double quote. Copy the file to a plain name such as `reference1.mp4`. |
| `faster-whisper is not installed` | Install it into the project's `.venv` (see `reference/voice.md`), or use `tools/wordtimes align`. |
| pip fails to install it | Often a very new or very old Python. Use way 2 (`wordtimes align`); it needs nothing. |
| few words of the text are found in the recording | Wrong language guessed (add `--language`), or the user read a different text. |
| `more pauses than words` | The recording is noisy or is not this text. Ask for a cleaner take, or use way 1. |

## When you are stuck

Go back to the last state that worked: build `shorts/blank` and run `./short draft`. If that works, the tools are fine and the fault is in the new code. Then render single stills of the broken scene with `--half` and change one thing at a time.
