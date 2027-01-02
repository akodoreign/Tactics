// People on the board. Each is made by Tools\\Portraits from the same formula as their portrait and lies in Content\\Data\\Figures.
#include "BattleStage.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"
#include "UObject/StrongObjectPtr.h"

using namespace FiveBells;

namespace
{
	struct FPerson
	{
		TStrongObjectPtr<UStaticMesh> Mesh;
		TStrongObjectPtr<UTexture2D> Sheet;
		FLinearColor Hand = FLinearColor(13, -12, 48, 1); // where the weapon is held, and the kind of blow it is made for
	};

	/** Reads the .fig that figure_blender.py wrote: "FIG1", the numbers of points and triangles, then points, normals, places in the picture and triangles, and last
	 *  the kind of blow and the place of the hand. */
	UStaticMesh* ReadFigure(const FString& Path, FLinearColor& Hand)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() < 12 || FMemory::Memcmp(Bytes.GetData(), "FIG1", 4) != 0)
		{
			return nullptr;
		}
		int32 Points = 0, Triangles = 0;
		FMemory::Memcpy(&Points, Bytes.GetData() + 4, 4);
		FMemory::Memcpy(&Triangles, Bytes.GetData() + 8, 4);
		if (Points < 3 || Triangles < 1 || Points > 200000 || Triangles > 200000 || Bytes.Num() != 28 + Points * 32 + Triangles * 12)
		{
			return nullptr;
		}
		const FVector3f* At = reinterpret_cast<const FVector3f*>(Bytes.GetData() + 12);
		const FVector3f* Normal = At + Points;
		const FVector2f* Place = reinterpret_cast<const FVector2f*>(Normal + Points);
		const int32* Corner = reinterpret_cast<const int32*>(Place + Points);
		const float* Hold = reinterpret_cast<const float*>(Corner + Triangles * 3);
		Hand = FLinearColor(Hold[1], Hold[2], Hold[3], Hold[0]);

		FMeshDescription Mesh;
		FStaticMeshAttributes Attributes(Mesh);
		Attributes.Register();
		Mesh.ReserveNewVertices(Points);
		Mesh.ReserveNewVertexInstances(Points);
		Mesh.ReserveNewTriangles(Triangles);
		TArray<FVertexInstanceID> Made;
		Made.Reserve(Points);
		for (int32 I = 0; I < Points; ++I)
		{
			const FVertexID Vertex = Mesh.CreateVertex();
			Attributes.GetVertexPositions()[Vertex] = At[I];
			const FVertexInstanceID Instance = Mesh.CreateVertexInstance(Vertex);
			Attributes.GetVertexInstanceNormals()[Instance] = Normal[I];
			Attributes.GetVertexInstanceTangents()[Instance] = FVector3f(1, 0, 0);
			Attributes.GetVertexInstanceBinormalSigns()[Instance] = 1.f;
			Attributes.GetVertexInstanceColors()[Instance] = FVector4f(1, 1, 1, 1);
			Attributes.GetVertexInstanceUVs().Set(Instance, 0, Place[I]);
			Made.Add(Instance);
		}
		const FPolygonGroupID Group = Mesh.CreatePolygonGroup();
		Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Person");
		for (int32 I = 0; I < Triangles; ++I)
		{
			const int32 A = Corner[I * 3], B = Corner[I * 3 + 1], C = Corner[I * 3 + 2];
			if (!Made.IsValidIndex(A) || !Made.IsValidIndex(B) || !Made.IsValidIndex(C))
			{
				return nullptr;
			}
			if (A != B && B != C && A != C)
			{
				Mesh.CreateTriangle(Group, { Made[A], Made[B], Made[C] });
			}
		}
		UStaticMesh* Out = NewObject<UStaticMesh>();
		Out->GetStaticMaterials().Add(FStaticMaterial(nullptr, TEXT("Person")));
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bBuildSimpleCollision = false;
		Params.bFastBuild = true;
		return Out->BuildFromMeshDescriptions({ &Mesh }, Params) ? Out : nullptr;
	}

	/** Each person is read once and kept. */
	const FPerson& PersonOf(const FString& Name)
	{
		static TMap<FString, FPerson> Kept;
		if (const FPerson* Found = Kept.Find(Name))
		{
			return *Found;
		}
		FPerson& New = Kept.Add(Name);
		const FString File = FPaths::ProjectContentDir() / TEXT("Data/Figures") / Name;
		TArray64<uint8> Bytes;
		if (FPaths::FileExists(File + TEXT(".fig")) && FFileHelper::LoadFileToArray(Bytes, *(File + TEXT(".png"))))
		{
			New.Sheet.Reset(FImageUtils::ImportBufferAsTexture2D(Bytes));
			New.Mesh.Reset(ReadFigure(File + TEXT(".fig"), New.Hand));
		}
		return New;
	}
}

