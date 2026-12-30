// Weapons that belong to one hero, one captain or one kind of guard.
#include "BattleStage.h"

#include "Engine/StaticMesh.h"

using namespace FiveBells;

bool ABattleStage::AddOwnWeapon(USceneComponent* Figure, const FUnit& Unit, const FVector& Hand)
{
	const FColor Pole(110, 76, 48), Steel(188, 194, 204), Brass(214, 170, 70), Ink(26, 24, 30), Seal(190, 44, 36);
	if (Unit.Role == TEXT("Halberd") || (Unit.Role == TEXT("Captain") && Unit.Weapon.MaxRange > 1))
	{
		// A glaive: a pole taller than its bearer and a broad blade that leans forward.
		const FVector Top = Hand + FVector(4, 0, 62);
		Part(Figure, Cylinder, Pole, Hand + FVector(4, 0, 12), FVector(5, 5, 100));
		Part(Figure, Cylinder, Brass, Top, FVector(10, 10, 6));
		Part(Figure, Cube, Steel, Top + FVector(3, 0, 16), FVector(15, 4, 30), FRotator(-8, 0, 0));
		Part(Figure, Cube, Steel, Top + FVector(11, 0, 38), FVector(11, 4, 24), FRotator(-32, 0, 0));
		return true;
	}
	if (Unit.Role == TEXT("Chime-blade"))
	{
		// A slim blade with three small bells hung from its back.
		const FRotator Lean(-40, 0, 0);
		Part(Figure, Cube, Steel, Hand + FVector(16, 0, 12), FVector(4, 3, 56), Lean);
		for (const float Along : { -6.f, 6.f, 18.f })
		{
			Part(Figure, Sphere, Brass, Hand + FVector(16, 0, 12) + Lean.RotateVector(FVector(-7, 0, Along)), FVector(9, 9, 10));
		}
		return true;
	}
	if (Unit.Role == TEXT("Keeper of the registry"))
	{
		// A writing brush as long as a staff in one hand, the great seal in the other.
		Part(Figure, Cylinder, Pole, Hand + FVector(4, 0, 6), FVector(6, 6, 78));
		Part(Figure, Cylinder, Brass, Hand + FVector(4, 0, 46), FVector(12, 12, 8));
		Part(Figure, Sphere, FColor(236, 228, 208), Hand + FVector(4, 0, 56), FVector(17, 17, 20));
		Part(Figure, Cone, Ink, Hand + FVector(4, 0, 71), FVector(15, 15, 24));
		const FVector Other(26, -Hand.Y, Hand.Z);
		Part(Figure, Cube, Seal, Other, FVector(20, 20, 16));
		Part(Figure, Cylinder, Brass, Other + FVector(0, 0, 14), FVector(9, 9, 14));
		return true;
	}
	return false;
}
