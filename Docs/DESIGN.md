# Design

## Pillars
1. **Defeat costs something, never someone.** Heroes retreat; the story moves on.
2. **Everything is readable.** Forecasts are exact, stances are visible, the Toll is announced.
3. **The bell is the clock.** The map does not stay the same for long.

## The look
The bar was set by the owner with a picture of a recent big-budget tactics game. It is a level of quality to reach, never a design to copy.
- **People:** painted anime faces, not realistic ones. In a forecast, a large bust on each side, facing in. On the board, human proportions, real clothes and weapons.
- **Ground:** worn grass, sand, rubble and walls with height. Tile lines only where they matter.
- **Light:** warm, from one side, with soft shadows.

## World
Five bells hold the dead by the names rung into them. Each house keeps one. The five rings of the title are the sound of them.

| House | Land and trade | On the field |
|---|---|---|
| Ishigane | mountain smiths | heavy guards |
| Shiomi | tidal coast, boats | spears, at home in shallows |
| Kurehana | dyers and envoys | duelists, archers |
| Tomoshibi | lantern-keepers | healers, ritualists |
| Nobori | open plains | riders |

A sixth, founding house, Naruko, had its names filed off the bells. Kanae's late father cracked a bell to force the realm to remember them. Chancellor Uzen, keeper of the registry, hides this and feeds the houses forged accusations.

The lead is Arai Kanae. In the data and in saved games her id is still `sayo`, her first name, so the Traveler called Sayo needs another.

**The law of the charm.** Every warrior carries a small brass charm. When it rings, comrades carry them off the field. Striking a retreating warrior is the one law nobody breaks. It is why the war has lasted so long.

**The Travelers** (all eight are in the game). Eight wanderers of no house, heroes of the owner's earlier game, now about twelve years older: people in their prime with a hard road behind them, not old ones. They can be found and asked along, one at a time, mostly in optional battles. Nobody needs them to finish the game, none of them leads a chapter, and the story stays with the new heroes. They come with given names only, and with new lives, drawn anew but for the one or two features in the table that make them who they are; nothing of the world they came from comes along.

| Name | Age, about | Was | To be known by |
|---|---|---|---|
| Natsuko | 32 | scout and wrestler | short dark hair, brown skin, a scar across the nose |
| Rensei | 29 | duelist and bodyguard | white hair, a small mole on the left cheek |
| Gendo | 40 | magistrate who follows the evidence | black hair, thin round gold spectacles |
| Shizue | 30 | tactician | brown hair to the jaw, a round, friendly face |
| Haruki | 32 | priest who studies silent spirits. Keep him apart from our Haruka in looks | short tousled brown hair, thick brows |
| Mitsue | 35 | actress and spy | black hair combed back, a red half mask over the eyes (the Kurehana captain wears half a mask of black, over one eye) |
| Tamotsu | 41 | emissary and trader | a full black beard with the first grey in it, a broad smile, laugh lines |
| Sayo | 30 | wandering herbalist, born on a rice barge | long brown hair with a fringe, freckles (Haruka has freckles too: let hair and age tell them apart) |

One of them at a time comes along to the chapters, chosen at camp, and stands beside the company wherever there is room. Side roads have companies of their own. `traveler` in `Units.json` marks them, `joins` or the heroes of a side road bring them in, and chapters are balanced without them.

**Yosai** (optional too, and last to be found). A monk who is never serious and has a habit of rounding up adventurers: he is why the Travelers are on the road again. He jokes, keeps count of the attempts on his life, and now and then mentions something from hundreds of years ago as if he had been there. His tattoos are the marks struck into bells. He goes by no other name taken from elsewhere.

*The game never settles whether he is truly ancient or a very good liar.* This is the owner's rule, and it holds for chapters, camp talks, endings, item texts and his unit card. Nothing confirms it or rules it out, the narrator included, and every hint has an ordinary explanation that is just as likely. Others may be sure either way, and disagree. He never hides a scroll, and does not give his life to reveal one.

## Retreat
- At 0 HP a unit leaves at once. Enemies follow the same law.
- **Carry:** the nearest ally within 3 tiles has -2 MOV on its next turn.
- **Resolve:** allies with bond rank 2+ get +2 damage until the end of their next turn.
- **After the battle:** a retreated hero keeps earned XP, misses the +20 survival XP, and is Bruised (max HP -max(2, HP/10), not stacking) until rested at camp.
- **Losing:** the battle is lost only if every hero retreats or the objective fails. The chapter can then be tried again; nothing from the lost attempt is kept, good or bad.
- **Rewind:** 3 per battle on Steady. The random seed is part of the saved state, so repeating the same action gives the same result.

