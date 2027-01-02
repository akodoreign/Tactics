#include "HairMotion.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHairTest, "FiveBells.Hair.Formula", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHairTest::RunTest(const FString&)
{
	const auto Curve = [](double Z, double Long)
	{
		TArray<FVector> Points;
		for (int32 I = 0; I < 24; ++I)
		{
			Points.Add(FVector(2, 112 - Long * I / 23, Z));
		}
		return Points;
	};
	FHairMotion Hair;
	const int32 Side = Hair.Add(EHairKind::Side, Curve(6, 10));
	const int32 Other = Hair.Add(EHairKind::Side, Curve(6.5, 10));
	const int32 Tail = Hair.Add(EHairKind::Tail, Curve(-6, 24));
	const int32 Nothing = Hair.Add(EHairKind::Fringe, { FVector(1, 2, 3) });
	Hair.Settle();
	TestTrue(TEXT("Settled hair is where it hangs"), Hair.Offset(Side).Size() < 1e-6 && Hair.Offset(Tail).Size() < 1e-6);

	FHairAir Still;
	Still.Wind = 0;
	FHairAir Windy;
	Windy.Wind = 4;
	double Time = 0;
	const auto Run = [&](int32 Steps, double Angle, const FHairAir& Air)
	{
		for (int32 I = 0; I < Steps; ++I)
		{
			Hair.Step(1.0 / 120, Time += 1.0 / 120, Angle, Air);
		}
	};
	Run(240, 0, Still);
	TestTrue(TEXT("and stays there in still air"), Hair.Offset(Side).Size() < 0.01 && Hair.Offset(Tail).Size() < 0.01);
	Run(240, 0, Windy);
	AddInfo(FString::Printf(TEXT("In a wind of 4 metres a second a side lock goes %.2f and a tail %.2f units"), Hair.Offset(Side).Size(), Hair.Offset(Tail).Size()));
	TestTrue(TEXT("Wind carries it sideways"), Hair.Offset(Side).Z > 0.05 && Hair.Offset(Tail).Z > Hair.Offset(Side).Z);
	TestTrue(TEXT("no further than it may go"), Hair.Offset(Tail).Size() < 2 * 0.19 * 64 && Hair.Offset(Side).Size() < 2 * 0.021 * 64);
	TestTrue(TEXT("Neighbours go the same way"), FMath::Abs(Hair.Offset(Side).Z - Hair.Offset(Other).Z) < 0.5);
	Run(1200, 0, Still);
	TestTrue(TEXT("and it comes back"), Hair.Offset(Tail).Size() < 0.05 && Hair.Motion() < 1e-12);

	// A quick turn of the head leaves the hair behind, and it swings after.
	double Most = 0;
	for (int32 I = 0; I < 120; ++I)
	{
		Hair.Step(1.0 / 120, Time += 1.0 / 120, 0.5 * FMath::SmoothStep(0.0, 24.0, double(I)), Still);
		Most = FMath::Max(Most, Hair.Offset(Tail).Size());
	}
	TestTrue(TEXT("A turn of the head swings it"), Most > 0.1);
	Hair.Step(5.0, Time, -3.0, Windy);
	TestTrue(TEXT("Nothing breaks after a long pause"), !Hair.Offset(Tail).ContainsNaN() && Hair.Offset(Tail).Size() < 2 * 0.19 * 64);
	TestTrue(TEXT("A guide of one point does nothing"), Hair.Offset(Nothing).IsZero());
	return true;
}

#endif
