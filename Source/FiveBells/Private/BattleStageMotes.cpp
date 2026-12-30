// Leaves on the wind, sparks from a blow, dust from a step. Only for the eye: nothing here touches the battle or its dice.
#include "BattleStage.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	constexpr int32 MostMotes = 90; // of each kind
	constexpr int32 LeavesAbout = 26;
}

void ABattleStage::Burst(EMote Kind, const FVector& At, int32 Count)
{
	for (int32 I = 0; I < Count; ++I)
	{
		const FVector Way = FRotator(MoteDice.FRandRange(10.f, 80.f), MoteDice.FRandRange(0.f, 360.f), 0.f).Vector();
		FMote& M = Motes.AddDefaulted_GetRef();
		M.Kind = Kind;
		M.At = At;
		switch (Kind)
		{
		case EMote::Spark:
			M.Speed = Way * MoteDice.FRandRange(120.f, 300.f);
			M.Life = MoteDice.FRandRange(0.25f, 0.6f);
			M.Size = MoteDice.FRandRange(3.f, 6.f);
			break;
		case EMote::Mend:
			M.At += FVector(Way.X, Way.Y, 0.f) * 26.f;
			M.Speed = FVector(0, 0, MoteDice.FRandRange(50.f, 110.f));
			M.Life = MoteDice.FRandRange(0.6f, 1.1f);
			M.Size = MoteDice.FRandRange(3.f, 6.f);
			break;
		default:
			M.Speed = FVector(Way.X, Way.Y, 0.35f) * MoteDice.FRandRange(30.f, 70.f);
			M.Life = MoteDice.FRandRange(0.3f, 0.6f);
			M.Size = MoteDice.FRandRange(8.f, 16.f);
			break;
		}
	}
}

void ABattleStage::TickMotes(float DeltaSeconds)
{
	if (MoteGroups.IsEmpty())
	{
		const TPair<UStaticMesh*, UMaterialInterface*> Looks[] = {
			{ Cube, Paint(FColor(206, 104, 52), ESkin::Satin) },
			{ Sphere, Paint(FColor(255, 150, 50), ESkin::Glow) },
			{ Sphere, Paint(FColor(188, 170, 136), ESkin::Satin) },
			{ Sphere, Paint(FColor(110, 255, 140), ESkin::Glow) } };
		static_assert(UE_ARRAY_COUNT(Looks) == static_cast<int32>(EMote::Num));
		for (const TPair<UStaticMesh*, UMaterialInterface*>& Look : Looks)
		{
			UInstancedStaticMeshComponent* Group = NewObject<UInstancedStaticMeshComponent>(this);
			Group->SetStaticMesh(Look.Key);
			Group->SetMaterial(0, Look.Value);
			Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Group->SetCastShadow(false);
			Group->SetupAttachment(RootComponent);
			Group->RegisterComponent();
			for (int32 I = 0; I < MostMotes; ++I)
			{
				Group->AddInstance(FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(0.001f)));
			}
			MoteGroups.Add(Group);
		}
	}

	// Always a few leaves about, blown across whatever the camera is looking at.
	int32 Leaves = 0;
	for (const FMote& M : Motes)
	{
		Leaves += M.Kind == EMote::Leaf ? 1 : 0;
	}
	for (; Leaves < LeavesAbout; ++Leaves)
	{
		FMote& M = Motes.AddDefaulted_GetRef();
		M.At = Focus + FVector(MoteDice.FRandRange(-700.f, 700.f), MoteDice.FRandRange(-1000.f, 800.f), MoteDice.FRandRange(40.f, 420.f));
		M.Speed = FVector(MoteDice.FRandRange(-24.f, 10.f), MoteDice.FRandRange(40.f, 95.f), MoteDice.FRandRange(-34.f, -14.f));
		M.Turn = FRotator(MoteDice.FRandRange(0.f, 360.f), MoteDice.FRandRange(0.f, 360.f), 0.f);
		M.Life = MoteDice.FRandRange(4.f, 9.f);
		M.Size = MoteDice.FRandRange(5.f, 9.f);
	}
	if (FireAt.IsSet())
	{
		SparkDue -= DeltaSeconds;
		if (SparkDue <= 0.f)
		{
			SparkDue = 0.09f;
			FMote& M = Motes.AddDefaulted_GetRef();
			M.Kind = EMote::Mend; // these rise; painted as sparks below
			M.At = FireAt.GetValue() + FVector(MoteDice.FRandRange(-9.f, 9.f), MoteDice.FRandRange(-9.f, 9.f), 0.f);
			M.Speed = FVector(MoteDice.FRandRange(-14.f, 14.f), MoteDice.FRandRange(-6.f, 26.f), MoteDice.FRandRange(60.f, 130.f));
			M.Life = MoteDice.FRandRange(0.8f, 1.9f);
			M.Size = MoteDice.FRandRange(2.f, 4.f);
		}
		if (Flicker)
		{
			Flicker->SetIntensity(6000.f * (0.88f + 0.08f * FMath::Sin(FeelClock * 9.f) + 0.06f * FMath::Sin(FeelClock * 23.f + 1.f)));
		}
	}

	TArray<FTransform> Poses[static_cast<int32>(EMote::Num)];
	for (int32 I = Motes.Num() - 1; I >= 0; --I)
	{
		FMote& M = Motes[I];
		M.Age += DeltaSeconds;
		if (M.Age >= M.Life)
		{
			Motes.RemoveAtSwap(I);
			continue;
		}
		if (M.Kind == EMote::Spark)
		{
			M.Speed.Z -= 620.f * DeltaSeconds;
		}
		M.At += M.Speed * DeltaSeconds;
		const float Share = M.Age / M.Life;
		FVector Size(M.Size);
		if (M.Kind == EMote::Leaf)
		{
			M.Turn += FRotator(70.f, 110.f, 40.f) * DeltaSeconds;
			M.At.X += FMath::Sin(M.Age * 2.4f + M.Size) * 26.f * DeltaSeconds;
			Size = FVector(M.Size, M.Size * 0.7f, 0.6f) * FMath::Min3(1.f, Share * 8.f, (1.f - Share) * 8.f);
		}
		else
		{
			Size *= M.Kind == EMote::Dust ? FMath::Sin(Share * PI) : 1.f - Share;
		}
		const EMote Look = M.Kind == EMote::Mend && FireAt.IsSet() ? EMote::Spark : M.Kind;
		TArray<FTransform>& List = Poses[static_cast<int32>(Look)];
		if (List.Num() < MostMotes)
		{
			List.Add(FTransform(M.Turn, M.At, Size.ComponentMax(FVector(0.05f)) / 100.f));
		}
	}
	for (int32 K = 0; K < MoteGroups.Num(); ++K)
	{
		while (Poses[K].Num() < MostMotes)
		{
			Poses[K].Add(FTransform(FRotator::ZeroRotator, FVector(0, 0, -500), FVector(0.001f)));
		}
		MoteGroups[K]->BatchUpdateInstancesTransforms(0, Poses[K], false, true, true);
	}
}