## Combat (integers, floor division)
- Hit = clamp(weapon hit + SKL*2 - foe SPD*2 - terrain avoid + stance + bonds, 10, 100)
- Damage = max(1, POW + might + stance + bonds + resolve - (DEF or WRD) - terrain defence)
- Crit = clamp(weapon crit + SKL - foe SKL, 0, 30), for damage * 3/2
- Order: attack, counter if in range, then one follow-up by a side with SPD at least 4 higher
- Stance advantage: +2 damage, +10 hit. Disadvantage: -2, -10. A stance changes only when attacking.
- Bonds, best adjacent ally only: rank 1/2/3 at 10/25/45 points; +3 hit and avoid per rank, +1 damage at rank 2+. +2 points per combat side by side, +3 per heal, at most 6 per pair per battle.
- Lantern attacks use WRD and do +5 to the Unrested.

| Terrain | Move (mounted) | Avoid | Defence |
|---|---|---|---|
| Plain, road, bridge, grave | 1 (1) | 0 | 0 |
| Forest | 2 (3) | 20 | 1 |
| Hill | 2 (3) | 10 | 2 |
| Shallows | 3 (4), Shiomi 1 | -10 | 0 |
| Shrine, heals 5 at phase start | 1 (1) | 10 | 1 |
| Tall reeds: can only be struck from the next tile | 2 (2) | 0 | 0 |
| Ice: whoever is struck on it from the next tile, or shoved onto it, slides until something stops them. Deep water costs them half their health | 1 (1) | -10 | 0 |
| Watchtower: bows and rituals reach one tile further from it | 2 (blocked) | 10 | 1 |
| Deep water, wall | blocked | | |

Map symbols in that order: `.` plain, `=` road, `B` bridge, `g` grave, `F` forest, `H` hill, `~` shallows, `S` shrine, `r` reeds, `i` ice, `T` watchtower, `W` deep water, `#` wall.

XP: 100 per level. Damaging exchange clamp(10 + 3*(foe level - own), 4, 20), no damage 3, heal 12, forcing a retreat +20 (leader +50).
Growth has no luck in it: each stat starts at 50, gains its growth % per level, and every full 100 is +1.

## Camp
After each won chapter the company has 2 actions, or 3 if the chapter's bonus was earned: won by its `reward_rounds` with at most `reward_retreats` heroes forced out, which is none unless the chapter says otherwise. The camp is saved after every action.
- **Rest:** heals every bruise at once.
- **Train:** one hero gains 40 XP, or 60 if below the company's highest level. Once per hero per camp, and never while bruised.
- **Talk:** two heroes share a scene and gain 10 bond points. Each scene plays once; one per pair per camp.

Many retreats make Rest the obvious first action, which is their real price: one less Train or Talk.
A chapter's `level` and `bonds` are minimums for heroes who arrive with less.

**Save file:** `Saved/SaveGames/Campaign.json`. It stores the difficulty, and levels rather than stats, so changing `Units.json` also changes old saves. Damaged files are refused whole, with the previous save as a fallback. A new game keeps the old file as `.old`. Version 1 saves, from before there was a difficulty, load as Steady.

**Settings file:** `Saved/Settings.json`: battle speed, window, volumes and lessons, the same for every campaign. Anything damaged goes back to its default.

## Arts
Each hero has one art. It works once in a battle, is not an action, and needs no luck. A rewind gives it back. `art` in `Units.json` holds its `kind`, `amount`, `range` and words.

