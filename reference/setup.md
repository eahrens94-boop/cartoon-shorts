# Step 1: tools and the test clip

Goal: a C++ compiler and FFmpeg work on the user's computer, and a three-second test clip plays.

## 1. See what is there

Run these and read the answers. Do not ask the user what they have installed.

```
g++ --version
clang++ --version
ffmpeg -version
```

One compiler is enough (`g++` or `clang++`; on a Mac `g++` is usually clang under another name, which is fine). It must know C++17: GCC 8 or newer, Clang 7 or newer, Apple Clang 11 or newer.

Which system is it? On Windows the shell is PowerShell or Git Bash, on macOS `uname` prints `Darwin`, on Linux `Linux`.

If both are present, go to "The test clip".

## 2. Install what is missing

Tell the user in one or two sentences what you want to install, that it is free, and roughly how big it is. Wait for a yes. Then run the command yourself. If a command needs the user's password or a click in a window, say so before you start it.

### Windows

`winget` is part of Windows 10 and 11.

```
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT --accept-source-agreements --accept-package-agreements
winget install -e --id Gyan.FFmpeg --accept-source-agreements --accept-package-agreements
```

The first is the compiler (GCC), the second FFmpeg. Together they are a download of a few hundred MB.

The two `--accept-...` options agree to the terms of the winget package source and to the licences of the two programs in the user's name, without showing them. Both programs are free, open-source software (GPL). Say this when you ask for the yes; if the user wants to read the terms first, run the commands without these options and let the user answer the questions.

A program installed this way is found only by a shell that was started afterwards. If `g++ --version` still fails right after the install:

- look for `g++.exe` and `ffmpeg.exe` in `%LOCALAPPDATA%\Microsoft\WinGet\Links` and, if they are there, put that folder at the front of `PATH` for your commands, or
- ask the user to close the app completely and open it again, then check once more.

If `winget` itself is missing, ask the user to install "App Installer" from the Microsoft Store, or to update Windows.

### macOS

Compiler: `xcode-select --install` opens a window; the user clicks "Install" (the command line tools, about 1 to 2 GB, can take ten minutes or more). Afterwards `clang++ --version` works.

FFmpeg: `brew install ffmpeg` if Homebrew is there (`brew --version`). If it is not, ask whether to install Homebrew first (the command on https://brew.sh; it asks for the Mac password in the terminal, which the user has to type themselves).

### Linux

```
sudo apt install -y g++ ffmpeg           Debian, Ubuntu, Mint
sudo dnf install -y gcc-c++ ffmpeg       Fedora (ffmpeg-free on some versions)
sudo pacman -S --needed gcc ffmpeg       Arch
```

`sudo` asks for the password. If you cannot type it, give the user this one line to run in their own terminal.

### No shell on the user's computer

If you are running in a place without a shell on the user's machine and `g++` or `ffmpeg` is missing and cannot be installed, say so plainly: this skill needs Claude Code or the Code tab of the Claude desktop app.

## 3. The test clip

In the project, build and run the blank short:

```
cd shorts/blank
g++ -std=c++17 -O2 -pthread short.cpp -o short        (Windows: g++ -std=c++17 -O2 -static short.cpp -o short.exe)
./short draft
./short still 1.0 out/still.png
```

On Windows in PowerShell the program starts as `.\short.exe`, in Git Bash as `./short.exe`.

Look at `out/still.png` yourself: a person waving in front of hills, a dog next to them, the words "It works!" in the middle. Then tell the user where `out/draft.mp4` is and ask them to open it. It is three seconds long and has sound.

Then build the example the same way in `shorts/example` and run `./short draft`. That is a whole short of about 35 seconds. Show the user one still and tell them where the video is. Now they have seen what the finished thing looks like.

## 4. Build the helper tools

Two small programs are needed in step 5 and 6. Build them once, in the project's `tools` folder:

```
cd tools
g++ -std=c++17 -O2 wordtimes.cpp -o wordtimes
g++ -std=c++17 -O2 -pthread chart.cpp -o chart
```

On Windows add `-static`, leave out `-pthread` and name them `wordtimes.exe` and `chart.exe`.

## 5. Optional: Python

Only step 6 can use Python (for exact word times from a recording). Do not install it now. `reference/voice.md` explains when it is worth it and what to do without it.

## Notes

- Always start the program from the folder of the short. It looks for `words.txt` and `voice.wav` there and writes into `out/`.
- `-O2` matters. Without it rendering is about five times slower.
- On Windows `-static` puts everything into the `.exe`, so it starts without extra files next to it.
- If something fails, read `reference/troubleshooting.md`.
