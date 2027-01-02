#include "BattleSave.h"

#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#include <type_traits>

namespace FiveBells
{
	namespace
	{
		// Raise this whenever a field below is added, removed or changes its meaning. Older files are then left aside.
		constexpr int32 BattleVersion = 8;
		constexpr uint32 Magic = 0x35524E47;
		constexpr int32 HeaderSize = 12;
		constexpr int32 TooMany = 4096; // of anything in one battle

		/** Reads or writes one plain value: a number, a flag, an enum or a tile. */
		template <typename T>
		void Plain(FArchive& Ar, T& Value)
		{
			static_assert(std::is_trivially_copyable_v<T>);
			Ar.Serialize(&Value, sizeof(T));
		}

		template <typename T, typename F>
		void Each(FArchive& Ar, TArray<T>& Items, F&& Item)
		{
			int32 Num = Items.Num();
			Ar << Num;
			if (Ar.IsLoading())
			{
				if (Num < 0 || Num > TooMany || Ar.IsError())
				{
					Ar.SetError();
					return;
				}
				Items.Reset();
				Items.SetNum(Num);
			}
			for (T& X : Items)
			{
				Item(X);
			}
		}

		void Stats(FArchive& Ar, FStats& S)
		{
			for (int32 I = 0; I < FStats::Num; ++I)
			{
				Ar << S[I];
			}
		}

		void Unit(FArchive& Ar, FUnit& U)
		{
			FString Key = U.Key.ToString();
			Ar << U.Id << Key << U.Name << U.Short << U.Role << U.House;
			U.Key = FName(*Key);
			Plain(Ar, U.Team);
			Plain(Ar, U.Stance);
			Stats(Ar, U.Stats);
			Stats(Ar, U.Growth);
			Stats(Ar, U.GrowthAcc);
			Ar << U.Weapon.Name << U.Weapon.Might << U.Weapon.Hit << U.Weapon.Crit << U.Weapon.MinRange << U.Weapon.MaxRange;
			Plain(Ar, U.Weapon.bRitual);
			Plain(Ar, U.Weapon.bHeals);
			Ar << U.Art.Name << U.Art.Text << U.Art.Amount << U.Art.Range;
			Plain(Ar, U.Art.Kind);
			Plain(Ar, U.Pos);
			Ar << U.Move << U.HP << U.Level << U.XP << U.ArriveStage << U.ArriveRound << U.ResolvePhases << U.Braced << U.Keen << U.Group << U.GuardRadius << U.ChargeRound;
			for (bool* Flag : { &U.bMounted, &U.bWader, &U.bLeader, &U.bRetreated, &U.bBruised, &U.bTraveler, &U.bAlly, &U.bInGoal, &U.bArrived, &U.bWaiting, &U.bReturned,
				&U.bMoved, &U.bActed, &U.bCarrying, &U.bCarryNext, &U.bArtUsed, &U.bArtReady, &U.bScrollUsed, &U.bPinned, &U.bOffbeat })
			{
				Plain(Ar, *Flag);
			}
			Plain(Ar, U.Scroll);
			Plain(Ar, U.Temper);
			Plain(Ar, U.Trait);
			Plain(Ar, U.Mode);
			Plain(Ar, U.Post);
		}

		void Goal(FArchive& Ar, FGoal& G)
		{
			const auto Tile = [&Ar](FIntPoint& P) { Plain(Ar, P); };
			Plain(Ar, G.Type);
			Ar << G.Need << G.Rounds << G.ItemName << G.Within << G.Objective;
			Each(Ar, G.Tiles, Tile);
			Each(Ar, G.Drains, [&](TArray<FIntPoint>& Drain) { Each(Ar, Drain, Tile); });
			Each(Ar, G.Clues, [&Ar](FString& Clue) { Ar << Clue; });
			Each(Ar, G.Metals, [&Ar](FString& House) { Ar << House; });
		}

		void Save(FArchive& Ar, FBattleSave& S)
		{
			Ar << S.Chapter << S.RewindsLeft << S.StageShown;
			S.Battle.Serialize(Ar);
			Each(Ar, S.History, [&Ar](FBattle& B) { B.Serialize(Ar); });
		}

		uint32 MarkOf(const FCampaign& Campaign)
		{
			return FCrc::StrCrc32(*CampaignToJson(Campaign));
		}

		/** Enough sense for the rules to run on. */
		bool IsSound(const FBattle& B)
		{
			if (B.Grid.Width < 1 || B.Grid.Height < 1 || B.Grid.Tiles.Num() != B.Grid.Width * B.Grid.Height || B.Units.Num() < 1)
			{
				return false;
			}
			for (int32 I = 0; I < B.Units.Num(); ++I)
			{
				if (B.Units[I].Id != I || (B.Units[I].IsActive() && !B.Grid.Contains(B.Units[I].Pos)))
				{
					return false;
				}
			}
			return B.Holder == INDEX_NONE || B.Units.IsValidIndex(B.Holder);
		}
	}