| Hero | Art | What it does |
|---|---|---|
| Kanae | Founder's Call | Kanae and heroes within 2 tiles deal 2 more damage this turn. |
| Gorou | Kindly Stand Behind Me | Gorou and allies beside them take 4 less damage from each blow until your next turn. |
| Nagi | Undertow | Pushes a foe beside Nagi 2 tiles straight back. |
| Itsuki | Held Breath | Itsuki's next attack this turn cannot miss and deals 3 more damage. |
| Fumi | Circle of Light | Fumi and allies within 2 tiles recover 8 HP. |
| Haruka | Second Wind | After moving, Haruka may move again. |
| Rokuta | Hook and Line | A foe within 3 tiles cannot walk in its next phase. |
| Sumire | Noted Grudge | Sumire's next attack this turn cannot miss and deals 4 more damage. |
| Yosai | What Has Two Bells and No Mouth | Foes within 3 tiles stop to think about it, and cannot walk in their next phase. |
| Sayo | Drink It All | An ally within 3 tiles, or Sayo, gets all their HP back and can walk again. |
| Tamotsu | Let Us Be Reasonable | A foe within 3 tiles with half its HP or less, and who is not a captain, goes home. |
| Mitsue | This Way, Please | A foe within 4 tiles walks over to stand beside Mitsue. |
| Haruki | Ask Them to Wait | The next Toll comes 2 rounds later. |
| Shizue | Once More, From the Left | A hero within 3 tiles who has already acted may move and act again. |
| Gendo | The Evidence Is Clear | A foe within 4 tiles takes 3 more damage from each blow until its next turn. |
| Rensei | My Place, I Think | Changes places with an ally within 3 tiles, and takes 4 less damage from each blow until your next turn. |
| Natsuko | Out of the Ring | Throws a foe beside Natsuko 3 tiles straight back. |
| Hatsu | Mind the Door | Hatsu and allies within 2 tiles take 3 less damage from each blow until your next turn. |
| Orie | Four Hundred Names | Orie and allies within 3 tiles recover 6 HP. |
| Kanbei | Hold This Line | Kanbei and heroes within 3 tiles deal 2 more damage this turn. |
| Jinpachi | Worst Case | A foe within 3 tiles cannot walk in its next phase. |
| Suzu | Never Stop | After moving, Suzu may move again. |
| Tsuzura | Misfiled Order | A foe within 4 tiles cannot walk in its next phase. |

**Captains** have one too, in the same fields, but have to announce it. As their turn ends, once they are hurt or a hero is within 5 tiles, they ready it: the banner, the board and their card all say so. It comes as their next turn begins, before any other foe moves, so there is one turn to spread out, step back or force them out. If nobody would feel it, it waits. Only foes marked `leader` do this.

| Captain | Art | What it does |
|---|---|---|
| Warden | Nobody Passes | They and foes within 2 tiles take 3 less damage until their next turn |
| Outrider | One More Pass | Foes within 3 tiles deal 2 more damage in that turn |
| Reeve | By Order | The same |
| Ishigane Captain | The Ridge Stands | They and foes within 3 tiles take 4 less damage until their next turn |
| Shiomi Captain | Slack Water | One hero within 4 tiles cannot walk in your next turn |
| Kurehana Captain | The Last Word | Their next attack cannot miss and deals 4 more damage |
| Chancellor Uzen | Struck From the Record | As Slack Water |

- Kinds: `rally`, `brace`, `keen`, `swift`, `mend`, `pin`, `shove`. A shove stops at the first blocked tile, and is refused if there is no room at all.
- Foes have none. The two simulated players do not use them either, so every balance number is for a company that never does: arts make each chapter somewhat easier than those numbers say.

## Help for new players
- **Lessons:** one short tip at a time in chapters 1 and 2 and at the first camp, each when it is of use. They can be turned off in Settings.
- **Danger:** marks every tile a foe could strike in its next phase. Foes under orders to hold count only from where they stand.
- **End turn** asks once if heroes could still act. **Leave battle**, in Settings, asks once too; the battle is lost, the campaign is not.
- A new bond rank is announced when it happens.

## Side roads
Battles that may be fought from camp, or left alone. `sides` in `Campaign.json` names each one's file, the chapter it opens after, and why one might go. Each has a small company of its own, chosen for the story, and one idea that no chapter has. They are harder than the chapters around them.

- Winning one makes another evening at camp, on top of what was left of this one, up to 6 actions. Losing costs nothing, and one can go back to camp instead of trying again.
- They close when the story ends.