void ABattleStage::AddRing(USceneComponent* Figure, FColor Color)
{
	// Flat and open, so that the ground shows through: a dark edge, and the colour of their side within it.
	UProceduralMeshComponent* Ring = NewObject<UProceduralMeshComponent>(this);
	Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ring->SetCastShadow(false);
	Ring->SetupAttachment(Figure);
	Ring->RegisterComponent();
	constexpr int32 Sides = 48;
	const auto Band = [Ring](int32 Section, float Inner, float Outer, float Height)
	{
		TArray<FVector> Points, Normals;
		TArray<int32> Triangles;
		for (int32 I = 0; I < Sides; ++I)
		{
			const FVector Out = FRotator(0.f, 360.f * I / Sides, 0.f).Vector();
			Points.Append({ Out * Inner + FVector(0, 0, Height), Out * Outer + FVector(0, 0, Height) });
			Normals.Append({ FVector::UpVector, FVector::UpVector });
			const int32 A = I * 2, B = (I + 1) % Sides * 2;
			Triangles.Append({ A, B, A + 1, A + 1, B, B + 1 });
		}
		Ring->CreateMeshSection(Section, Points, Triangles, Normals, {}, {}, {}, false);
	};
	Band(0, 27.f, 31.f, 2.6f);
	Band(1, 31.f, 32.6f, 2.6f);
	Ring->SetMaterial(0, Paint(Color, ESkin::Satin));
	Ring->SetMaterial(1, Paint(FColor(34, 28, 26), ESkin::Satin));
}

void ABattleStage::SetStride(int32 Unit, float Tiles, float Amount)
{
	if (UMaterialInstanceDynamic* Skin = Figures[Unit].Skin)
	{
		// Both feet once in this many tiles, which is about as far as they reach when running.
		const float Round = Figures[Unit].bMounted ? 1.9f : 1.5f;
		Skin->SetScalarParameterValue(TEXT("Walk"), Amount);
		Skin->SetScalarParameterValue(TEXT("Phase"), FMath::Fmod(Tiles / Round, 1.f) * UE_TWO_PI);
	}
}

void ABattleStage::SetBlow(int32 Unit, float Part, float Hit)
{
	if (UMaterialInstanceDynamic* Skin = Figures[Unit].Skin)
	{
		Skin->SetScalarParameterValue(TEXT("Blow"), Part);
		Skin->SetScalarParameterValue(TEXT("Hit"), Hit);
	}
}

bool ABattleStage::AddPerson(FFigure& Figure, const FUnit& Unit)
{
	const FPerson& Person = PersonOf(Unit.Key.ToString().ToLower());
	if (!Person.Mesh || !Person.Sheet)
	{
		return false;
	}
	UMaterialInstanceDynamic* Skin = UMaterialInstanceDynamic::Create(FigureMaterial, this);
	Skin->SetTextureParameterValue(TEXT("Sheet"), Person.Sheet.Get());
	Figure.Skin = Skin;
	Skin->SetScalarParameterValue(TEXT("Shade"), 1.35f);
	Skin->SetScalarParameterValue(TEXT("Rides"), Unit.bMounted ? 1.f : 0.f);
	Skin->SetVectorParameterValue(TEXT("Hand"), Person.Hand);
	Figure.bMounted = Unit.bMounted;
	Figure.Blow = FMath::RoundToInt32(Person.Hand.A);
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
	Component->SetStaticMesh(Person.Mesh.Get());
	Component->SetMaterial(0, Skin);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetupAttachment(Figure.Root);
	Component->SetRelativeLocation(FVector(0, 0, 3));
	Component->SetRelativeScale3D(FVector(Unit.bMounted ? 1.08f : 1.24f));
	Component->RegisterComponent();
	return true;
}
