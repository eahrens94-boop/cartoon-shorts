#!/usr/bin/env python3
"""word_times.py - a start time for every spoken word, with a speech recogniser that runs on this computer.

    python word_times.py voice.wav --out words.txt
    python word_times.py voice.wav --script story.txt --out words.txt
    python word_times.py voice.wav --language de --model small --out words.txt

Writes one line per word: "start end word" (seconds).

With --script the words are taken from your text (the recogniser mishears names and
numbers) and only the times come from the recording. Lines of the text that start
with # are skipped.

Needs the free package "faster-whisper" (pip install faster-whisper). The first run
downloads the speech model once (base: about 150 MB, small: about 500 MB); after that
it works without internet. Nothing is uploaded.
"""
import argparse
import difflib
import re
import sys


def plain(word):
    return re.sub(r"[^\w]", "", word, flags=re.UNICODE).lower()


def recognise(path, model_name, language):
    try:
        from faster_whisper import WhisperModel
    except ImportError:
        sys.exit("faster-whisper is not installed. Run: pip install faster-whisper   "
                 "(or use tools/wordtimes.cpp, which needs nothing)")
    model = WhisperModel(model_name, device="cpu", compute_type="int8")
    segments, info = model.transcribe(path, language=language, word_timestamps=True, beam_size=5)
    words = []
    for segment in segments:
        for w in segment.words or []:
            text = w.word.strip()
            if text:
                words.append([float(w.start), float(w.end), text])
    print(f"recognised {len(words)} words, language {info.language}", file=sys.stderr)
    return words


def read_script(path):
    out = []
    with open(path, encoding="utf-8-sig") as f:
        for line in f:
            if line.startswith("#"):
                continue
            out += [w for w in line.split() if plain(w)]
    return out


def fit_script(heard, script):
    """Give every word of the script a time, using the recognised words as anchors."""
    a = [plain(w[2]) for w in heard]
    b = [plain(w) for w in script]
    times = [None] * len(script)
    for block in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        for k in range(block.size):
            times[block.b + k] = (heard[block.a + k][0], heard[block.a + k][1])
    matched = sum(t is not None for t in times)
    # words the recogniser heard differently: spread them evenly between their neighbours
    i = 0
    while i < len(times):
        if times[i] is not None:
            i += 1
            continue
        j = i
        while j < len(times) and times[j] is None:
            j += 1
        start = times[i - 1][1] if i > 0 else (heard[0][0] if heard else 0.0)
        end = times[j][0] if j < len(times) else (heard[-1][1] if heard else start + 0.3 * (j - i))
        if end <= start:
            end = start + 0.05 * (j - i)
        step = (end - start) / (j - i)
        for k in range(i, j):
            times[k] = (start + step * (k - i), start + step * (k - i + 1))
        i = j
    print(f"{matched} of {len(script)} words of the text were found in the recording", file=sys.stderr)
    if script and matched < 0.6 * len(script):
        print("warning: text and recording differ a lot. Is this the right text?", file=sys.stderr)
    return [[t[0], t[1], w] for t, w in zip(times, script)]


def main():
    ap = argparse.ArgumentParser(description="start time of every spoken word")
    ap.add_argument("audio")
    ap.add_argument("--script", help="text file with the words that were spoken")
    ap.add_argument("--language", help="for example en or de; leave out to detect it")
    ap.add_argument("--out", "-o", help="write the result to this file instead of printing it")
    ap.add_argument("--model", default="base", help="tiny, base, small or medium (bigger = more exact, slower)")
    args = ap.parse_args()
    words = recognise(args.audio, args.model, args.language)
    if not words:
        sys.exit("no speech recognised in the recording")
    if args.script:
        words = fit_script(words, read_script(args.script))
    lines = "".join(f"{start:.2f} {end:.2f} {text}\n" for start, end, text in words)
    if args.out:
        with open(args.out, "w", encoding="utf-8", newline="\n") as f:
            f.write(lines)
        print(f"wrote {len(words)} words to {args.out}", file=sys.stderr)
    else:
        if hasattr(sys.stdout, "reconfigure"):
            sys.stdout.reconfigure(encoding="utf-8")
        sys.stdout.write(lines)


if __name__ == "__main__":
    main()