| Side road | After | Who | Idea |
|---|---|---|---|
| The Fare Box | 2 | Rokuta, Nagi, Haruka, Itsuki | Fetch something from an island before the ford floods |
| The Quiet Ones | 6 | Haruki, Jinpachi, Gorou, Haruka, Nagi | Light four grave lanterns that grave robbers stand on, and meet Haruki |
| Late for the Funeral | 7 | Yosai, Gorou, Sumire, Jinpachi, Suzu | Bring a monk to his own funeral past three assassins, and meet Yosai |
| Tea With the Enemy | 7 | Shizue, Hatsu, Fumi, Rokuta, Suzu | Hold an island teahouse until a board game is over, and meet Shizue |
| Nobody Leaves | 5 | Gendo, Kanae, Sumire, Gorou, Nagi | Search three places for clues, then catch the thief, and meet Gendo |
| The Third Night | 6 | Rensei, Itsuki, Jinpachi, Haruka | Guard a palanquin nobody has looked into, and meet Rensei |
| A Bowl of Noodles | 3 | Natsuko, Sumire, Nagi | Fight in a wrestling ring with a moat, and meet Natsuko |
| What the River Took | 2 | Sayo, Nagi, Rokuta, Gorou, Itsuki | Find three medicine chests in a marsh, and meet Sayo |
| The Wedding Gifts | 3 | Tamotsu, Kanae, Nagi, Haruka, Sumire | Bring two of three carts to a wedding, and meet Tamotsu |
| A Full House | 4 | Mitsue, Sumire, Itsuki, Rokuta, Hatsu | Take a book out of a theatre whose whole audience is armed, and meet Mitsue |
| A Very Good Soup | 4 | Hatsu, Gorou, Fumi, Rokuta, Itsuki | Guard three pots from every side at once, the hungry dead included |
| Two Liars | 7 | Tsuzura, Sumire, Suzu, Jinpachi, Nagi, Hatsu | Split up over two bridges and catch both in the same moment |
| Carry the Ember | 5 | Jinpachi, Kanae, Gorou, Sumire, Haruka | Bring one fragile person through narrow streets |
| An Empty Room | 8 | Kanae, Orie | Two against a room |

## Scrolls
Five old scrolls, each about a way of fighting. The idea comes from Miyamoto Musashi's Book of Five Rings, and the words are ours. Winning the battle whose file names a `scroll` finds it. At camp each can be handed to one hero, for no action, and every hero carries one at most. A scroll is a technique, never a stat.

| Scroll | Found in | Whoever carries it |
|---|---|---|
| Earth | A Very Good Soup | takes 3 less damage from each blow while they have not moved this round |
| Water | The Fare Box | never has the stance edge against them |
| Fire | Carry the Ember | deals 3 more damage with each blow when attacking someone unhurt |
| Wind | Two Liars | is never struck twice by one foe, and every foe's card says whom it is after (`FBattle::Intent`) |
| Void | An Empty Room | once in a battle, acts again after forcing someone out |

## Leaving a battle
The whole battle, its luck included, is written to `Battle.sav` beside the campaign's save after every action and every foe's turn, with the states that could still be rewound. Coming back is therefore no second chance: the same choices give the same results. The file belongs to one campaign save and one version of its format (`BattleVersion` in `BattleSave.cpp`). If it does not fit or is damaged, the chapter simply starts again. A move that can still be undone does not count as made.

## Difficulty
Chosen at New game and kept for the whole campaign. The strengths come from simulated players: see [PLAYTEST.md](PLAYTEST.md). Chapters are written and balanced for Steady. Heroes and allies are the same on every difficulty.

| | Foes | Rewinds per battle |
|---|---|---|
| Gentle | 80% max HP, -15 hit | 5 |
| Steady | as written | 3 |
| Harsh | 2 to 5 levels higher | 1 |
| Merciless | 5 to 7 levels higher | 1 |

Harsh uses levels because flat health and hit were uneven: they hurt most in chapter 1 and hardly at all later. Each chapter sets its own with `harsh_levels`, from 0 to 9 (2 if left out), and `merciless_levels`, from `harsh_levels` to 15 (5 if left out). Neither touches the other difficulties. If the company is further on than the chapter expects, because of side roads, foes gain that lead as well: all of it on Merciless and half of it on Harsh. The risen dead gain the same levels. The test `Chapters.OnEveryDifficulty` holds every chapter in `Campaign.json` to the order Gentle, Steady, Harsh, and to being winnable on Harsh by careful play. It also checks that Merciless is harder than Harsh; that it can be won is for the squirrels to show.

**Joining:** a hero in a chapter's `heroes` is in the company from then on. One who did not fight there can still join when it is won, through `joins`:

    "joins": [ { "unit": "kanbei", "level": 8 } ]

