#pragma once

#include "Chapter.h"

namespace FiveBells
{
	/** A camp scene between two heroes. Each is seen once; a pair's scenes play in file order. */
	struct FTalk
	{
		FString A;
		FString B;
		TArray<FLine> Lines;
	};

	/** One house's part in the new bell. */
	struct FMetal
	{
		FString House;
		FString Given;
		FString Kept; // empty for the founder's own bronze, which is always there
	};

	/** What became of two people who grew close. */
	struct FTogether
	{
		FString A;
		FString B;
		FString Text;
	};

	struct FEnding
	{
		FString After; // the chapter that closes the story; empty while there is no ending
		FString Title;
		TArray<FLine> Lines; // the closing scene
		TArray<FMetal> Metals;
		TArray<FTogether> Together; // read only for pairs whose bond has reached rank 2
		TArray<FLine> Epilogues; // Who is a hero's key; read only for heroes in the company
		FString Last;
	};

	struct FEndingPage
	{
		FString Heading;
		TArray<FString> Lines;
	};

	/** A battle that can be fought from camp, or left alone. */
	struct FSideRoad
	{
		FString Chapter; // its file
		FString After;   // the chapter that must be won first
		FString Text;    // why one might go
	};

	/** Campaign.json: what the whole game is made of. */
	struct FCampaignData
	{
		TArray<FString> Chapters; // file names in playing order
		TArray<FSideRoad> Sides;
		TArray<FTalk> Talks;
		TArray<FEnding> Parts; // scenes that close a part of the story, after which it goes on from camp
		FEnding Ending;

		/** The part that this chapter closes, or null. */
		const FEnding* PartAfter(const FString& Chapter) const { return Parts.FindByPredicate([&Chapter](const FEnding& Part) { return Part.After == Chapter; }); }

		/** Every battle there is: the chapters in order, each followed by the side roads it opens. */
		FIVEBELLSCORE_API TArray<FString> Road() const;
	};

	/** What a hero keeps between chapters. Stats are not stored: growth has no luck, so the level gives them. */
	struct FHeroRecord
	{
		FString Key;
		int32 Level = 1;
		int32 XP = 0;
		bool bBruised = false;
		bool bTrained = false; // in this camp
		bool bTraveler = false;
	};

	/** A scroll the company has found, and who carries it: a hero's key, or nobody. */
	struct FScrollRecord
	{
		EScroll Kind = EScroll::None;
		FString Bearer;
	};

	struct FBondRecord
	{
		FString A;
		FString B;
		int32 Points = 0;
		int32 TalksSeen = 0;
		bool bTalked = false; // in this camp
	};

	/** Chosen at New game and kept for the whole campaign. Steady plays every chapter exactly as its file says. */
	enum class EDifficulty : uint8 { Gentle, Steady, Harsh, Merciless, Num };

	struct FDifficultyInfo
	{
		const TCHAR* Name;
		const TCHAR* Key;  // in save files
		const TCHAR* Text; // for the player
		// On Harsh and Merciless, foes also gain FBattle::HarshLevels or MercilessLevels levels.
		int32 FoeHealth;   // percent of max HP
		int32 FoeHit;      // added to weapon hit
		int32 Rewinds;     // per battle
	};
	FIVEBELLSCORE_API const FDifficultyInfo& DifficultyInfo(EDifficulty Difficulty);

	/** The player's progress, and the only code allowed to change it. This is what a save file holds. */
	struct FIVEBELLSCORE_API FCampaign
	{
		static constexpr int32 TalkPoints = 10;

		TArray<FString> Completed;
		TArray<FHeroRecord> Heroes;
		TArray<FBondRecord> Bonds;
		TArray<FScrollRecord> Scrolls;
		bool bCamping = false;
		int32 Actions = 0; // camp actions left
		EDifficulty Difficulty = EDifficulty::Steady;
		FString Companion; // the Traveler who comes along, or nobody
		FString Side; // the side road being fought; the camp waits meanwhile

