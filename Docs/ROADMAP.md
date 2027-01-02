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
- [x] **14. Even battles.** The peaks of Merciless smoothed, no rest on shrines for foes who have lost patience, and squirrels who press a beaten enemy. No battle played by an average or better squirrel lasts beyond 28 rounds.
- [x] **15. Looks: one face.** Arai Kanae as a painted bust, in dialogue and in the forecast, made by formula in `Tools/Portraits`.
- [x] **16. Save anywhere.** A battle is written down after every action. Leave at any moment, or lose power, and Continue goes back to the same turn with the same luck and rewinds.
- [x] **17. Looks: every face.** Painted busts for all fourteen heroes, Uzen and every kind of foe, each with bones and a temper of their own. Both people are there in a camp talk. The forecast stands between whoever strikes and whoever is struck, with HP before and after.
- [x] **18. Captains with arts.** Every kind of captain and Uzen have one, announced a round before it comes. The squirrels found the levels could stay as they were.
- [x] **19. Looks: real ground.** The board is one piece of land with slopes, banks and ragged borders, and water that laps at it. Tile lines are faint until a tile has to be chosen. Fuller trees, undergrowth, and shrines and graves that stay behind whoever stands there when the camera turns.
- [x] **20. A longer road.** Side roads: battles to take from camp, or leave alone. The first three are The Fare Box, A Very Good Soup and Two Liars. In chapter 8 the lake drains, and the names on its stair have to be kept from the scrapers.
- [x] **21. The five scrolls.** Earth, Water, Fire, Wind and Void, each found on a side road, handed out at camp and carried into battle. Two more side roads: Carry the Ember and An Empty Room.
- [x] **23. Looks: real figures.** Everyone on the board is a person with a face, clothes and a weapon, and four of them ride, each made from the same formula as their portrait. A ring on the ground shows their side, and whoever has acted stands in the shade. A second pass gave them legs, trousers and a stance for each weapon, weapons and horses larger than life, open rings, and the face of each hero floating over them. Boats, lanterns, pots and a few guests are still plain pieces.

## Next: a finished game, growing as it goes
The owner will play when the game feels finished, and is busy until then. So do not wait: take these from the top, one at a time, and finish each before the next. This is a marathon. The owner wants everything to expand along the way, the graphics too: start small and work up. After any change to rules, foes or chapters, send the squirrels (`Scripts\Squirrels.ps1`) and compare with [PLAYTEST.md](PLAYTEST.md).

Milestones marked **Looks** aim at "The look" in [DESIGN.md](DESIGN.md). Each is small enough to push by itself. Look at the screenshots before and after, and compare the time a frame takes with the one under Known gaps.

- [x] **22. The Travelers.** Optional older recruits: see DESIGN.md. Done: Natsuko, Rensei, Gendo, Shizue, Haruki, Mitsue, Tamotsu, Sayo (her id is `barge_sayo`), Yosai, and the way one of them comes along.
- [x] **24. A company worth knowing.** The camp has four pages with faces, and lists the talks closest to the next bond rank first. 62 talks. The ending has a page, Together, with a line for each pair whose bond reached rank 2 (`together` in `Campaign.json`).
- [x] **25. Looks: movement.** Done: people walk and horses trot with the distance covered, and every kind of weapon has its own blow (`FIGURE_MOVES` in `MakeMaterials.py` bends the figures, with no bones). Faces in close-ups blink and breathe, and their loose hair moves by the owner's own hair formula (`HairMotion.h`, from their `tail.js`), stronger among hills and before a Toll, weaker between walls. The picture follows it only a little way, because flat pictures tear: more swing needs hair drawn apart from the face. A small map in the corner, hidden with M. Arrows fly, blades leave an arc, lanterns throw a light, and every chapter has an hour of the day (`hour` in its JSON, `BattleStageEffects.cpp`).
- [x] **26. Sound.** A sound for each kind of blow, hooves, and the air of a place (birds, crickets and an owl, or a river). A battle piece for the raiders, the Registry, Ishigane, Shiomi, Kurehana and the last chapter, and a change of piece every five rounds. Nobody has listened to any of it yet: it is only measured.
- [x] **27. The first hour.** Lessons come when they are needed, now also for side roads, Travelers, scrolls and the arts that captains announce. The rules can be looked up at any time (H), and take their numbers from the rules themselves (`Guide.cpp`).
- [x] **28. Other computers.** A graphics setting with a light choice, and text in three sizes. Measured with `Scripts\Play.ps1 -Shots <folder> -Extra -LightGraphics`; see PLAYTEST.md.
- [x] **29. Last pass.** Every screen looked at, every text checked by a script, version 0.9, a page of credits. The packaged game plays all 24 battles to an end by itself whenever it is built. The owner has been told that it is ready to play. Version 1.0 is theirs to call.