## Part two: The Dry Spring
Maps 25 to 34: chapters 11 to 15 and side roads 15 to 19. It begins in the first spring after the new bell was poured, and works whatever the metals, bonds and recruits were.

- **The question:** the names are back. Who pays for them?
- **The opponent:** Sode, headwoman of the Low Fields. The dam that drowned the Naruko stair also watered her people's rice, and chapter 8 drained it. Planting is days away. Nobody answered her letters. She is right about the water and wrong about the bell.
- **The cracked bell** was never melted. It has hung silent in the foundry yard since the new one was poured. Water listens to it, so Sode takes it. There are no Tolls in this part until she hangs it up, in chapter 13.
- **The turn:** the company stops her runners, and finds that they carried pleas for help, addressed to Kanae.
- **The end:** Orie herself chooses to close the gates as far as the third step, for one planting, while the old Long Ditch is dug out. Open at the end: a boundary stone says that the water was lent, and not by whom.
- Nobody dies, no Traveler is needed, and nothing here touches Yosai's riddle.

| Map | Title | What is new in it |
|---|---|---|
| Chapter 11 | Read It Again | protect Uzen, whom you fought, while he finishes reading the names to angry farmers |
| Side 15, after 11 | Thin Ice | a frozen tarn, where a shove beats a blow |
| Side 16, after 11 | Scarecrow Towers | the ground to hold is the watchtowers |
| Chapter 12 | The Runners | couriers in a reed marsh, who cannot be shot from afar |
| Side 17, after 12 | Off the Beat | two drum bands; Chota the drummer may join |
| Chapter 13 | Her Side of the Water | lead out the villagers you came to fight, when their hired swords turn on them; Kiyo the ditch-keeper joins |
| Side 18, after 13 | The Frozen Stair | a stair of ice |
| Chapter 14 | The Long Ditch | hold the sluice stones while the old bell changes the ground |
| Side 19, after 14 | Seed Rice | two porters on two ice roads, under towers |
| Chapter 15 | One Season | hold the gates, then make her listen; the price is chosen afterwards |

**Kiyo** trusts a spade and a count of days, never a promise. Her art lets water in: a dry tile nearby becomes shallows for 3 rounds. **Chota** is very loyal and always half a beat late. His art puts a foe off the beat: no trait, and 2 less damage, until its next phase is over.

## Part three: The Loan
Maps 35 to 44: chapters 16 to 20 and side roads 20 to 24. From late summer to the first snow, over the ridge.

- **The question:** what did the borrower promise, and can it still be paid?
- **How it starts:** the Long Ditch is dug, and then the water over the ridge stops. Without it the gates cannot open again, so Orie stays at the stair, saying the names that are still under. She is away for the whole part. Kanae goes over the ridge to ask.
- **The opponent:** Tokuji, the Reckoner of the High Pans. Every family there holds its water as a written loan. Naruko's side of it was work on the upper channel each autumn, and nobody has come for ninety years. He is honest, reads every term aloud, and is afraid of one thing: if the largest debtor is let off, no loan holds, and the strong houses take the wells.
- **The turn** (chapter 18): the company opens his gates by force, and sees the town's cistern run dry on the same board. Kanae has done again what she did at the dam. In chapter 19 they carry it back.
- **The end:** Kanae signs as surety, sixty pairs of hands come over the ridge, and the water runs. The next page of the ledger is headed Shiomi.
- **The country:** a high, dry basin under snow peaks: white salt pans, red rock, hard short shadows at noon and a long blue dusk. Poles with dyed cloth stand everywhere and stream the way the next wind will blow.
- The cracked bell hangs silent at the foundry again. There are no bell Tolls here, only weather. Nobody dies, no Traveler is needed, and nothing touches Yosai's riddle.

New rules, each used by at least two maps:

| What | Rule | Answer |
|---|---|---|
| Salt crust | firm until somebody walks off it, then it is shallows | plan the way back |
| Scree | move 2, and whoever stands on it cannot strike back | fight from firm rock |
| Roped (`rope`) | half damage while next to another roped foe | shove or draw them apart, strike them off the beat, or use rituals |
| Water-bearer (`pour`) | friends next to them heal 6 as their turn begins | force them out first |
| Watcher (`watch`) | once a round, strikes the first hero who stops in reach | send the sturdiest first, or stay out of reach |
| `haul` | end a move on a well to take a jar, and on a marked place to pour it out; whoever carries walks 1 less, and drops it when forced out | share the carrying |
| Long Wind | announced like a Toll, with its direction: everyone without a wall, rock or house on the windward side is moved 1 tile | stand in the lee |

