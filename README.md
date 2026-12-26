# cartoon-shorts

A skill for Claude: make vertical cartoon shorts with C++ and FFmpeg. Claude writes small programs that draw every frame; FFmpeg turns them into a video. You bring a story and your voice.

The skill is free and has nothing to sell. You need Claude itself (the Code tab of the Claude app, or Claude Code) with your Claude account, and two free tools that Claude installs after asking you. Your voice recording and your videos stay on your computer. Claude reads your text and looks at check pictures of the short while it works, as in any conversation with it.

## Install

**Claude Code, or the Code tab of the Claude desktop app:** put this folder into your personal skills folder, so that the file `SKILL.md` ends up here:

- macOS and Linux: `~/.claude/skills/cartoon-shorts/SKILL.md`
- Windows: `%USERPROFILE%\.claude\skills\cartoon-shorts\SKILL.md`

The easy way: start Claude in any folder and say "Unpack cartoon-shorts.zip from my Downloads folder into my personal skills folder." Then start a new conversation.

**Claude apps with skill upload:** upload the zip file under Settings, Capabilities, Skills. Making videos needs a shell on your own computer, so use the Code tab for the actual work.

## Use

Open an empty folder with Claude and say what you want, for example:

- "Make me a cartoon short."
- "Set up everything for cartoon shorts and show me the example."
- "Mach mir einen Cartoon-Short über eine wahre Geschichte."

Claude checks your computer, installs the two free tools it needs (a C++ compiler and FFmpeg) after asking you, and leads you through the steps.

## What is inside

- `SKILL.md` and `reference/`: the instructions Claude follows
- `channel/`: the project Claude copies into your folder, with a small C++ toolbox, an example short that renders out of the box and a blank start for your own

## Licence

Public domain (Unlicense), see `LICENSE`. The bundled font Lilita One is under the SIL Open Font License 1.1, see `channel/toolbox/font/OFL.txt`.