	void FBattle::Serialize(FArchive& Ar)
	{
		// A new field in one of these must be added here and in the functions above, and BattleVersion raised.
		static_assert(sizeof(FBattle) == 688 && sizeof(FUnit) == 352 && sizeof(FGoal) == 120 && sizeof(FBond) == 16 && sizeof(FTollEvent) == 24 && sizeof(FFlood) == 12);

		const auto Tile = [&Ar](FIntPoint& P) { Plain(Ar, P); };
		Ar << Grid.Width << Grid.Height;
		Each(Ar, Grid.Tiles, [&Ar](ETerrain& T) { Plain(Ar, T); });
		FiveBells::Goal(Ar, Goal);
		Each(Ar, Later, [&Ar](FGoal& G) { FiveBells::Goal(Ar, G); });
		Each(Ar, Units, [&Ar](FUnit& U) { Unit(Ar, U); });
		Unit(Ar, UnrestedTemplate);
		Each(Ar, Bonds, [&Ar](FBond& B) { Ar << B.A << B.B << B.Points << B.GainedThisBattle; });
		Each(Ar, Tolls, [&](FTollEvent& T)
		{
			Ar << T.Round;
			Plain(Ar, T.Effect);
			Each(Ar, T.Tiles, Tile);
		});
		Plain(Ar, Random);
		Ar << Round << RewardRounds << RewardRetreats << HarshLevels << MercilessLevels << Stage << FirstOut << Held << Holder << FogUntil << DeepRingRound;
		Plain(Ar, Prize);
		Plain(Ar, Phase);
		Plain(Ar, Outcome);
		Plain(Ar, ItemAt);
		Each(Ar, Lit, Tile);
		Each(Ar, Floods, [&Ar](FFlood& F)
		{
			Ar << F.LastRound << F.Tile;
			Plain(Ar, F.Was);
		});
	}

	TArray<uint8> BattleToBytes(const FBattleSave& Save, const FCampaign& Campaign)
	{
		TArray<uint8> Body;
		FMemoryWriter Writer(Body);
		uint32 Mark = MarkOf(Campaign);
		Writer << Mark;
		FBattleSave Copy = Save;
		FiveBells::Save(Writer, Copy);

		TArray<uint8> Bytes;
		FMemoryWriter Head(Bytes);
		uint32 First = Magic;
		int32 Version = BattleVersion;
		uint32 Crc = FCrc::MemCrc32(Body.GetData(), Body.Num());
		Head << First << Version << Crc;
		check(Bytes.Num() == HeaderSize);
		Bytes.Append(Body);
		return Bytes;
	}

	bool BattleFromBytes(const TArray<uint8>& Bytes, const FCampaign& Campaign, FBattleSave& Out)
	{
		if (Bytes.Num() <= HeaderSize)
		{
			return false;
		}
		FMemoryReader Reader(Bytes);
		uint32 First = 0;
		int32 Version = 0;
		uint32 Crc = 0;
		Reader << First << Version << Crc;
		if (First != Magic || Version != BattleVersion || Crc != FCrc::MemCrc32(Bytes.GetData() + HeaderSize, Bytes.Num() - HeaderSize))
		{
			return false;
		}
		uint32 Mark = 0;
		Reader << Mark;
		FBattleSave Read;
		if (Mark != MarkOf(Campaign))
		{
			return false;
		}
		Save(Reader, Read);
		if (Reader.IsError() || !Reader.AtEnd() || !IsSound(Read.Battle) || Read.History.ContainsByPredicate([](const FBattle& B) { return !IsSound(B); }))
		{
			return false;
		}
		Out = MoveTemp(Read);
		return true;
	}

	bool WriteBattle(const FString& Path, const FBattleSave& Save, const FCampaign& Campaign)
	{
		const FString Temp = Path + TEXT(".tmp");
		return FFileHelper::SaveArrayToFile(BattleToBytes(Save, Campaign), *Temp) && IFileManager::Get().Move(*Path, *Temp);
	}

	bool ReadBattle(const FString& Path, const FCampaign& Campaign, FBattleSave& Out)
	{
		TArray<uint8> Bytes;
		return IFileManager::Get().FileExists(*Path) && FFileHelper::LoadFileToArray(Bytes, *Path) && BattleFromBytes(Bytes, Campaign, Out);
	}

	void ForgetBattle(const FString& Path)
	{
		for (const TCHAR* Suffix : { TEXT(""), TEXT(".tmp") })
		{
			IFileManager::Get().Delete(*(Path + Suffix), false, false, true);
		}
	}
}