### The second round
- [x] **30. Houses.** The wall tiles of a map are gathered into buildings, each raised as a whole (`BattleStageHouses.cpp`): thatched farms, tiled shops, green temples near a shrine, great houses, and garden walls where a row is long and thin. Doors, porches, lanterns, lit windows, barrels and wood.
- [x] **31. New ground.** Tall reeds hide from everything but the next tile, whoever is shoved onto ice slides, and bows and rituals reach further from a watchtower. Foes and squirrels know the rules. No map uses them yet: maps 25 to 34 will.
- [x] **32. New foes and goals.** The Shieldbearer (go close), the Duellist (use bows) and the War Drummer (silence them first), each with a face and a figure. Goals: stop the couriers before they get away, and hold marked ground. Like the new ground, they wait for maps 25 to 34. The everyday build now merges files as the packaged one does, after two name clashes that only the package saw.
- [x] **33. The story goes on.** Part two, The Dry Spring, is planned in DESIGN.md. The game can close a part and go on from camp.
- [x] **34. Maps 25 to 34.** Part two, The Dry Spring: chapters 11 to 15 and side roads 15 to 19, with all of the new ground, foes and goals. Kiyo joins, and Chota may. Part one now closes with the pouring of the bell, and the epilogues wait for the end.
- [x] **35. Merciless grows with the company.** Foes keep up with the levels that side roads give: all of them on Merciless, half on Harsh, none on Steady or Gentle. The weakest squirrel now wins 5 to 60 percent of the late battles at the first try on Merciless, and the best one nearly all.
- [x] **36. Hair apart from the face.** Each head is painted on three sheets: the head, the loose hair before it, and the same hair behind it. `loose.py` checks that at rest they add up to the whole picture. The owner's hair formula now moves the hair up to three times as far without tearing.

### The third round
- [ ] **37. Weather and white ground.** Salt crust, scree, the Long Wind, and the look of the country over the ridge: white pans, red rock, cloth poles that show the wind, snow.
- [ ] **38. Roped, Water-bearer, Watcher, and `haul`.** Three foes with faces and figures, and the goal of carrying water.
- [ ] **39. Maps 35 to 39.** Chapters 16 and 17, side roads 20 to 22. Tokuji, Mosuke and Hiwa.
- [ ] **40. Maps 40 to 44.** Chapters 18 to 20, side roads 23 and 24. Part two gets its own close, and the ending moves on.
- [ ] **41. People come alive on the board.** Cloth and hair of the figures move in the wind, and they turn their heads to whoever speaks.

### Round after round
**Maps: 34 of about 100.** The owner's standing order: whenever this list is done, start another round that expands everything, until the game has about 100 maps. There is no need to ask before each round.
- Write the next round's milestones, then build them in order. Each round grows every side: story, heroes, foes, goals, terrain, camp, looks, sound and how well it plays.
- A map counts when it has its own layout and its own idea and has passed the check. A mirrored or recoloured copy does not.
- About five maps at a time, each batch finished and pushed. Mix main chapters with optional battles, so the story does not become a hundred battles long. Plan the larger story before writing a batch, and keep what DESIGN.md promises.
- Good maps matter more than many. If a batch feels like more of the same, make new goals, foes or terrain first.
- Every map is tested and played by the squirrels. Run them side by side as they grow in number, and drop none.
- Watch file sizes, loading, saves, the chapter list and the list of camp talks.
- At about 100: the last pass once more, tell the owner, and stop.

