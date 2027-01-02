// Short explanations shown while the first chapters are played, each when it is of use.
#include "BattleController.h"

using namespace FiveBells;

FString ABattleController::Lesson() const
{
	const int32 Won = Campaign.Completed.Num();
	if (!Settings.bLessons || bAuto || bSettingsOpen || Won > 5)
	{
		return FString();
	}
	const auto Key = [this](const TCHAR* Keyboard, const TCHAR* Pad) { return FString(bPad ? Pad : Keyboard); };
	const FString Pick = Key(TEXT("Click"), TEXT("Press A on"));

	if (Screen == EScreen::Camp && Won == 1)
	{
		return TEXT("Every action is saved at once. Rest heals all bruises together. Train helps one hero, most of all one who has fallen behind. Talk brings two heroes closer: from bond rank 1 they aim and dodge better side by side.");
	}
	if (Screen == EScreen::Camp)
	{
		// What is new since the last camp, one thing at a time.
		const bool bTraveler = Campaign.Heroes.ContainsByPredicate([](const FHeroRecord& H) { return H.bTraveler; });
		if (CampTab == 2 && bTraveler)
		{
			return TEXT("A Traveler who is chosen here stands beside the company in the next chapter. Nobody is forced to come, and nobody minds staying.");
		}
		if (CampTab == 3)
		{
			return TEXT("Side roads can be fought now, later, or never. They cost no action. Compare the levels before you go: you can always come back stronger.");
		}
		return CampTab != 0 ? FString()
			: Campaign.Scrolls.Num() == 1 ? FString(TEXT("You have found a scroll. Whoever carries it gains its strength. Give it to somebody on the Travel page."))
			: Won == 2 ? FString(TEXT("The pages at the top lead to talks, to what you carry, and to side roads: battles that you may fight, or leave alone."))
			: FString();
	}
	if (IsBattle() && Screen == EScreen::Choosing)
	{
		const FUnit* Captain = Battle().Units.FindByPredicate([](const FUnit& U) { return U.IsActive() && U.bArtReady; });
		if (Captain)
		{
			return FString::Printf(TEXT("%s has announced an art: %s It comes in the foes' next turn. Move away, or force them out before it does."), *Captain->Name, *Captain->Art.Text);
		}
	}
	if (!IsBattle() || Won > 1)
	{
		return FString();
	}
	const FBattle& B = Battle();
	if (Screen == EScreen::Aiming)
	{
		return FString::Printf(TEXT("Stone beats Wind, Wind beats Tide, Tide beats Stone. The edge is worth 2 damage and 10 hit. Choose with %s. The hero keeps this stance until their next attack, so think of who will strike back."), *Key(TEXT("1, 2 or 3"), TEXT("left and right")));
	}
	if (Screen == EScreen::Selected)
	{
		return CanUndo() ? FString::Printf(TEXT("Moved. Now %s a foe in red to attack, or wait with %s. %s takes the move back."), *Key(TEXT("click"), TEXT("choose")), *Key(TEXT("Space"), TEXT("X")), *Key(TEXT("Esc"), TEXT("B")))
			: B.Round >= 2 && CanUseArt() ? FString::Printf(TEXT("%s has an art, %s: %s It works once in each battle and does not end the turn. Use it with %s."), *B.Units[Selected].Short, *B.Units[Selected].Art.Name, *B.Units[Selected].Art.Text, *Key(TEXT("X"), TEXT("Y, then its button")))
			: FString::Printf(TEXT("Blue tiles are in reach, red ones could be struck. %s a blue tile to walk, or a foe to attack: the best tile to strike from is chosen for you."), *Pick);
	}
	if (Screen != EScreen::Choosing)
	{
		return FString();
	}
	if (Won == 1)
	{
		return B.Round == 1 ? FString::Printf(TEXT("%s goes to what the goal needs. Ferries follow by themselves when you end the turn, if a hero is near."), *Key(TEXT("G"), TEXT("LT")))
			: B.Round == 2 ? FString(TEXT("Heroes who fight side by side grow closer. A close bond adds hit, avoid and later damage while they stand together.")) : FString();
	}
	switch (B.Round)
	{
	case 1:
		return FString::Printf(TEXT("%s a hero to begin. When everyone has acted, the turn ends by itself. Nobody dies here: a hero at 0 HP is carried off, and is bruised for a while."), *Pick);
	case 2:
		return FString::Printf(TEXT("%s shows every tile the foes could strike next. Forests and hills make a hero harder to hurt."), *Key(TEXT("V"), TEXT("Y, then Danger,")));
	case 3:
		return FString::Printf(TEXT("Every third round the cracked bell tolls and changes the field. The panel at the top right says what is next, and %s goes to the marked tiles."), *Key(TEXT("T"), TEXT("View")));
	case 4:
		return FString::Printf(TEXT("%s takes back your last action, a few times in each battle. %s the camera."), *Key(TEXT("R"), TEXT("Y, then Rewind,")), *Key(TEXT("Q and C turn"), TEXT("Pressing the left stick turns")));
	default:
		return FString();
	}
}