		// Queries
		/** The side road being fought, or the first chapter not yet won, or empty when there is none. */
		FString NextChapter(const FCampaignData& Data) const;
		/** The last chapter is won: from here the save shows the ending, not a camp. */
		bool HasEnded(const FCampaignData& Data) const;
		const FHeroRecord* Hero(const FString& Key) const;
		int32 BondPoints(const FString& A, const FString& B) const;
		bool CanRest() const;
		bool CanTrain(const FString& Key) const;
		/** 40, or 60 for a hero who has fallen behind the highest level. */
		int32 TrainXP(const FString& Key) const;
		/** Indices into Data.Talks of the scenes that could be played at this camp, ignoring actions left. */
		TArray<int32> OpenTalks(const FCampaignData& Data) const;

		/** Indices into Data.Sides of the battles that could be fought from this camp. */
		TArray<int32> OpenSides(const FCampaignData& Data) const;

		// Commands. Each returns false and changes nothing if it is not allowed.
		/** Goes down a side road. Whatever is left of the evening is kept. */
		bool TakeSide(const FCampaignData& Data, int32 Index);
		/** Asks a Traveler in the company to come along to the chapters, or nobody. Side roads have companies of their own. */
		bool AskAlong(const FString& Hero);
		/** Hands a scroll to a hero, or to nobody. Each hero carries one at most, so two swap. It costs no action. */
		bool GiveScroll(EScroll Kind, const FString& Hero);
		EScroll ScrollOf(const FString& Hero) const;
		/** Gives a side road up. It stays open. */
		bool LeaveSide();
		/** Banks a won battle, takes in anyone who joins, and makes camp. A lost battle changes nothing: the chapter is simply tried again. */
		bool CompleteChapter(const FString& Name, const FBattle& Battle, const TArray<FUnit>& Joins = {});
		bool Rest();
		bool Train(const FString& Key);
		bool Talk(const FCampaignData& Data, int32 Index);
		bool BreakCamp();

		/** Gives a freshly loaded battle's heroes their level, XP, bruises and bonds, and its foes the strength of the difficulty. */
		void Prepare(FBattle& Battle) const;
	};

	/** What is read after the closing scene: the metals, the epilogues, the last line. Roster comes from LoadRoster. */
	FIVEBELLSCORE_API TArray<FEndingPage> EndingPages(const FCampaign& Campaign, const FEnding& Ending, const TArray<FUnit>& Roster);

	/** Max HP lost while bruised. */
	FIVEBELLSCORE_API int32 BruisePenalty(int32 MaxHP);

	FIVEBELLSCORE_API bool ReadCampaignData(const FString& Json, FCampaignData& Out, FString& OutError);
	/** Same, reading Content/Data/Campaign.json. */
	FIVEBELLSCORE_API bool LoadCampaignData(FCampaignData& Out, FString& OutError);
	/** The company as units, for showing at camp. Heroes this version of the game does not know are left out. */
	FIVEBELLSCORE_API bool LoadRoster(const FCampaign& Campaign, TArray<FUnit>& Out, FString& OutError);

	// Save files
	enum class ELoad : uint8 { None, Loaded, Unreadable };

	FIVEBELLSCORE_API FString CampaignToJson(const FCampaign& Campaign);
	/** Refuses anything damaged or out of range, and brings older versions up to date. bOutNewer is set when a later version of the game wrote it. */
	FIVEBELLSCORE_API bool CampaignFromJson(const FString& Json, FCampaign& Out, bool& bOutNewer);
	/** Replaces the save so that a crash at any moment leaves a complete older or newer one behind. */
	FIVEBELLSCORE_API bool WriteSave(const FString& Path, const FCampaign& Campaign);
	/** Falls back to the copies WriteSave leaves. OutError explains an Unreadable result. */
	FIVEBELLSCORE_API ELoad ReadSave(const FString& Path, FCampaign& Out, FString& OutError);
	/** Before a new game: moves the save, readable or not, to Path.old. */
	FIVEBELLSCORE_API bool SetSaveAside(const FString& Path);
}
