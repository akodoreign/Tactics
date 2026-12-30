# Design

## Pillars
1. **Defeat costs something, never someone.** Heroes retreat; the story moves on.
2. **Everything is readable.** Forecasts are exact, stances are visible, the Toll is announced.
3. **The bell is the clock.** The map does not stay the same for long.

## World
Five bells hold the dead by the names rung into them. Each house keeps one.

| House | Land and trade | On the field |
|---|---|---|
| Ishigane | mountain smiths | heavy guards |
| Shiomi | tidal coast, boats | spears, at home in shallows |
| Kurehana | dyers and envoys | duelists, archers |
| Tomoshibi | lantern-keepers | healers, ritualists |
| Nobori | open plains | riders |

A sixth, founding house, Naruko, had its names filed off the bells. Sayo's late father cracked a bell to force the realm to remember them. Chancellor Uzen, keeper of the registry, hides this and feeds the houses forged accusations.

**The law of the charm.** Every warrior carries a small brass charm. When it rings, comrades carry them off the field. Striking a retreating warrior is the one law nobody breaks. It is why the war has lasted so long.

## Retreat
- At 0 HP a unit leaves at once. Enemies follow the same law.
- **Carry:** the nearest ally within 3 tiles has -2 MOV on its next turn.
- **Resolve:** allies with bond rank 2+ get +2 damage until the end of their next turn.
- **After the battle:** a retreated hero keeps earned XP, misses the +20 survival XP, and is Bruised (max HP -max(2, HP/10), not stacking) until rested at camp.
- **Losing:** the battle is lost only if every hero retreats or the objective fails. The chapter can then be tried again; nothing from the lost attempt is kept, good or bad.
- **Rewind:** 3 per battle. The random seed is part of the saved state, so repeating the same action gives the same result.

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
| Deep water, wall | blocked | | |

XP: 100 per level. Damaging exchange clamp(10 + 3*(foe level - own), 4, 20), no damage 3, heal 12, forcing a retreat +20 (leader +50).
Growth has no luck in it: each stat starts at 50, gains its growth % per level, and every full 100 is +1.

## Camp
After each won chapter the company has 2 actions, or 3 if the chapter's bonus was earned. The camp is saved after every action.
- **Rest:** heals every bruise at once.
- **Train:** one hero gains 40 XP, or 60 if below the company's highest level. Once per hero per camp, and never while bruised.
- **Talk:** two heroes share a scene and gain 10 bond points. Each scene plays once; one per pair per camp.

Many retreats make Rest the obvious first action, which is their real price: one less Train or Talk.
A chapter's `level` and `bonds` are minimums for heroes who arrive with less.

**Save file:** `Saved/SaveGames/Campaign.json`. It stores levels, not stats, so changing `Units.json` also changes old saves. Damaged files are refused whole, with the previous save as a fallback. A new game keeps the old file as `.old`.

## The Toll
Takes effect at the start of the player phase in rounds 3, 6, 9 and so on.
1. **Rising Tide:** marked tiles go one step wetter for 3 rounds.
2. **Grave Fog:** for 3 rounds, attacks from range 2+ have -25 hit.
3. **Restless Rising:** Unrested climb from marked graves and attack either side.
4. **Turning:** every unit's stance changes to the one that beat it.
5. **Deep Ring:** this round, MOV -2 (minimum 2), and units that have not moved have +3 DEF.

## Enemy behaviour (no randomness)
- **Charge** always advances. **Zone** waits until a hero comes within MOV + range of its group, or one of them is hurt, then charges for good. **Guard(r)** fights within r tiles of its post. **Hold** never moves.
- Order: units that can force a retreat, then ranged, then the rest, then by id.
- Each unit scores every tile, target and stance: E - C/2 + T - 150*X, where E is expected damage dealt x100, C expected damage taken x100, T = 100*terrain defence + 5*avoid, and X is how many other heroes threaten that tile. +40*hit if the attack can force a retreat, +200 against healers and Sayo.
- With no target, it takes the cheapest path toward the nearest hero.

## Campaign
| Ch | Story | Objective | Joins |
|---|---|---|---|
| 1 | Raiders blame Sayo at the foundry road | Defeat the captain | the first six |
| 2 | A ferry under attack | Escort boats | Rokuta, Shiomi harpooner: haggles over everything |
| 3 | An envoy ambushed | Reach the exit | Sumire, Kurehana twin-blade: polite, keeps grudges |
| 4 | The dead rise at the mine | Survive 9 rounds | Hatsu, Ishigane shieldbearer: blunt, motherly |
| 5 | The lantern shrine besieged | Protect 3 lanterns | Jinpachi, Tomoshibi ward-caster: cheerful pessimist |
| 6 | A beacon race on the plains | Light 3 beacons | Suzu, Nobori horse archer: reckless, sincere |
| 7 | Theft of Uzen's registry | Take it and escape | Tsuzura, unhoused scout: trusts paper over people |
| 8 | A flooded bell tower | Seize two gates | Orie, Naruko chime-blade: remembers every name |
| 9 | The houses clash at the ford | Force 3 captains out close together | Kanbei Roku, Ishigane captain: proud, ashamed |
| 10 | Recasting the bell | Hold the foundry, then defeat Uzen | bonds add each house's metal |

## Look
Painted wooden figures on a diorama board: simple turned shapes, one strong colour per house, a banner on each back. Enemy archers break the rule so they can be told from levies at a distance: pale cloth, a hood, a bow as tall as they are, and a quiver instead of the banner.

- **Blows** stop the board for 0.05 to 0.2 seconds, longer for a critical hit or one that forces a retreat.
- **Retreat:** the charm rings and the figure rocks back, a comrade comes over, then it hops off the field.
- **The Toll:** the cracked bell swings in over the marked tiles, the light dims, and a ring runs across the board and lifts each figure as it passes. Grave Fog and Deep Ring tint the light while they last.
- **Marked tiles** glow and carry a violet flag. When all of a group are out of view, an arrow at the edge of the screen points to them, and T goes there.

## Sound
Everything is computed when the game starts, from decaying sines, filtered noise and plucked-string loops. No recordings and no downloads. Tunes are written by a random walk over a five-note scale with a fixed seed.

- **Music:** a slow piece for the title and story, a warm one for camp and after a win, a drummed one for battle. Each loops without a seam and steps back while the bell rings.
- **The great bell** is the one sound allowed to be loud. Rewind plays a higher one backward.
- **Levels:** the loudest effect and any piece of music together stay below full scale. Several effects at once can still add up past it.

## Research behind this
Reviewers of tactics games without permanent loss say it welcomes newcomers but can lower tension ([RPGFan](https://rpgfan.com/review/triangle-strategy), [Destructoid](https://www.destructoid.com/review-triangle-strategy/)). Temporary wounds are a middle ground ([Game Developer](https://gamedeveloper.com/design/encouraging-the-player-to-have-a-deep-bench-darkest-dungeon)), and setbacks that persist discourage reloading ([Game Developer](https://www.gamedeveloper.com/design/gameplay-setbacks-as-a-tool-for-creating-impactful-moments)). Period material: [bell, conch and drum signals](https://en.wikipedia.org/wiki/Military_communication_in_feudal_Japan), [sea lords' toll barriers](https://en.wikipedia.org/wiki/Murakami_clan), [lanterns that guide spirits home](https://www.nippon.com/en/articles/-/16752). These came from search summaries, not full reads.
