#include "HairMotion.h"

namespace FiveBells
{
	namespace
	{
		constexpr double UnitsPerMetre = 64.0;
		constexpr double Density = 6.6e-6;
		constexpr double Bending = 5.3e-9;
		constexpr double Weight[] = { 1080, 490, 236, 135 };      // by kind: how firmly it is held in its shape
		constexpr double Limits[] = { 0.007, 0.021, 0.095, 0.19 }; // and how far it may go, in metres
	}

	int32 FHairMotion::Add(EHairKind Kind, TConstArrayView<FVector> Points)
	{
		FGuide& G = Guides.AddDefaulted_GetRef();
		G.Kind = Kind;
		G.Limit = Limits[static_cast<int32>(Kind)];
		TArray<double> Long, Mode;
		Long.Init(0, Points.Num());
		Mode.Init(0, Points.Num());
		double Length = 0;
		for (int32 J = 1; J < Points.Num(); ++J)
		{
			Long[J] = (Points[J] - Points[J - 1]).Size() / UnitsPerMetre;
			Length += Long[J];
		}
		double S = 0, A = 0, I = 0, Bend = 0;
		FVector Sum = FVector::ZeroVector;
		for (int32 J = 1; J < Points.Num(); ++J)
		{
			const double Ds = Long[J];
			if (Ds <= 0 || Length <= 0)
			{
				continue;
			}
			S += Ds;
			const double F = S / Length;
			const double B = Mode[J] = F * F * (1.5 - 0.5 * F);
			const double Before = Mode[J - 1];
			const double Part = (B + Before) * Ds / 2;
			A += Part;
			I += Ds * (B * B + B * Before + Before * Before) / 3;
			Sum += Points[J] * Part;
			if (J > 1 && Long[J - 1] > 0)
			{
				const double Diff = (B - Before) / Ds - (Before - Mode[J - 2]) / Long[J - 1];
				Bend += 2 * Diff * Diff / (Ds + Long[J - 1]);
			}
		}
		G.M = Density * I;
		G.Mg = Density * A;
		G.Area = A;
		G.bActive = G.M > 1e-16;
		G.Centre = G.bActive ? Sum / A / UnitsPerMetre : FVector::ZeroVector;
		G.K = Bending * Bend + Weight[static_cast<int32>(Kind)] * G.M;
		G.Film = 9e-7 * A;
		return Guides.Num() - 1;
	}

	void FHairMotion::Settle()
	{
		// Sparse, symmetric near-neighbour electrostatic approximation.
		Pairs.Reset();
		TArray<int32> Near;
		Near.Init(INDEX_NONE, Guides.Num());
		for (int32 I = 0; I < Guides.Num(); ++I)
		{
			double Least = TNumericLimits<double>::Max();
			for (int32 J = 0; J < Guides.Num(); ++J)
			{
				const double Far = (Guides[I].Centre - Guides[J].Centre).SizeSquared();
				if (I != J && Guides[I].bActive && Guides[J].bActive && Guides[I].Kind == Guides[J].Kind && Far < Least)
				{
					Least = Far;
					Near[I] = J;
				}
			}
			if (Near[I] != INDEX_NONE && (Near[I] > I || Near[Near[I]] != I))
			{
				Pairs.Add(FIntPoint(I, Near[I]));
			}
		}
		FHairAir Still;
		Still.Wind = 0;
		for (int32 I = 0; I < 600; ++I)
		{
			Step(1.0 / 120, 0, Angle, Still);
		}
		for (FGuide& G : Guides)
		{
			G.Rest = G.Q;
			G.P = FVector::ZeroVector;
		}
	}

	void FHairMotion::Step(double Delta, double Time, double NewAngle, const FHairAir& Air)
	{
		const double C = FMath::Cos(NewAngle), S = FMath::Sin(NewAngle);
		const double Turning = (NewAngle - Angle) / Delta;
		const double Sudden = FMath::Clamp((Turning - Speed) / Delta, -40.0, 40.0);
		Speed = Turning;
		Angle = NewAngle;
		const double Wind = Air.Wind * (0.88 + 0.19 * FMath::Sin(Time * 3.2) + 0.14 * FMath::Sin(Time * 6.8));
		for (int32 I = 0; I < Guides.Num(); ++I)
		{
			FGuide& G = Guides[I];
			const double X = C * G.Centre.X + S * G.Centre.Z, Z = C * G.Centre.Z - S * G.Centre.X;
			G.At = FVector(X, G.Centre.Y, Z) + G.Q;
			const double Flow = Wind * (1 + 0.08 * FMath::Sin(24 * I * 0.0161 + Time * 4));
			G.F = G.Mg * FVector(-Sudden * Z + Turning * Turning * X - 0.25 * FMath::Abs(Flow), -Air.Gravity + 0.04 * Flow * Flow, Sudden * X + Turning * Turning * Z + 1.6 * Flow);
		}
		const double Coulomb = 8.98755e9 * FMath::Square(Air.Charge * 1e-10);
		for (const FIntPoint& Pair : Pairs)
		{
			FGuide& A = Guides[Pair.X];
			FGuide& B = Guides[Pair.Y];
			const FVector Way = A.At - B.At;
			const double R2 = Way.SizeSquared() + 0.008 * 0.008;
			const FVector Push = Way * (Coulomb * A.Area * B.Area / (R2 * FMath::Sqrt(R2)));
			A.F += Push;
			B.F -= Push;
		}
		for (FGuide& G : Guides)
		{
			if (!G.bActive)
			{
				continue;
			}
			// Implicit midpoint for the canonical linear part, with lagged adhesion.
			constexpr double L2 = 0.012 * 0.012;
			const double Stuck = FMath::Exp(-0.5 * G.Q.SizeSquared() / L2);
			const double K = Air.Stiff * G.K + G.Film * Stuck / L2;
			const double Den = G.M * (1 + 0.5 * Delta * Air.Damping) + 0.25 * Delta * Delta * K;
			const FVector Mid = (G.P + (G.F - G.Q * K) * (0.5 * Delta)) / Den;
			G.Q += Mid * Delta;
			G.P = Mid * (2 * G.M) - G.P;
			const double Far = G.Q.SizeSquared();
			if (Far > G.Limit * G.Limit)
			{
				G.P -= G.Q * (FMath::Max(0.0, FVector::DotProduct(G.P, G.Q)) / Far);
				G.Q *= G.Limit / FMath::Sqrt(Far);
			}
		}
	}

	FVector FHairMotion::Offset(int32 Guide) const
	{
		const FVector Out = Guides.IsValidIndex(Guide) ? (Guides[Guide].Q - Guides[Guide].Rest) * UnitsPerMetre : FVector::ZeroVector;
		const double C = FMath::Cos(Angle), S = FMath::Sin(Angle);
		return FVector(C * Out.X - S * Out.Z, Out.Y, C * Out.Z + S * Out.X);
	}

	double FHairMotion::Motion() const
	{
		double Sum = 0;
		for (const FGuide& G : Guides)
		{
			Sum += G.bActive ? G.P.SizeSquared() / (2 * G.M) : 0;
		}
		return Sum;
	}
}
