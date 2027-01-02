#pragma once

#include "BattleGrid.h"
#include "BattleTypes.h"
#include "Math/RandomStream.h"

namespace FiveBells
{
	/**
	 * The whole state of one battle, and the only code allowed to change it.
	 * It is a plain value: copy it to save, assign it back to rewind. The random stream is part of the
	 * state, so repeating the same commands from the same copy gives the same results.
	 */
	struct FIVEBELLSCORE_API FBattle
	{
		/** An escorted ally sets off only with a hero this near. */
		static constexpr int32 CompanyRange = 3;
		/** What each house's metal gives every hero when the bell is poured. */
		static constexpr int32 MetalHeal = 3;

		FGrid Grid;
		FGoal Goal;
		TArray<FGoal> Later; // the stages still to come; the battle is won with the last
		TArray<FUnit> Units;
		TArray<FUnit> Reserve; // Travelers who could come along, until FCampaign::Prepare has chosen. Not part of a saved battle
		TArray<FBond> Bonds;
		TArray<FTollEvent> Tolls;
		FUnit UnrestedTemplate;
		FRandomStream Random;
		int32 Round = 1;
		ETeam Phase = ETeam::Player; // Player or Enemy; the Unrested act in the enemy phase
		int32 RewardRounds = 0;
		int32 RewardRetreats = 0; // heroes who may be forced out without losing the bonus
		/** From this round on every foe charges, whatever its orders, so no battle can end in a standoff. */
		static constexpr int32 DrumRange = 2;
		static constexpr int32 DrumDamage = 2;
		static constexpr int32 OffbeatDamage = 2;
		static constexpr int32 PatienceRound = 15;
		/** Whether this foe will stay where it stands: it holds, and neither the time nor a wound has moved it. */
		bool IsRooted(const FUnit& U) const;

		EScroll Prize = EScroll::None; // found by whoever wins this battle
		int32 HarshLevels = 2; // how many levels Harsh adds to this chapter's foes
		int32 MercilessLevels = 5; // and Merciless
		EOutcome Outcome = EOutcome::Ongoing;
		int32 Stage = 1;
		int32 Held = 0;              // HoldGround: rounds held so far
		int32 FirstOut = 0;          // DefeatTogether: the round the count began, or 0
		TArray<FIntPoint> Lit;       // beacons lit or gates opened so far; nothing undoes them
		int32 Holder = INDEX_NONE;   // the hero with the goal's item
		FIntPoint ItemAt = FIntPoint(-1, -1); // where the item lies while nobody holds it

		/** Puts a Traveler from the reserve on a free tile near the company. False if there is none of that name or no room. */
		bool BringAlong(FName Key);
		/** Reads or writes the whole state. In BattleSave.cpp. */
		void Serialize(FArchive& Ar);

		// Queries
		const FUnit* UnitAt(FIntPoint P) const;
		int32 MoveOf(const FUnit& U) const;
		FReach ReachOf(int32 Id) const;
		/** The unit can end its move here. */
		bool CanStop(int32 Id, const FReach& Reach, FIntPoint P) const;
		bool CanAct(int32 Id) const;
		int32 HealAmount(int32 Id) const;
		int32 BondRank(int32 A, int32 B) const;
		/** Exactly what Attack would use if Attacker struck from From. Draws no random numbers. */
		FForecast Forecast(int32 Attacker, FIntPoint From, int32 Target, EStance Stance) const;
		const FTollEvent* NextToll() const;
		bool IsFoggy() const { return Round <= FogUntil; }
		bool IsDeepRing() const { return Round == DeepRingRound; }
		bool EarnedReward() const;
		/** How many of the goal's units are needed, with "all" worked out. */
		int32 GoalNeed() const;
		/** Couriers forced out so far. */
		int32 Stopped() const;
		/** Places of the goal that a hero stands on now. */
		int32 TilesHeld() const;
		/** What a fall into cold water costs. */
		static int32 SplashDamage(const FUnit& U) { return (U.Stats.MaxHP + 1) / 2; }
		bool IsCourier(const FUnit& U) const;
		/** The round in which more foes come, or 0. They are announced, like everything else. */
		int32 NextArrival() const;
		/** Where the goal stands, in words for the player. */
		FString GoalProgress() const;
		FString GoalCount() const;
		/** What to point out on the board for this goal, as it stands now. */
		TArray<FGoalMark> GoalMarks() const;
		/** Which of these houses give metal: Kanae's own, and any with a hero bound to another house. */
		TArray<FString> MetalsGiven(const TArray<FString>& Houses) const;

