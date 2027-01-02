# Playtest by squirrels

Whether a battle is too hard is a matter of taste. How often five different players win it is not. So five simulated players, the squirrels, play the whole campaign and write everything down.

```powershell
Scripts\Build.ps1
Scripts\Squirrels.ps1 -Runs 50                 # everyone, every difficulty: about 4 minutes
Scripts\Squirrels.ps1 -Runs 40 -Sweep 6 -From 2  # Harsh with foes 2 to 7 levels stronger, to find what a chapter needs
```

They run one after another and are not part of `Check.ps1`.

## Who plays

| Squirrel | Skill | How it plays |
|---|---|---|
| Acorn | beginner | Misjudges a lot, ignores danger and stances, forgets heroes, never rewinds, camps at random |
| Scamper | hasty | Misjudges some, a little careful, uses arts on a whim |
| Forager | average | Knows the rules, slips now and then, camps sensibly, sometimes rewinds |
| Hoarder | careful | Makes no slips, minds every danger, uses every rewind |
| Old Grey | expert | As Hoarder, and plays six versions of each turn through the enemy's answer before choosing |

Since January 2027 the last three also press on once they outnumber the foes three to one.

A lost chapter is tried up to six times. After that it counts as giving up, and the company moves on so that later chapters are measured too.

## What they write down

In `Saved\Squirrels`, one set of CSV files for each squirrel:

- `battles`: result, rounds, retreats, bonus, rewinds, arts, average level.
- `blows`: every strike, miss, answer and art, with both stances and the damage.
- `foes`: every foe's turn: orders, health, what it did, how many heroes it could have reached, whom it chose, what that gave and cost.
- `falls`: every hero forced out: by whom, where, and how many foes and friends were near.

Turns that were rewound are kept and marked `undone`.

## 30 December 2026

### Before: 750 campaigns
- Nobody but Acorn ever felt the difficulty. Everyone else won 97 to 100% of chapters at the first try, even on Harsh.
- All foes thought alike. 97% of their hits came from the winning stance, so the player's own choice of stance hardly mattered in the enemy phase.
- Foes with orders to hold stood still when wounded.

### Changed
- Foes have **tempers**: see "Enemy behaviour" in [DESIGN.md](DESIGN.md). Hits from the winning stance fell from 97% to 63%, so a well chosen stance now protects.
- The wounded no longer stand and wait.
- Strong foes showed a flaw: with few heroes left and a captain who never leaves his post, up to 1 battle in 10 of chapter 1 froze. From round 15 all foes now advance.
- **Harsh** was set anew for each chapter, and **Merciless** added, from a sweep of foes 2 to 7 levels stronger. In chapter 2, with foes 6 levels up, a careful but untrained company lost its boats by round 3 in every battle, so that chapter stays at 5.

### After: 1,000 campaigns
Chapters won at the first try:

| | Gentle | Steady | Harsh | Merciless |
|---|---|---|---|---|
| Acorn | 100% | 87% (74% before) | 41% | 8% |
| Scamper | 100% | 100% | 97% | 62% |
| Forager | 100% | 100% | 98% | 67% |
| Hoarder | 100% | 100% | 99% | 69% |
| Old Grey | 100% | 100% | 100% | 94% |

Old Grey never gave up on a chapter on Merciless. Forager gave up on 4 of 500, Hoarder on 11, Scamper on 15 and Acorn on 382.

### Worth a look next
- There is still a wide gap between Harsh and Merciless.
- Careful is hardly better than average on Merciless. What helps there is thinking ahead.
- Haruka is forced out most often, Kanbei least, though Kanbei also fights least. Reeves force out more heroes than any other foe.
- Guards still let a hero in reach go in a quarter of their turns, because their orders keep them near their post.

## 1 January 2027: even battles

Another 1,000 campaigns, after two changes to the game and one to the squirrels.

- **Peaks.** Merciless now adds 6 levels instead of 7 in chapters 3, 4 and 5, and 5 instead of 6 in chapter 6. Hoarder's first tries in chapter 3 went from 28% to 90%.
- **Chapter 10 dragged,** up to round 61. Uzen healed on a shrine faster than the last heroes could hurt him, so foes who have lost patience no longer rest there.
- **It still dragged,** and the log showed why: five or more heroes circled one old man for 40 rounds, each afraid to go first. That was the squirrels' fault, not the game's. They now press when they far outnumber what is left. No battle has passed round 28 since, except for one by Acorn.

Chapters won at the first try. Gentle and Steady are as before.

| | Harsh | Merciless | Gave up on Merciless |
|---|---|---|---|
| Acorn | 41% | 9% | 362 of 500 |
| Scamper | 97% | 68% | 9 |
| Forager | 99% | 75% | 2 |
| Hoarder | 99% | 82% | 0 |
| Old Grey | 100% | 94% | 0 |

Careful play now pays on Merciless, and thinking ahead still pays more.

Worth a look next: chapter 4 on Merciless is steep for Scamper (28%), and chapter 7 is the hardest for Old Grey (80%).

## 1 January 2027: captains with arts

1,000 more campaigns. Captains used their art in half to nearly all of their battles. The squirrels do not read the announcement, so people can do better than this. Chapters won at the first try, before and after:

