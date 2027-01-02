# Five Rings: War of the Bells

A turn-based tactics RPG in Unreal Engine 5.9, written in C++.

Five great bells kept the dead of the island realm asleep. One has cracked, and the five houses blame each other. Arai Kanae, a bell-founder's daughter, sets out to learn who is lying.

- **No one is lost for good.** A defeated hero retreats, bruised, and is back for the next chapter.
- **Stances.** Stone beats Wind, Wind beats Tide, Tide beats Stone. You choose yours when you attack and keep it while defending.
- **Camp.** Between chapters, choose how to spend a few actions: rest, train, or let two heroes talk.
- **Arts.** Each hero has one signature move, once in every battle.
- **The Toll.** Every third round the cracked bell rings and changes the battlefield. You always see what is coming.

The setting, houses, characters, maps and art are original to this project. It has nothing to do with Legend of the Five Rings. In the code the game still goes by its first name, FiveBells.

## Build and test

Needs Windows, Unreal Engine 5.9 and MSVC 14.44.35211 or newer. In PowerShell:

    Scripts\Build.ps1      # build the editor target
    Scripts\Test.ps1       # run the rules tests without a window
    Scripts\Play.ps1       # play
    Scripts\Check.ps1      # all of it: build, tests and a scripted play-through with screenshots
    Scripts\MakeMaterials.ps1  # rebuild Content\Art, only after changing MakeMaterials.py
    Scripts\Package.ps1    # a version that runs without the editor, checked, and then put into Packaged\Windows

The scripts find the engine from the registry. Set `UE_ROOT` to override that.

The packaged game needs only the `Packaged\Windows` folder. Start `FiveRings.exe` in it. It keeps its save and settings in `%LOCALAPPDATA%\FiveBells\Saved`, away from those of the editor build.

## Controls

| Mouse and keyboard | Gamepad | Does |
|---|---|---|
| Left click | D-pad or left stick, then A | Select a hero, move, pick a target, press a button |
| 1, 2, 3 | Left, right | Stone, Wind, Tide while aiming |
| Enter | A | Attack; Continue or New game on the title screen |
| Right click or Esc | B | Back, or undo the move |
| Space | X | Wait |
| X | Y, then its button | Use the selected hero's art |
| | LB, RB | To the next hero who can act |
| E, R, F | Y, then pick the button | End turn, rewind one action, auto-battle on or off (B stops it) |
| O, or Esc with nothing selected | Menu | Settings |
| Hold left Shift | Hold RT | Fast-forward |
| WASD or arrows, wheel | Right stick, press it to zoom | Move and zoom the camera |
| Q, C | Press left stick | Turn the camera a quarter |
| V | Y, then Danger | Show every tile the foes could strike next |
| H | Menu, then How to play | The rules, to look things up in |
| M | | Show or hide the small map. Click on it to look there |
| T | View | Look at the tiles the next Toll has marked |
| G | LT | Look at what the goal needs: a beacon, an item, an exit |

Whichever was used last is in charge, and the hints on screen follow it.

## Where things are

| Path | What |
|---|---|
| `Source/FiveBellsCore` | Battle rules. No actors, no UI, deterministic. |
| `Source/FiveBells` | Board, figures, camera, input and HUD. |
| `Source/FiveBells/Private/Synth.cpp` | Every sound and piece of music, computed at run time. The console command `FiveBells.WriteSounds` saves them as .wav files in `Saved/Sounds`. |
| `Content/Data` | Units, chapters, chapter order and camp talks as JSON. |
| `Content/Data/Portraits` | Painted faces, made by `Scripts/MakePortraits.ps1` from the formulas in `Tools/Portraits`. |
| `Content/Data/Figures` | The people on the board, made by `Scripts/MakeFigures.ps1` from the same formulas. |
| `Content/Art` | Materials, built by `Scripts/MakeMaterials.py`. |
| `Docs/DESIGN.md` | Rules, formulas, story. |
| `Docs/ROADMAP.md` | What is done and what is next. |
| `Docs/PLAYTEST.md` | What the simulated players found. `Scripts\Squirrels.ps1` sends them out again. |
| `Docs/IDEAS.md` | Ideas waiting their turn. |

## Credits

- The hair in the close-ups moves by a formula of the owner of this repository, published here by their leave: `Source/FiveBellsCore/Public/HairMotion.h`.
- The faces and hairstyles are made by formulas from github.com/akodoreign/Traveler (Apache License 2.0): `Tools/Portraits`.
