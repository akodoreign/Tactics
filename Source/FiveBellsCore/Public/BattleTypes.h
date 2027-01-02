#pragma once

#include "CoreMinimal.h"

/** Plain data for one battle. Nothing in this module knows about actors, rendering or UI. */
namespace FiveBells
{
	/** Stone beats Wind, Wind beats Tide, Tide beats Stone. */
	enum class EStance : uint8 { Stone, Wind, Tide };
	/** Unrested act in the enemy phase and are hostile to everyone else. */
	enum class ETeam : uint8 { Player, Enemy, Unrested };
	enum class ETerrain : uint8 { Plain, Road, Bridge, Forest, Hill, Shallows, Shrine, Grave, Wall, DeepWater, Reeds, Ice, Tower };
	enum class EMode : uint8 { Charge, Zone, Guard, Hold };
	enum class EToll : uint8 { RisingTide, GraveFog, RestlessRising, Turning, DeepRing };
	enum class EOutcome : uint8 { Ongoing, Victory, Defeat };
	enum class EGoal : uint8 { DefeatLeader, Escort, Reach, Survive, Protect, Beacons, TakeAndEscape, Seize, DefeatTogether, Intercept, HoldGround };

	struct FStats
	{
		int32 MaxHP = 1;
		int32 Power = 0;
		int32 Skill = 0;
		int32 Speed = 0;
		int32 Guard = 0;
		int32 Ward = 0; // guard against ritual attacks

		static constexpr int32 Num = 6;
		int32& operator[](int32 I) { return (&MaxHP)[I]; }
		int32 operator[](int32 I) const { return (&MaxHP)[I]; }
	};
	static_assert(sizeof(FStats) == FStats::Num * sizeof(int32), "FStats is indexed as an array");

	struct FWeapon
	{
		FString Name;
		int32 Might = 0;
		int32 Hit = 0;
		int32 Crit = 0;
		int32 MinRange = 1;
		int32 MaxRange = 1;
		bool bRitual = false;
		bool bHeals = false;

		bool Reaches(int32 Range) const { return Range >= MinRange && Range <= MaxRange; }
	};

	/** How a foe makes up its mind. Players are told, so that they can use it. */
	enum class ETemper : uint8
	{
		Cunning,   // reads stances, goes for healers and Kanae, minds its own safety
		Steadfast, // the nearest hero, always in its own stance; keeps its post even when hurt
		Bold,      // whoever stands alone, whatever the danger; always in its own stance
		Wary,      // whoever cannot strike back, from where few can reach it; always in its own stance
		Drilled    // reads stances, and joins in on whoever is already hurt
	};
	FIVEBELLSCORE_API const TCHAR* TemperName(ETemper Temper);
	FIVEBELLSCORE_API const TCHAR* TemperText(ETemper Temper);

	/** What makes some foes a riddle of their own. Each has an answer. */
	enum class ETrait : uint8
	{
		None,
		Shield, // half damage from afar: go close
		Duel,   // strikes first at whoever attacks from the next tile: use bows
		Drum    // friends within 2 tiles hit harder: silence it first
	};
	FIVEBELLSCORE_API const TCHAR* TraitName(ETrait Trait);
	FIVEBELLSCORE_API const TCHAR* TraitText(ETrait Trait);

	/** What a signature art does. */
	enum class EArt : uint8
	{
		None,
		Rally, // heroes nearby hit harder this turn
		Brace, // allies nearby are harder to hurt until their next turn
		Keen,  // this hero's next attack this turn cannot miss, and hits harder
		Swift, // this hero may move again
		Mend,  // allies nearby recover
		Pin,   // a foe cannot walk in its next phase
		Shove, // a foe beside this hero is pushed straight back
		Swap,  // changes places with a friend, and is braced
		Expose, // a foe takes more damage until its next phase
		Encore, // a friend who has acted may move and act again
		Hush, // the next Toll comes later
		Lure, // a foe comes to stand beside this hero
		Parley, // a tired foe, but no captain, goes home
		Cure, // a friend is made whole
		Riddle, // no foe nearby can walk in its next phase
		Flood, // the ground under a foe, and around it, becomes shallows for three rounds
		Offbeat // a foe loses its trait, and hits less hard, until its next phase is over
	};