| Map | Title | What is new in it |
|---|---|---|
| Chapter 16 | The Notch | the wind moves both sides; Kiyo must reach the marker stone |
| Side 20, after 16 | Salt Harvest | pans that can be crossed only once; Mosuke the plank carrier may join |
| Side 21, after 16 | The Tally Window | four Watchers, so the order of moves is the puzzle |
| Chapter 17 | Share Day | your own fighters are the water carts |
| Side 22, after 17 | Weathervanes | each vane taken turns the next wind; Hiwa the vane-keeper may join |
| Chapter 18 | The Sill | every gate won visibly empties the town's cistern |
| Side 23, after 18 | Before Sunrise | lead mules over breaking salt at night |
| Chapter 19 | Put It Back | each jar poured raises the water and closes the ground behind you |
| Side 24, after 19 | No Footing | scree almost everywhere, so hardly anybody can strike back |
| Chapter 20 | First Snow | pay, then hold out while the gate is drawn |

**Mosuke** is never in a hurry, because he has seen where it goes. His art lays a plank: one tile of crust, water or gap becomes firm bridge for the rest of the battle. **Hiwa** agrees with everyone, and then points the other way. Her art turns the next wind round. Both are optional, like Chota.

## Ending
The `ending` in `Campaign.json` plays when the chapter named in `after` is won, and again whenever that finished save is continued. It changes nothing in the save. `parts` in the same file holds scenes of the same form that close a part of the story; after those the company is back at camp. When part two is in, the pouring of the bell becomes the close of part one, and the epilogues and the lines for pairs stay with the ending. The new bell sounds once, after the first line of the closing scene.
- **Metals:** a house gives its metal if one of its heroes has a bond of rank 2 or more with a hero of another house. Kanae's bronze is always there. It is worked out from the saved bonds.
- **Epilogues:** one line for each hero in the company.

## The Toll
Takes effect at the start of the player phase in rounds 3, 6, 9 and so on.
1. **Rising Tide:** marked tiles go one step wetter for 3 rounds.
2. **Grave Fog:** for 3 rounds, attacks from range 2+ have -25 hit.
3. **Restless Rising:** Unrested climb from marked graves and attack either side. A chapter's optional `unrested_level` sets their level; it is 1 when left out.
4. **Turning:** every unit's stance changes to the one that beat it.
5. **Deep Ring:** this round, MOV -2 (minimum 2), and units that have not moved have +3 DEF.

## Goals
The optional `goal` object in a chapter file says how it is won. Without one, every enemy leader must be forced out.

| `type` | Fields | Won when | Lost when |
|---|---|---|---|
| `defeat_leader` | `need` | that many enemy leaders are out | |
| `escort` | `units`, `tiles`, `need` | that many of the named allies have reached a tile | too few are left to do it |
| `reach` | `unit`, `tiles` | that hero ends a move on a tile | that hero retreats |
| `survive` | `rounds` | that round's enemy phase is over | |
| `protect` | `units`, `need`, `rounds` | the same, with that many of the named allies standing | too few are left standing |
| `beacons` | `tiles`, `need`, `rounds` | that many beacons are lit | that round's enemy phase is over first |
| `take_and_escape` | `item`, `name`, `tiles` | the hero with the item ends a move on a tile | |
| `seize` | `tiles`, `drains` | every gate is open | |
| `defeat_together` | `within` | every enemy leader is out at once | |
| `intercept` | `units` (foes), `tiles` (ways out), `need` | enough couriers are forced out | too many get away |
| `hold_ground` | `tiles`, `rounds`, `need` | a hero stands on `need` of the tiles at the end of that many rounds, not always in a row | |
| `stages` | `stages` | the last of its goals is met | the current one is lost |

    "goal": { "type": "escort", "units": ["porter"], "tiles": [[11,2],[11,1]], "need": 1 }

