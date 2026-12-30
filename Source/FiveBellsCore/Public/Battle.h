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
		FGrid Grid;
		TArray<FUnit> Units;
		TArray<FBond> Bonds;
		TArray<FTollEvent> Tolls;
		FUnit UnrestedTemplate;
		FRandomStream Random;
		int32 Round = 1;
		ETeam Phase = ETeam::Player; // Player or Enemy; the Unrested act in the enemy phase
		int32 RewardRounds = 0;
		EOutcome Outcome = EOutcome::Ongoing;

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

		// Commands. Each returns false and changes nothing if it is not allowed.
		bool MoveUnit(int32 Id, FIntPoint Goal, TArray<FBattleEvent>& Out);
		bool Attack(int32 Id, int32 Target, EStance Stance, TArray<FBattleEvent>& Out);
		bool Heal(int32 Id, int32 Target, TArray<FBattleEvent>& Out);
		bool Wait(int32 Id);
		/** Auto-battle: the next ready hero takes its strongest attack, or walks at the enemy leader. False when no hero is ready. */
		bool StepAutoPlay(TArray<FBattleEvent>& Out);
		/** Ends the player phase and starts the enemy phase. */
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
		void GainBond(int32 A, int32 B, int32 Points);
		void Strike(FUnit& From, FUnit& To, const FStrikeLine& L, TArray<FBattleEvent>& Out);
		void Retreat(FUnit& U, TArray<FBattleEvent>& Out);
		void GainXP(FUnit& U, int32 Amount, TArray<FBattleEvent>& Out);
		void BeginPhase(ETeam Team, TArray<FBattleEvent>& Out);
		void EndPhaseFor(ETeam Team);
		void ApplyToll(const FTollEvent& Toll, TArray<FBattleEvent>& Out);
		void CheckOutcome(TArray<FBattleEvent>& Out);

		// Enemy decisions
		void UpdateModes();
		FPlan BestPlan(const FUnit& U, const TArray<TArray<bool>>& Threat) const;
		FIntPoint ApproachTile(const FUnit& U) const;
		TArray<bool> ThreatOf(const FUnit& U) const;
	};
}