		/** The hero has an art left, or the captain has announced theirs, and it would do something now. */
		bool CanUseArt(int32 Id) const;
		/** Foes the art could be used on. Empty for arts that need no target. */
		TArray<int32> ArtTargets(int32 Id) const;
		/** Whom this foe would attack if its turn came now, or INDEX_NONE. Foes do not roll dice over this, so it is exact until somebody moves. */
		int32 Intent(int32 Foe) const;
		/** By tile: a foe could strike here in its next phase. Foes under orders to hold only count from where they stand. */
		TArray<bool> DangerZone() const;

		// Commands. Each returns false and changes nothing if it is not allowed.
		bool MoveUnit(int32 Id, FIntPoint Goal, TArray<FBattleEvent>& Out);
		bool Attack(int32 Id, int32 Target, EStance Stance, TArray<FBattleEvent>& Out);
		bool Heal(int32 Id, int32 Target, TArray<FBattleEvent>& Out);
		bool Wait(int32 Id);
		/** Uses the hero's signature art. It is not an action: the hero may still move and act. Target matters only for some. */
		bool UseArt(int32 Id, int32 Target, TArray<FBattleEvent>& Out);
		/** Auto-battle: the next ready hero takes its strongest attack, or walks where the goal needs it. False when no hero is ready. */
		bool StepAutoPlay(TArray<FBattleEvent>& Out);
		/** Allies take their steps, then the enemy phase starts, unless a step won the battle. */
		bool EndPlayerPhase(TArray<FBattleEvent>& Out);
		/** Runs one enemy activation. Returns false once the enemy phase is over and the next round has begun. */
		bool StepEnemyPhase(TArray<FBattleEvent>& Out);

	private:
		struct FPlan
		{
			bool bValid = false;
			bool bLethal = false;
			int32 Score = 0;
			FIntPoint Tile = FIntPoint::ZeroValue;
			int32 Target = INDEX_NONE;
			EStance Stance = EStance::Stone;
		};

		struct FFlood
		{
			int32 LastRound = 0;
			int32 Tile = 0;
			ETerrain Was = ETerrain::Plain;
		};

		int32 FogUntil = 0;
		int32 DeepRingRound = 0;
		TArray<FFlood> Floods;

		FStrikeLine Line(const FUnit& From, FIntPoint FromPos, const FUnit& To, FIntPoint ToPos, int32 Edge) const;
		int32 BestBondRank(const FUnit& U, FIntPoint At) const;
		void GainBond(int32 A, int32 B, int32 Points, TArray<FBattleEvent>& Out);
		void Strike(FUnit& From, FUnit& To, const FStrikeLine& L, TArray<FBattleEvent>& Out);
		void Retreat(FUnit& U, TArray<FBattleEvent>& Out);
		void GainXP(FUnit& U, int32 Amount, TArray<FBattleEvent>& Out);
		void BeginPhase(ETeam Team, TArray<FBattleEvent>& Out);
		void EndPhaseFor(ETeam Team);
		void ApplyToll(const FTollEvent& Toll, TArray<FBattleEvent>& Out);
		/** bHeld: the enemy phase of this round is over. */
		void CheckOutcome(TArray<FBattleEvent>& Out, bool bHeld = false);
		void Walk(FUnit& U, const FReach& Reach, FIntPoint To, TArray<FBattleEvent>& Out);
		/** A hero ending a move lights a beacon or picks up the item there. */
		void UseTile(FUnit& U, TArray<FBattleEvent>& Out);
		void StepAllies(TArray<FBattleEvent>& Out);