- `need` is optional and means all when left out. Every goal is also lost when no hero is left. An enemy leader is required only by `defeat_leader`; in any other chapter, forcing one out wins nothing by itself.
- **Allies** go in an `allies` array, with the same fields as `heroes`. A key in `units` covers every ally with that key. They fight back but never start a fight; `"unarmed": true` in `Units.json` replaces the weapon for those who cannot.
- **How allies move:** the player does not command them. When the turn ends, each escorted ally walks toward the nearest free goal tile, the closest one first, but only if a hero is within 3 tiles. Staying away holds it back. On a goal tile it is safe and leaves the field, which frees the tile. All other allies hold their place.
- **Beacons:** any hero who ends a move on one lights it, and can still act. Nothing puts it out. `rounds` is optional here; without it there is no limit.
- **Items:** any hero who ends a move on the item takes it. Every foe then charges, and goes for the holder first. A holder who retreats drops it on the spot for another hero to take; foes cannot.
- **Gates:** any hero who ends a move on one opens it for good, and can still act. `drains` is optional: one list of water tiles for each gate, which get one step drier when it opens.
- **Together:** the first captain out starts a count. If the others are not out by the end of `within` rounds, that one included, those who left come back to their posts with half their HP. It is a setback, not a loss. Forcing a returned captain out again earns no bonus XP.
- **Stages** are goals met in order, each with an `objective` in words, and from the second on an `intro` to be read as it begins. Only `defeat_leader`, `defeat_together`, `seize` and `survive` can come later. Rounds always count from the start of the battle. A foe with `"stage": 2` is not on the board until that stage begins, and acts from the next enemy phase.
- **Late foes:** a foe with a `round` comes as that round begins. The goal line says when the next ones come. `hold_ground` is also won when nobody is left to contest it and nobody is still to come, so give such a map late foes, or hunting beats holding.
- **Hard foes** have a `trait` in Units.json. `shield` takes half the damage from afar, `duel` strikes first when attacked from the next tile, and `drum` gives friends within 2 tiles 2 more damage. Each has an answer, and the forecast and the foe's panel show it.
- **Metals:** a stage may name houses in `metals`. As it begins, each house that gives its metal, by the same rule as in the ending, heals every hero 3 HP. If all of them do, the cracked bell tolls no more.
- An ally with 0 move, such as a shrine lantern, never moves, carries or is carried.
- Allies retreat like anyone else. They earn no XP or bonds, never join the company, and do not count for the bonus or as a hero left standing.
- `survive` and `protect` always end in their last round, so `reward_rounds` is `rounds` when left out and may not be less.
- Enemies value a unit the goal names at +200, and Charge marches on the nearest such unit it can get to before any other. Auto-battle attacks what it can reach; otherwise heroes walk to the goal, walk ahead of the escorted, stay by the protected, or stand fast. Nobody stops where it would leave the hero the goal names with nowhere to go.
- Bad data is refused with a reason: unknown types, missing or unused fields, blocked tiles, tiles nobody named can get to, or more needed than there are.
- `Chapters/Test/Escort.json` is a small example. It is used by the tests and the scripted play-through, not the campaign.

## Enemy behaviour (no randomness)
- **Charge** always advances. **Zone** waits until a hero comes within MOV + range of its group, or one of them is hurt, then charges for good. **Guard(r)** fights within r tiles of its post. **Hold** stays where it is.
- A wound turns Hold into Charge, and Guard too unless the foe is Steadfast. From round 15 (`PatienceRound`) every foe charges, so no battle can end in a standoff. The banner says so. From then on shrines no longer heal them.
- Order: units that can force a retreat, then ranged, then the rest, then by id.
- Each unit scores every tile, target and stance: E - C/2 + T - W*X + L, where E is expected damage dealt x100, C expected damage taken x100, T = 100*terrain defence + 5*avoid, X is how many other heroes threaten that tile, and W and L come from its temper. +40*hit if the attack can force a retreat, +200 against a unit the goal names.
- **Tempers** (`temper` in `Units.json`) are shown when you look at a foe, so they can be used against it. Only the Cunning and the Drilled choose a stance. The others keep the one they stand in.

| Temper | Who | Danger W | Liking L |
|---|---|---|---|
| Cunning | every enemy leader, all captains, Uzen | 150 | +200 for healers and Kanae |
| Steadfast | levies, wardens, Ishigane guards, the Unrested | 80 | -90 for each step to the target: the nearest |
| Bold | outriders, wreckers, skirmishers | 0 | +350 for whoever has no friend within 2 tiles |
| Wary | archers, all other bows, smoke-bearers | 220 | +300 for whoever cannot strike back |
| Drilled | reeves, Shiomi spears | 80 | up to +500, the more the target is hurt |