	/** A scroll that teaches a way of fighting. Whoever carries it fights that way. */
	enum class EScroll : uint8
	{
		None,
		Earth, // harder to hurt while they have not moved this round
		Water, // nobody has the edge over their stance
		Fire,  // hits harder when striking someone who is unhurt
		Wind,  // nobody strikes them twice, and the company sees whom each foe is after
		Void,  // once in a battle, forcing someone out lets them act again
		Num
	};
	FIVEBELLSCORE_API const TCHAR* ScrollName(EScroll Scroll);
	FIVEBELLSCORE_API const TCHAR* ScrollText(EScroll Scroll);

	struct FIVEBELLSCORE_API FArt
	{
		FString Name;
		FString Text; // for the player
		EArt Kind = EArt::None;
		int32 Amount = 0;
		int32 Range = 0;

		bool NeedsTarget() const;
	};

	struct FUnit
	{
		int32 Id = INDEX_NONE; // also its index in FBattle::Units
		FName Key;             // data id, e.g. "sayo"
		FString Name;
		FString Short; // what friends say: the given name, or "short" in Units.json
		FString Role;
		FString House;
		ETeam Team = ETeam::Player;
		EStance Stance = EStance::Stone;
		FStats Stats;
		FStats Growth;    // percent per level
		FStats GrowthAcc; // carried remainder; starts at 50
		FWeapon Weapon;
		FArt Art;
		EScroll Scroll = EScroll::None;
		FIntPoint Pos = FIntPoint::ZeroValue;
		int32 Move = 5;
		int32 HP = 1;
		int32 Level = 1;
		int32 XP = 0;
		bool bMounted = false;
		bool bWader = false;  // shallows cost 1
		bool bLeader = false; // enemy captain, or the hero the enemy wants most
		bool bRetreated = false; // carried from the field; never dead
		bool bBruised = false;   // retreated in an earlier chapter and not rested since; max HP is lower
		bool bTraveler = false;  // an optional recruit, who comes along only if asked
		bool bAlly = false;      // a guest on the player's side: moves by itself, never joins the company
		bool bInGoal = false;    // named by the goal, so both sides care about it
		bool bArrived = false;   // escorted to safety and off the field
		int32 ArriveStage = 0;   // a foe who comes with this stage of the goal; 0 = there from the start
		int32 ArriveRound = 0;   // or as this round begins; 0 = not tied to one
		bool bWaiting = false;   // not come yet
		bool bReturned = false;  // a captain who was forced out and came back; worth no more XP for it

		// Turn state
		bool bMoved = false;
		bool bActed = false;
		bool bCarrying = false;    // -2 MOV this turn
		bool bCarryNext = false;   // becomes bCarrying when the unit's next phase starts
		int32 ResolvePhases = 0;   // +2 damage while above zero; counts down at the end of own phase

		// Arts
		bool bArtUsed = false;     // each art works once in a battle
		bool bArtReady = false;    // a captain has announced theirs; it comes as their next turn begins
		int32 Braced = 0;          // extra defence until the unit's next phase starts. Less than 0 = exposed
		int32 Keen = 0;            // extra damage for the next attack this phase, which cannot miss
		bool bScrollUsed = false;  // Void works once in a battle
		bool bPinned = false;      // cannot walk until the end of its next phase
		bool bOffbeat = false;     // no trait, and weaker blows, until the end of its next phase

		// Enemy behaviour
		ETemper Temper = ETemper::Cunning;
		ETrait Trait = ETrait::None;
		EMode Mode = EMode::Charge;
		int32 Group = 0;
		int32 GuardRadius = 0;
		int32 ChargeRound = 0; // 0 = never
		FIntPoint Post = FIntPoint::ZeroValue;

		bool Has(ETrait Which) const { return Trait == Which && !bOffbeat; }
		bool IsActive() const { return !bRetreated && !bArrived && !bWaiting; }
		/** One of the company, not a guest. */
		bool IsHero() const { return Team == ETeam::Player && !bAlly; }
		/** One level of growth. No luck involved: the remainder carries over to the next level. */
		FIVEBELLSCORE_API void LevelUp();
		bool IsHostileTo(const FUnit& Other) const { return Team != Other.Team; }
	};

	struct FTerrainInfo
	{
		const TCHAR* Name;
		int32 FootCost;    // 0 = impassable
		int32 MountedCost; // 0 = impassable
		int32 Avoid;
		int32 Guard;
		int32 Heal; // at the start of the unit's phase
	};