		/** Where a shove would send a foe, tile by tile. Empty if something is right behind it. */
		/** Where a lured foe would stand: the free tile beside From that is nearest to it. Its own tile if there is none. */
		FIntPoint LureTile(const FUnit& From, const FUnit& Foe) const;
		TArray<FIntPoint> ShovePath(const FUnit& From, const FUnit& Foe) const;
		/** The way someone goes who is pushed: this many steps, and on from ice until something stops them. bSplash if that is deep water. */
		TArray<FIntPoint> SlidePath(const FUnit& Who, FIntPoint From, FIntPoint Way, int32 Steps, bool& bSplash) const;
		/** Pushes them that way. They climb out of the water again, but it costs half of their health. */
		void Slide(int32 Id, FIntPoint Way, int32 Steps, TArray<FBattleEvent>& Out);

		// In BattleGoals.cpp
		/** Puts a tile under water for three rounds: dry ground becomes shallows, and shallows deep. */
		bool FloodTile(FIntPoint P);
		/** The dry tiles that letting the water in around here would reach. */
		TArray<FIntPoint> FloodedBy(FIntPoint Middle) const;
		void OpenGate(FIntPoint Gate, TArray<FBattleEvent>& Out);
		/** A courier's whole turn: on toward the way out, and a blow at whoever they end up beside. */
		void RunCourier(int32 Id, TArray<FBattleEvent>& Out);
		/** Captains who were forced out too long before the others come back, hurt. */
		void BringBack(TArray<FBattleEvent>& Out);
		/** Swaps in the next stage's goal and lets in the foes who come with it. */
		void NextStage(TArray<FBattleEvent>& Out);
		void Enter(FUnit& U, bool bBack, TArray<FBattleEvent>& Out);
		/** Lets in everyone whose stage and round have come. */
		void LetIn(TArray<FBattleEvent>& Out);
		/** The nearest tile someone can stand on, or INDEX_NONE. Ties go to the lowest tile index. */
		int32 FreeTileNear(FIntPoint P) const;

		// Captains' arts, in BattleArts.cpp
		/** As a captain's turn begins: uses the art they announced last round, if there is any use in it now. */
		void UseReadyArt(int32 Id, TArray<FBattleEvent>& Out);
		/** As a captain's turn ends: announces their art once they are hurt or a hero has come near. */
		void ReadyArt(int32 Id, TArray<FBattleEvent>& Out);

		// Enemy decisions
		void UpdateModes();
		FPlan BestPlan(const FUnit& U, const TArray<TArray<bool>>& Threat) const;
		FIntPoint ApproachTile(const FUnit& U) const;
		/** The last tile of the path that the unit can stop on this turn. */
		FIntPoint Along(const FUnit& U, const TArray<FIntPoint>& Path) const;
		/** This turn's part of the cheapest way to a wanted tile. Heads for a blocked one if none is open. OutCost is INDEX_NONE if there is no way at all. */
		FIntPoint StepToward(const FUnit& U, TFunctionRef<bool(FIntPoint)> Wanted, int32& OutCost) const;
		/** Goal tiles are kept clear for whoever has to reach them. */
		bool MustKeepClear(const FUnit& U, FIntPoint P) const;
		/** Where auto-battle sends a hero who has nobody to attack. */
		FIntPoint AutoStep(const FUnit& Hero) const;
		/** Step, or a tile near it if standing there would leave the hero the goal names with nowhere to go. */
		FIntPoint LeaveRoom(const FUnit& Hero, FIntPoint Step) const;
		TArray<bool> ThreatOf(const FUnit& U) const;
	};

	/** Houses with a hero who shares a bond of rank 2 or more with a hero of another house. Bonds index into Company. */
	FIVEBELLSCORE_API TArray<FString> HousesBound(const TArray<FUnit>& Company, const TArray<FBond>& Bonds);
}