- With no target, it takes the cheapest path toward a unit the goal names, or else the nearest hero or ally.

## Campaign
| Ch | Story | Objective | Joins |
|---|---|---|---|
| 1 | Raiders blame Kanae at the foundry road | Defeat the captain | the first six |
| 2 | A ferry under attack | Escort boats | Rokuta, Shiomi harpooner: haggles over everything |
| 3 | An envoy ambushed | Reach the exit | Sumire, Kurehana twin-blade: polite, keeps grudges |
| 4 | The dead rise at the mine | Survive 9 rounds | Hatsu, Ishigane shieldbearer: blunt, motherly |
| 5 | The lantern shrine besieged | Protect 3 lanterns | Jinpachi, Tomoshibi ward-caster: cheerful pessimist |
| 6 | A beacon race on the plains | Light 3 beacons | Suzu, Nobori horse archer: reckless, sincere |
| 7 | Theft of Uzen's registry | Take it and escape | Tsuzura, unhoused scout: trusts paper over people |
| 8 | A flooded bell tower | Seize two gates, then defeat the captain of the scrapers on the bed of the lake | Orie, Naruko chime-blade: remembers every name |
| 9 | The houses clash at the ford | Force 3 captains out close together | Kanbei Roku, Ishigane captain: proud, ashamed |
| 10 | Recasting the bell | Hold the foundry, then defeat Uzen | bonds add each house's metal |

## Look
Painted wooden figures on a diorama board: simple turned shapes, one strong colour per house, a banner on each back. Enemy archers break the rule so they can be told from levies at a distance: pale cloth, a hood, a bow as tall as they are, and a quiver instead of the banner.

- **Surfaces** are four materials of our own, computed in the shader with no textures: paint with a little grain, water with moving ripples, lamplight that glows, and soft rounded tile marks. `SkinOf` in `BattleStage.cpp` decides by colour what shines and what glows.
- **The scene** is a lacquered tray with a gilt lip on a dark plank table, seen through a long lens, so the far edges go soft. Leaves drift past, blows throw sparks, steps raise dust.
- **The camera** comes down and in on whoever is speaking, who turns to face it, and leans in a little when blows are struck. Not during auto-battle.
- **Decoration** keeps to the corners of a tile, clear of figures, and never says anything about the rules.

- **Blows** stop the board for 0.05 to 0.2 seconds, longer for a critical hit or one that forces a retreat.
- **Retreat:** the charm rings and the figure rocks back, a comrade comes over, then it hops off the field.
- **The Toll:** the cracked bell swings in over the marked tiles, the light dims, and a ring runs across the board and lifts each figure as it passes. Grave Fog and Deep Ring tint the light while they last.
- **Marked tiles** glow and carry a violet flag. When all of a group are out of view, an arrow at the edge of the screen points to them, and T goes there. Orange arrows do the same for goal tiles, unlit beacons, the item and the exits, and G goes there.

## Sound
Everything is computed when the game starts, from decaying sines, filtered noise and plucked-string loops. No recordings and no downloads. Tunes are written by a random walk over a five-note scale with a fixed seed.

- **Music:** a slow piece for the title and story, a warm one for camp, after a win and through the ending, a drummed one for battle. Each loops without a seam and steps back while the bell rings.
- **The great bell** is the one sound allowed to be loud. The bell cast in the ending has the same pitch and voices without the wavering or the rattle. Rewind plays a higher one backward.
- **Levels:** the loudest effect and any piece of music together stay below full scale. Several effects at once can still add up past it.

## Research behind this
Reviewers of tactics games without permanent loss say it welcomes newcomers but can lower tension ([RPGFan](https://rpgfan.com/review/triangle-strategy), [Destructoid](https://www.destructoid.com/review-triangle-strategy/)). Temporary wounds are a middle ground ([Game Developer](https://gamedeveloper.com/design/encouraging-the-player-to-have-a-deep-bench-darkest-dungeon)), and setbacks that persist discourage reloading ([Game Developer](https://www.gamedeveloper.com/design/gameplay-setbacks-as-a-tool-for-creating-impactful-moments)). Period material: [bell, conch and drum signals](https://en.wikipedia.org/wiki/Military_communication_in_feudal_Japan), [sea lords' toll barriers](https://en.wikipedia.org/wiki/Murakami_clan), [lanterns that guide spirits home](https://www.nippon.com/en/articles/-/16752). These came from search summaries, not full reads.
