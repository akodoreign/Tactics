#include "Guide.h"

#include "Battle.h"
#include "Campaign.h"

namespace FiveBells
{
	TArray<FGuidePage> GuidePages()
	{
		TArray<FGuidePage> Out;
		Out.Add({ TEXT("A turn"), {
			{ TEXT("Your turn"), TEXT("Each hero may walk once and act once: strike, heal or wait. When all have acted, the foes have their turn, and then a new round begins.") },
			{ TEXT("Striking"), TEXT("Before you strike, you see what would happen: damage, the chance to hit, and the chance of a critical hit, which does half as much damage again. Whoever is struck strikes back, if their weapon reaches. Someone whose speed is higher by 4 strikes twice.") },
			{ TEXT("Nobody dies"), TEXT("At 0 HP a hero's charm rings, and they are carried off. They are back for the next battle, bruised until the company rests.") },
			{ TEXT("Taking back"), TEXT("A move can be undone until the hero acts. Rewind takes back a whole action, a few times in each battle. Afterwards luck falls the same way, so try something else.") },
			{ TEXT("Patience"), FString::Printf(TEXT("From round %d on, every foe attacks, and the ground no longer heals them."), FBattle::PatienceRound) } } });
		Out.Add({ TEXT("Stances"), {
			{ TEXT("The circle"), TEXT("Stone beats Wind, Wind beats Tide, and Tide beats Stone. Whoever has the better stance does 2 more damage and hits 10 more often. The other does less, and hits less.") },
			{ TEXT("Choosing"), TEXT("You choose a stance each time you strike. The hero keeps it until their next strike, so it also decides how well they are hit back in the foes' turn.") },
			{ TEXT("Reading"), TEXT("The letter beside each health bar is the stance: S, W or T.") } } });
		FGuidePage Ground{ TEXT("The ground"), {} }, Odd{ TEXT("Odd ground"), {} };
		for (const ETerrain T : { ETerrain::Forest, ETerrain::Hill, ETerrain::Shallows, ETerrain::Shrine, ETerrain::Road, ETerrain::Grave, ETerrain::Reeds, ETerrain::Ice, ETerrain::Tower })
		{
			const FTerrainInfo& Info = TerrainInfo(T);
			FString How = Info.MountedCost > 0 ? FString::Printf(TEXT("Costs %d to walk, %d to ride."), Info.FootCost, Info.MountedCost) : FString::Printf(TEXT("Costs %d to climb. Horses stay below."), Info.FootCost);
			How += Info.Avoid > 0 ? FString::Printf(TEXT(" Foes hit %d less often."), Info.Avoid) : Info.Avoid < 0 ? FString::Printf(TEXT(" Foes hit %d more often."), -Info.Avoid) : FString();
			How += Info.Guard > 0 ? FString::Printf(TEXT(" Blows do %d less damage."), Info.Guard) : FString();
			How += Info.Heal > 0 ? FString::Printf(TEXT(" Heals %d at the start of a turn."), Info.Heal) : FString();
			How += T == ETerrain::Shallows ? TEXT(" Boat people wade through as if it were a road.") : T == ETerrain::Grave ? TEXT(" The dead may climb out of it.") : TerrainNote(T);
			(*TerrainNote(T) ? Odd : Ground).Entries.Add({ Info.Name, How });
		}
		Ground.Entries.Add({ TEXT("Walls and deep water"), TEXT("Nobody gets through. Everything above is also shown when you point at a tile.") });
		Out.Add(Ground);
		Out.Add(Odd);
		FGuidePage Tolls{ TEXT("The Tolls"), { { TEXT("The cracked bell"), TEXT("It tolls every few rounds and changes the field for both sides. What comes next, and when, is always shown at the top right, and the tiles it will touch are marked.") } } };
		for (const EToll T : { EToll::RisingTide, EToll::GraveFog, EToll::RestlessRising, EToll::Turning, EToll::DeepRing })
		{
			Tolls.Entries.Add({ TollName(T), TollText(T) });
		}
		Out.Add(Tolls);
		Out.Add({ TEXT("Bonds and arts"), {
			{ TEXT("Bonds"), TEXT("Two heroes grow closer by fighting side by side, healing each other, and talking at camp. Each rank gives 3 to hitting and dodging while they stand next to each other, and from rank 2 one more damage.") },
			{ TEXT("Resolve"), TEXT("When a hero is carried off, close friends of rank 2 or more do 2 more damage until the end of their next turn.") },
			{ TEXT("Arts"), TEXT("Every hero has one special move. It works once in each battle and does not use up their turn. Pinned means that somebody cannot walk, braced that they take less damage, and exposed that they take more.") },
			{ TEXT("Captains"), TEXT("Enemy captains have arts as well, but must announce them one round ahead. That round is your chance to move away, or to force them out first.") } } });
		FGuidePage Foes{ TEXT("Foes"), { { TEXT("Tempers"), TEXT("Point at a foe to read its temper. It tells you whom they go for.") } } };
		for (const ETemper T : { ETemper::Cunning, ETemper::Steadfast, ETemper::Bold, ETemper::Wary, ETemper::Drilled })
		{
			Foes.Entries.Add({ TemperName(T), TemperText(T) });
		}
		Foes.Entries.Add({ TEXT("Waiting foes"), TEXT("Some hold their place until you come near, or until a certain round. Show danger marks every tile that they could strike next.") });
		Out.Add(Foes);
		FGuidePage Riddles{ TEXT("Hard foes"), {} };
		for (const ETrait T : { ETrait::Shield, ETrait::Duel, ETrait::Drum })
		{
			Riddles.Entries.Add({ TraitName(T), TraitText(T) });
		}
		Out.Add(Riddles);
		FGuidePage Camp{ TEXT("Camp"), {
			{ TEXT("Actions"), TEXT("After each battle you have a few. Rest heals all bruises at once, training helps one hero, and a talk brings two closer. Winning quickly and without retreats earns one more.") },
			{ TEXT("Side roads"), TEXT("Battles you may fight or leave alone. They cost no action, and some lead to a scroll or to a new companion.") },
			{ TEXT("Travelers"), TEXT("Companions met on side roads. One of them at a time may come along to the next chapter. Choose on the Travel page.") } } };
		for (const EScroll S : { EScroll::Earth, EScroll::Water, EScroll::Fire, EScroll::Wind, EScroll::Void })
		{
			Camp.Entries.Add({ ScrollName(S), ScrollText(S) });
		}
		Out.Add(Camp);
		FGuidePage Hard{ TEXT("Difficulty"), {} };
		for (int32 I = 0; I < static_cast<int32>(EDifficulty::Num); ++I)
		{
			const FDifficultyInfo& Info = DifficultyInfo(static_cast<EDifficulty>(I));
			Hard.Entries.Add({ Info.Name, FString::Printf(TEXT("%s Rewinds in each battle: %d."), Info.Text, Info.Rewinds) });
		}
		Out.Add(Hard);
		Out.Add({ TEXT("Credits"), {
			{ FString::Printf(TEXT("Five Rings: War of the Bells, version %s"), GameVersion), TEXT("A game by akodoreign. Written, drawn and composed with Claude, by formulas: no picture, model or sound in it was recorded or bought.") },
			{ TEXT("Hair"), TEXT("The hair in the close-ups moves by akodoreign's own formula.") },
			{ TEXT("Faces"), TEXT("Made with formulas from akodoreign's Traveler tools, under the Apache License 2.0.") },
			{ TEXT("First players"), TEXT("Five squirrels, called Acorn, Scamper, Forager, Hoarder and Old Grey, who have played it many thousands of times and never once complained.") },
			{ TEXT("Engine and type"), TEXT("Made with Unreal Engine by Epic Games. The letters are Roboto, under the Apache License 2.0.") } } });
		return Out;
	}
}