| | Steady | Harsh | Merciless |
|---|---|---|---|
| Acorn | 87% > 85% | 41% > 42% | 9% > 8% |
| Scamper | 100% | 97% | 68% > 60% |
| Forager | 100% | 99% | 75% > 72% |
| Hoarder | 100% | 99% > 98% | 82% > 78% |
| Old Grey | 100% | 100% | 94% > 92% |

A few points on Merciless and hardly anything elsewhere, so no level was changed. The longest battle was 25 rounds.

## 1 January 2027: side roads and a longer chapter 8

600 campaigns that took every side road. Won at the first try:

| | The Fare Box | A Very Good Soup | Two Liars |
|---|---|---|---|
| Steady, Acorn | 7% | 63% | 10% |
| Steady, Scamper | 63% | 100% | 87% |
| Steady, Forager | 93% | 100% | 100% |
| Merciless, Hoarder | 50% | 87% | 70% |
| Merciless, Old Grey | 67% | 97% | 97% |

Going pays: with the experience and the extra evenings, Hoarder wins 70 to 100% of the chapters after them on Merciless at the first try. Chapter 8 was then won every time, so Merciless adds 6 levels there instead of 4. That last change has not been played by the squirrels.

## 1 January 2027: scrolls

600 campaigns down every side road, with the scrolls handed out. They help, and do not take over: on Merciless, Hoarder wins 83 to 100% of chapters 4 to 10 at the first try, Scamper 60 to 100%. Carry the Ember and An Empty Room are won by Forager and better nearly every time below Merciless. A company that takes no side road has neither the scrolls nor the extra evenings, and the chapters are balanced for that one.

## 1 January 2027: kinder side roads

Beginners ran into a wall on the first side road they met, so The Fare Box and Two Liars were eased, and the camp now says how strong the foes on a side road are. Won by Acorn on Steady at the first try: The Fare Box 7% > 57%, Two Liars 10% > 60%. One guard in The Fare Box was made stronger again after that count. Harsh and Merciless add more levels there instead. Chapter 8 with 6 more levels on Merciless has now been played: Forager and better win it 90 to 100% of the time, with the help of the side roads.

## 1 January 2027: Natsuko

600 campaigns in which she was met and came along. Her side road, won at the first try on Steady: Acorn 60%, everyone else 97 to 100%. On Merciless 7 to 67%. With side roads, scrolls and a Traveler, the later chapters are won nearly every time even on Merciless by everyone but Acorn. That is the reward for going, but if more Travelers and maps add to it, Merciless will need to grow with the company.

## 1 January 2027: Rensei

600 campaigns with Rensei's side road, The Third Night. Won at the first try: Steady 97 to 100%, Harsh 87 to 100%, Merciless 27 to 77%. It stands or falls with the palanquin. Small changes matter: with 2 more health for it and foes one level lower, everyone but Acorn won nearly always on Merciless.

## 1 January 2027: Gendo

600 campaigns with Gendo's side road, Nobody Leaves. Won at the first try: Steady 100%, Harsh 93 to 100%, Merciless 100% for everyone but Acorn, who won 40%. Without the experience and scrolls of a campaign it is much harder: careful play won 4 of 20 on Merciless. So the company that takes every side road is what makes late Merciless easy.

## 1 January 2027: Shizue

600 campaigns with Shizue's side road, Tea With the Enemy. Won at the first try: Steady 100%, Harsh 100%, Merciless 83 to 100% for everyone but Acorn, who won 23%. It costs more than it looks: careful play sees two or three heroes carried off on Steady and Harsh.

## 1 January 2027: Haruki

600 campaigns with Haruki's side road, The Quiet Ones. The first version, on a smaller map, was won in two rounds by running to the lanterns. Now diggers stand on them. Won at the first try: Steady 100%, Harsh 80 to 100%, Merciless 60% for Acorn and 100% for everyone else. Without a campaign behind them, careful play won 13 of 20 on Harsh and 2 of 20 on Merciless.

## 1 January 2027: Mitsue

600 campaigns with Mitsue's side road, A Full House. Won at the first try: Steady and Harsh 100%, Merciless 57% for Acorn and 90 to 100% for everyone else. Nobody gets away clean: careful play sees about three heroes carried off on Steady.

## 1 January 2027: Tamotsu

600 campaigns with Tamotsu's side road, The Wedding Gifts. Won at the first try: Steady 100%, Harsh 60 to 100%, Merciless 60 to 100%. Hoarder, who waits behind the line, does worst on Harsh: the carts do not wait.

## 1 January 2027: Sayo

600 campaigns with Sayo's side road, What the River Took. Won at the first try: Steady 97 to 100%, Harsh 57 to 100%, Merciless 3 to 70%. She is a second healer from Chapter 3 on, and Natsuko's side road became easier for it: Acorn now wins that 83% on Steady, up from 60%.

## 1 January 2027: Yosai

600 campaigns with Yosai's side road, Late for the Funeral. Won at the first try: Steady 83 to 100%, Harsh 67 to 97%, Merciless 50 to 87%. The battle is lost if Yosai is carried off, and foes who strike from afar find him first, so two of them were made weaker.

## 2 January 2027: two kinds of graphics

Milliseconds a frame on the owner's computer, at 1600 by 900, in the scripted play-through. Full: 4.7 to 6.9. Light: 2.6 to 4.0. Nobody has tried it on a weaker computer yet.

These are simulations. They say who wins, not whether it is fun.
