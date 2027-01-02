#pragma once

#include "CoreMinimal.h"

/**
 * How hair moves: the hair formula of github.com/akodoreign, carried over from their tail.js and published here by their leave.
 *
 * A reduced port-Hamiltonian model, in SI units. Each guide curve has three modal amplitudes q, with displacement b(s)*q and momentum Mv:
 *   H = |p|^2/2M + (B * integral of b''^2 ds + w)|q|^2/2 + Mg*g*q.y - phi*L*chi(q) + the sum over neighbouring pairs of k_e Qi Qj / r_ij.
 * The turning of the head and the air come in from outside. Changed from the original: written in C++, and only the amplitudes are kept,
 * because the portraits are flat and need to know how far a tip has gone, not where every point of the curve lies.
 *
 * Curves are given in the units of the heads: x forward, y up, z to their right, 64 to the metre.
 */
namespace FiveBells
{
	enum class EHairKind : uint8 { Fringe, Side, Long, Tail };

	struct FHairAir
	{
		double Wind = 1.5; // across the face, in metres a second
		double Stiff = 1.0;
		double Damping = 8.0;
		double Gravity = 9.8;
		double Charge = 2.0;
	};

	class FIVEBELLSCORE_API FHairMotion
	{
	public:
		/** Adds a guide curve from its root to its tip. Call Settle once all are there. Returns its number. */
		int32 Add(EHairKind Kind, TConstArrayView<FVector> Points);
		/** Finds neighbours, and where everything hangs in still air. Offsets are counted from there. */
		void Settle();
		/** Time in seconds, and where the head is turned to, in radians. */
		void Step(double Delta, double Time, double Angle, const FHairAir& Air);
		/** How far the tip of a guide is from where it hangs, in the units of the heads and as the head sees it. */
		FVector Offset(int32 Guide) const;
		int32 Num() const { return Guides.Num(); }
		/** Kinetic energy, which damping must use up. */
		double Motion() const;

	private:
		struct FGuide
		{
			double M = 0, Mg = 0, Area = 0, K = 0, Film = 0, Limit = 0;
			FVector Centre = FVector::ZeroVector;
			FVector Q = FVector::ZeroVector, P = FVector::ZeroVector, F = FVector::ZeroVector, At = FVector::ZeroVector, Rest = FVector::ZeroVector;
			EHairKind Kind = EHairKind::Side;
			bool bActive = false;
		};
		TArray<FGuide> Guides;
		TArray<FIntPoint> Pairs;
		double Angle = 0;
		double Speed = 0;
	};
}
