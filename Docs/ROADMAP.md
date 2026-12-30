# Roadmap

Work top to bottom. A milestone is done when `Scripts\Check.ps1` passes, the screenshots in `Saved\Shots` look right, and it is pushed.

## Done
- [x] **1. Project.** Two modules, build and test scripts, JSON data.
- [x] **2. Battle rules.** Movement, terrain, combat, stances, bonds, growth, retreat, carry and resolve, the five Toll effects, enemy behaviour, auto-battle.
- [x] **3. Playable chapter 1.** Board, figures, camera, HUD, forecast, dialogue, undo, rewind, result screen.
- [x] **4. Campaign.** Title screen, chapter order, save file. Heroes keep level, XP, stats and bonds between chapters. Bruised after a retreat. Camp with 2 actions, 3 with the bonus: Rest, Train, Talk.
- [x] **5. New objectives.** Escort, reach a tile, survive N rounds, protect, with allies who move by themselves.
- [x] **6. Chapters 2 to 4.** Rokuta, Sumire and Hatsu join. Tests play the whole campaign in order with one company.
- [x] **7. Sound and feel.** Generated sound effects and music, a bell for the Toll, hit pauses, retreat and Toll animation, distinct archers, pointers to marked tiles.
- [x] **8. Chapters 5 to 7.** Jinpachi, Suzu and Tsuzura join. Lanterns to protect, beacons to light, and a book to steal.
- [x] **9. Chapters 8 to 10.** Orie and Kanbei Roku join. Gates to seize, captains to force out together, a last battle in two stages, and the ending.
- [x] **10. Finish.** Settings, difficulty, gamepad, a balance pass over all ten chapters, and `Scripts\Package.ps1`, which builds and checks a Windows version that runs without the editor.
- [x] **11. Looks and comfort.** Own materials, richer scenery and figures, light and small effects. A camera that turns, a danger view, lessons, a warning before ending a turn early, and a way out of a battle.
- [x] **12. Arts and close-ups.** One signature art for each hero. Close-ups of whoever speaks, figures that stir, finer panels and buttons.
- [x] **13. Squirrels.** Five simulated players of rising skill, who log every blow and every foe's turn. From their data: foes with tempers, no more standoffs, Harsh set anew and a fourth difficulty, Merciless. See [PLAYTEST.md](PLAYTEST.md).

## Next
Every planned milestone is done. What comes next should come from people playing it. Do not invent new milestones: wait for the owner. Ideas are parked in [IDEAS.md](IDEAS.md) and taken up one at a time. This is a marathon.

## For the owner to decide
- Whether and where to release the game. Nothing has been published except this source code. The packaged program is not signed, so Windows will probably warn about an unknown publisher.

## Known gaps
- Nobody has played the campaign by hand. All balance numbers come from simulated players.
- Nobody has listened to the sound. It was only measured, and the music may be too quiet at the default volumes. The console command `FiveBells.WriteSounds` writes every clip to `Saved/Sounds`.
- A real gamepad, full screen in a visible window, and the packaged game on a computer without Unreal have not been tried. Only chapter 1 was played in the packaged build.
- The lessons were written without watching a new player. The play-through logs how long a frame takes: about 6 ms on the computer it was made on. Slower ones have not been tried.
- Progress is saved at camp, not in the middle of a battle.
- Shrines and graves stand at the north side of their tile, so with the camera turned they can stand in front of a figure.
- Average players and better almost never lose on Steady, and seldom on Harsh. That may be right, since heroes are still forced out, but only people can say whether it feels too safe.
- Chapter 10 on Merciless can drag on past 30 rounds when heroes keep away. One battle in 5,618 on Merciless did not end by round 60.
- With 14 heroes the camp talks are far down the list.
- Chapter 8 is short for a careful player, about 4 rounds.
- A captain coming back in chapter 9, and a full set of metals ending the Toll in chapter 10, are tested but have not been seen on screen.
- Decided by the owner: the Android file server section in `Config/DefaultEngine.ini` stays, in case of a port later. Its token is public, so generate a new one before any Android build.

## Rules for the work
- Everything stays original: no names, characters, places, plots, art or music from any existing game or setting.
- `FiveBellsCore` never includes Engine, actors or UI, and has no randomness outside `FBattle::Random`.
- New rules come with tests. New chapters are data, not code: add the file to `Content/Data/Chapters` and its name to `Content/Data/Campaign.json`, which also holds the camp talks.
- Plans and research go to Sonnet 5.6.
