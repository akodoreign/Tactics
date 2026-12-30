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

## Next
- [ ] **10. Finish.** Done: settings, difficulty, gamepad. Left, once all ten chapters are in: balance pass, packaged release.

## Team
A lead session gives milestones 5 to 10 to one agent each. Agents commit to local `team/m5` to `team/m10` branches, in working copies under `C:\Users\akodo\Tactics-team`. Only the lead merges to main and pushes, after `Scripts\Check.ps1` passes on the merged result.
Any other session: if a `team/*` branch has a commit from the last 5 hours, or that folder has files changed in that time, the team is at work. Change nothing, say so and stop. Otherwise ignore this section.

## Known gaps
- Balance numbers come from auto-battle, which plays recklessly. No person has playtested yet.
- Bond gains are not shown during battle, only the totals at camp.
- The scripted play-through has never lost a battle, so trying again has not been seen on screen. Neither has a lost goal.
- Progress is saved at camp, not in the middle of a battle.
- Decided by the owner: the Android file server section in `Config/DefaultEngine.ini` stays, in case of a port later. Its token is public, so generate a new one before any Android build.
- Chapter 4 may be too forgiving: test players never lose it, they only take bruises. Chapters 2 to 4 have not been tried on Gentle or Harsh.
- Gamepad control has only been tried with simulated key presses, and full screen never in a visible window. A person with a real pad should try both.
- Harsh is probably too hard: auto-battle wins chapter 1 only 4 times in 20. Gentle and Harsh are first guesses until the balance pass.
- Nobody has listened to the sound yet. It was only measured, and the music may be too quiet at the default volumes. The console command `FiveBells.WriteSounds` writes every clip to `Saved/Sounds`.
- Nobody has played the campaign by hand. Chapter 8 is short, chapter 9 costs the most retreats, and the camp bonus is rare in both.
- A captain coming back in chapter 9, and a full set of metals ending the Toll in chapter 10, are tested but have not been seen on screen.
- Harsh hardly changes chapters 5 and 7 for auto-battle, though chapter 1 is very hard on it. The balance pass should even this out.

## Rules for the work
- Everything stays original: no names, characters, places, plots, art or music from any existing game or setting.
- `FiveBellsCore` never includes Engine, actors or UI, and has no randomness outside `FBattle::Random`.
- New rules come with tests. New chapters are data, not code: add the file to `Content/Data/Chapters` and its name to `Content/Data/Campaign.json`, which also holds the camp talks.
- Plans and research go to Sonnet 5.6.
