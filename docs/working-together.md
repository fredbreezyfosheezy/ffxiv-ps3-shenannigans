# Working together: Fred, Claude and Codex

For Fred. Codex reads `AGENTS.md` by itself when it starts in this folder. That file has the rules, the map of the code, the checks and the traps of the PS3. `docs/worklog.md` says where things stand and who is doing what. You keep the wheel: you choose the task, you try the result.

## Once, at the beginning

1. **Start a history**, so that every change can be seen and taken back. Open `Start Version History.command`. It covers the code and the notes only. The game's files, the maps, the recording and your logs stay out, and nothing leaves this Mac.
   Codex likes it too: in a folder without one it begins by only reading.
2. **Start Docker**, as you do for your Bahamut server, when Codex should run the checks at the desk. The first time it makes an image for them, which needs the internet and some minutes.
3. **Open this folder in Codex**: `ffxiv-ps3` itself, not a folder above it or in it.
4. Paste this first:

> Read AGENTS.md, docs/worklog.md and README.md. Then tell me in your own words what this project is, the eight rules, and how you would check a change to ps3/ui.h. Do not change anything yet.

If the answer names the 234 MB, `toLocal` or `docker.sh quick`, it has read them.

## A good first task

It is small, it is worth something, and your PS3 can prove it:

> Take the first task in docs/worklog.md under "What could be next": the bar of skills costs 6.2 ms. Write your line under "Who has what", mend it in ps3/ui.h so that it looks exactly the same, run the checks from AGENTS.md, show me the picture before and after, and write your entry in the log. Then tell me what to open to try it.

Then open `Send Viewer to PS3.command`, draw the spear for half a minute, leave the game, open `Get PS3 Results.command`. The number after "squares over it in" was 6.2 ms.

## Passing work from one to the other

**To Codex:**

> Read docs/worklog.md first. I would like you to do: ... Claim the files, keep to one subject, run the checks, and write an entry when you are done.

**Back to Claude:**

> Codex worked on the PS3 project. Read docs/worklog.md and the files it changed on my Mac before you write anything, and tell me what you think of it.

**When you would like a second opinion**, this works both ways:

> Do not change anything. Look at the last entry in docs/worklog.md and at the changes that belong to it. What could go wrong on the real PS3?

## Three habits that save trouble

- **One at a time in the same files.** `main.cpp`, `hero.h` and `play.h` are where they would step on each other. While Codex is in one of them, give Claude something else, or a question.
- **Commit after everything you liked.** Say to Codex: "Commit this, with a short message." If something breaks later, you can go back to it.
- **Your PS3 has the last word.** The emulator lets things pass that the console does not. After a larger change send the log to whoever made it: it lies in `work/results/console/view.log`.

## What to know about privacy

What Codex reads goes to OpenAI, as what Claude reads goes to Anthropic. Both are told to leave the game's files, passwords and keys alone, but a file with rules is a request and not a lock. So:

- Do not give Codex full access to the whole Mac. The usual setting, writing in this folder only and asking for the rest, is right for this project.
- When it asks to read or run something outside, look at what it is. The toolchain, RPCS3 and Docker are fine. Your Bahamut project's `work/private.password` and `.env` are never needed.
- Do not put this project on GitHub as it is. If you ever want to, ask one of us to look through it first.

## Which one for what

Try it out and trust your own eyes more than this. As a start: Claude has made the drawing, the bodies and the fights, and knows why they are as they are. Codex sits on your Mac, so it can build with the real compiler and run the checks right in the folder. Tasks with a file of their own, such as reading the game's sounds, are good for whoever is free.