Other ideas are parked in [IDEAS.md](IDEAS.md).

### Making pictures and models
- A new face: a class like those in `Tools/Portraits/company.py`, a line in `Scripts/MakePortraits.ps1`, and the picture named after the person. The game shows it by itself, on the left, and mirrored on the right when they are struck. On the computer this is made on, set `PORTRAIT_PYTHON` to `E:\TravelerStage\venv\Scripts\python.exe`.
- The owner's own generators are in `Documents\Codex\Traveler-Tools\Build475\tools` (Apache-2.0, public in their Traveler repository): `head_model.py` for faces and hair, and builders for houses, trees, weapons, cloth and ground. The hair formula `tail.js` in their NeDO-Wardrobe folder may be published here too, by the owner's leave. That leave covers this file only.
- Those folders are read-only. Copy the code that is needed into this repository, with its notice, where it came from, and that it was changed.
- Traveler is a fan project set in somebody else's world. Use its methods. Take no portraits, models, costumes, clans, crests or dialogue from it.
- No Hunyuan or SDXL: nobody has checked their licences for a game that might be released. Keep the MIT and Apache-2.0 notices of anything from Photohuman or GNM.
- A new person on the board: a line in `Scripts/MakeFigures.ps1` under their key in `Units.json`. Without a figure they are a plain wooden piece.
- Pictures and models go through Git LFS, at sensible sizes.
- Nothing is installed, bought or downloaded without the owner's word.

## For the owner to decide
- Whether and where to release the game. Nothing has been published except this source code. The packaged program is not signed, so Windows will probably warn about an unknown publisher.
- The subtitle "War of the Bells" was picked for the owner, who may still change it.

## Known gaps
- Nobody has played the campaign by hand. All balance numbers come from simulated players.
- Nobody has listened to the sound. It was only measured, and the music may be too quiet at the default volumes. The console command `FiveBells.WriteSounds` writes every clip to `Saved/Sounds`.
- A real gamepad, full screen in a visible window, and the packaged game on a computer without Unreal have not been tried. Only chapter 1 was played in the packaged build.
- The lessons were written without watching a new player. The play-through logs how long a frame takes: about 6 ms on the computer it was made on. Slower ones have not been tried.
- Beacons and sluice gates stand at the north side of their tile, so with the camera turned they can stand in front of a figure.
- Average players and better almost never lose on Steady, and seldom on Harsh. That may be right, since heroes are still forced out, but only people can say whether it feels too safe.
- With 14 heroes, scrolls and side roads, the camp is one long list. Milestone 24 should give it tabs.
- A captain coming back in chapter 9, and a full set of metals ending the Toll in chapter 10, are tested but have not been seen on screen.
- Decided by the owner: the Android file server section in `Config/DefaultEngine.ini` stays, in case of a port later. Its token is public, so generate a new one before any Android build.

## Rules for the work
- The owner named the game **Five Rings** on 1 January 2027. It was Five Bells before. Use the new name for whatever a player sees. Code, modules, folders, the repository and the save folder stay `FiveBells`, and so do the five bells of the story. Nothing may be taken from Legend of the Five Rings. The subtitle, War of the Bells, is a suggestion the owner has not confirmed.
- For anything inspired by the owner's earlier games, their rule is: "rename as you need and just keep the feel". Our own names and stories; the same mood, humour and kind of person. This does not loosen the limit on Legend of the Five Rings.
- Everything stays original: no names, characters, places, plots, art or music from any existing game or setting.
- `FiveBellsCore` never includes Engine, actors or UI, and has no randomness outside `FBattle::Random`.
- New rules come with tests. New chapters are data, not code: add the file to `Content/Data/Chapters` and its name to `Content/Data/Campaign.json`, which also holds the camp talks.
- Plans and research go to Sonnet 5.6.
