# Five Bells: Clan War Tactics

A turn-based tactics RPG in Unreal Engine 5.9, written in C++.

Five great bells kept the dead of the island realm asleep. One has cracked, and the five houses blame each other. Arai Sayo, a bell-founder's daughter, sets out to learn who is lying.

- **No one is lost for good.** A defeated hero retreats, bruised, and is back for the next chapter.
- **Stances.** Stone beats Wind, Wind beats Tide, Tide beats Stone. You choose yours when you attack and keep it while defending.
- **Camp.** Between chapters, choose how to spend a few actions: rest, train, or let two heroes talk.
- **The Toll.** Every third round the cracked bell rings and changes the battlefield. You always see what is coming.

The setting, houses, characters, maps and art are original to this project.

## Build and test

Needs Windows, Unreal Engine 5.9 and MSVC 14.44.35211 or newer. In PowerShell:

    Scripts\Build.ps1      # build the editor target
    Scripts\Test.ps1       # run the rules tests without a window
    Scripts\Play.ps1       # play
    Scripts\Check.ps1      # all of it: build, tests and a scripted play-through with screenshots

The scripts find the engine from the registry. Set `UE_ROOT` to override that.

## Controls

| Input | Does |
|---|---|
| Left click | Select a hero, move, pick a target, confirm |
| 1, 2, 3 | Stone, Wind, Tide while aiming |
| Enter | Attack; Continue or New game on the title screen |
| Right click or Esc | Back, or undo the move |
| Space | Wait |
| E | End turn |
| R | Rewind one action, 3 per battle |
| F | Auto-battle on or off |
| Hold left Shift | Fast-forward |
| WASD or arrows, wheel | Move and zoom the camera |
| T | Look at the tiles the next Toll has marked |

## Where things are

| Path | What |
|---|---|
| `Source/FiveBellsCore` | Battle rules. No actors, no UI, deterministic. |
| `Source/FiveBells` | Board, figures, camera, input and HUD. |
| `Source/FiveBells/Private/Synth.cpp` | Every sound and piece of music, computed at run time. The console command `FiveBells.WriteSounds` saves them as .wav files in `Saved/Sounds`. |
| `Content/Data` | Units, chapters, chapter order and camp talks as JSON. |
| `Docs/DESIGN.md` | Rules, formulas, story. |
| `Docs/ROADMAP.md` | What is done and what is next. |