	inline int32 BondRankAt(int32 Points) { return Points >= 45 ? 3 : Points >= 25 ? 2 : Points >= 10 ? 1 : 0; }

	struct FBond
	{
		int32 A = INDEX_NONE;
		int32 B = INDEX_NONE;
		int32 Points = 0;
		int32 GainedThisBattle = 0;

		int32 Rank() const { return BondRankAt(Points); }
	};

	struct FTollEvent
	{
		int32 Round = 0;
		EToll Effect = EToll::GraveFog;
		TArray<FIntPoint> Tiles;
	};

	/** How the battle is won. A default goal is won by forcing every enemy leader out. */
	struct FGoal
	{
		EGoal Type = EGoal::DefeatLeader;
		int32 Need = 0;   // how many leaders, allies or beacons; 0 = all of them
		// Intercept: how many couriers to stop. HoldGround: how many tiles to stand on, and for how many rounds.
		int32 Rounds = 0; // Survive and Protect: held once this round's enemy phase is over. Beacons: lost by then; 0 = no limit
		TArray<FIntPoint> Tiles; // Escort and Reach, the ground to hold, the ways out of Intercept, the beacons, or where to take the item
		FString ItemName; // TakeAndEscape
		int32 Within = 0; // DefeatTogether: rounds from the first captain out to the last
		TArray<TArray<FIntPoint>> Drains; // Seize: by tile, what gets one step drier when that gate opens
		FString Objective; // in words, for one stage of several
		TArray<FString> Clues; // Seize: by tile, what is found there. Then these are places to search, not gates
		TArray<FString> Metals; // houses who may give metal as this stage begins

		bool CountsLeaders() const { return Type == EGoal::DefeatLeader || Type == EGoal::DefeatTogether; }
		/** Any hero who ends a move on a tile takes it for good. */
		bool TakesTiles() const { return Type == EGoal::Beacons || Type == EGoal::Seize; }
	};

	/** Something on the board the goal is about. */
	struct FGoalMark
	{
		FIntPoint Tile = FIntPoint::ZeroValue;
		FString Text;
		bool bDone = false;
	};

	enum class EEvent : uint8
	{
		Move, Splash, Strike, Miss, Retreat, Heal, XP, LevelUp, Stance, Toll, TilesChanged, Spawn, PhaseStart, Arrive, Beacon, ItemTaken, ItemDropped, Gate, Enter, Stage, Metals, BondRank, ArtReady, Art, Scroll, Victory, Defeat
	};

	/** What happened, in order, for the presentation layer to play back. */
	struct FBattleEvent
	{
		EEvent Type = EEvent::Move;
		int32 Unit = INDEX_NONE;
		int32 Target = INDEX_NONE;
		int32 Amount = 0;
		bool bCrit = false;
		ETeam Team = ETeam::Player;
		TArray<FIntPoint> Path;
		FString Text;
	};

	struct FStrikeLine
	{
		bool bCanStrike = false;
		int32 Hit = 0;
		int32 Damage = 0;
		int32 Crit = 0;
		int32 Strikes = 0;
	};

	struct FForecast
	{
		FStrikeLine Attacker;
		FStrikeLine Defender;
		int32 Edge = 0; // stance edge for the attacker: +1, 0 or -1
		bool bSlides = false;  // whoever is struck stands on ice: a hit sends them sliding
		bool bSplash = false;  // and into deep water
		bool bDefenderFirst = false; // a duellist is quicker than whoever steps up to them
	};

	FIVEBELLSCORE_API const FTerrainInfo& TerrainInfo(ETerrain Terrain);
	/** What the numbers of a terrain do not say, with a space in front, or nothing. */
	FIVEBELLSCORE_API const TCHAR* TerrainNote(ETerrain Terrain);
	FIVEBELLSCORE_API const TCHAR* StanceName(EStance Stance);
	FIVEBELLSCORE_API const TCHAR* TollName(EToll Toll);
	FIVEBELLSCORE_API const TCHAR* TollText(EToll Toll);
	/** +1 if A beats B, -1 if B beats A, 0 if they match. */
	FIVEBELLSCORE_API int32 StanceEdge(EStance A, EStance B);
	/** The stance that beats S. */
	FIVEBELLSCORE_API EStance StanceBeating(EStance S);

	inline int32 Distance(FIntPoint A, FIntPoint B) { return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y); }
}
