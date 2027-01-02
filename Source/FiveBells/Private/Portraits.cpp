#include "Portraits.h"

#include "Brushes/SlateImageBrush.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "HairMotion.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
/** The picture in this file, or null if there is no such file. */
const FSlateBrush* Picture(const FString& File)
{
	struct FPortrait
	{
		TStrongObjectPtr<UTexture2D> Picture;
		TUniquePtr<FSlateImageBrush> Brush;
	};
	static TMap<FString, FPortrait> Kept;
	if (const FPortrait* Found = Kept.Find(File))
	{
		return Found->Brush.Get();
	}
	FPortrait& New = Kept.Add(File);
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/Portraits") / File + TEXT(".png");
	TArray64<uint8> Bytes;
	if (!File.IsEmpty() && FPaths::FileExists(Path) && FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		if (UTexture2D* Texture = FImageUtils::ImportBufferAsTexture2D(Bytes))
		{
			New.Picture.Reset(Texture);
			New.Brush = MakeUnique<FSlateImageBrush>(Texture, FVector2f(Texture->GetSizeX(), Texture->GetSizeY()));
		}
	}
	return New.Brush.Get();
}
}

namespace
{
/** The name of their files: their own, or that of their kind. */
FString FileOf(const FString& Name, const TArray<FiveBells::FUnit>& Units)
{
	const FString Own = Name.ToLower().Replace(TEXT(" "), TEXT("_"));
	if (Picture(Own))
	{
		return Own;
	}
	const FiveBells::FUnit* U = Name.IsEmpty() ? nullptr : Units.FindByPredicate([&Name](const FiveBells::FUnit& X) { return X.Name == Name; });
	return U ? U->Key.ToString().ToLower() : FString();
}

const FSlateBrush* PictureOf(const FString& Name, const TArray<FiveBells::FUnit>& Units, const TCHAR* Kind)
{
	const FString File = FileOf(Name, Units);
	return File.IsEmpty() ? nullptr : Picture(File + Kind);
}
}

const FSlateBrush* PortraitOf(const FString& Name, const TArray<FiveBells::FUnit>& Units)
{
	return PictureOf(Name, Units, TEXT(""));
}

const FSlateBrush* BlinkOf(const FString& Name, const TArray<FiveBells::FUnit>& Units)
{
	return PictureOf(Name, Units, TEXT("_blink"));
}

namespace
{
/** The hair of one head: its guide curves, and where on the face each belongs. */
struct FHead
{
	FiveBells::FHairMotion Hair;
	TArray<int32> Places[4]; // the fringe, the side with z > 0, the other one, and the back
	FVector Lean[4] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector }; // where a steady wind holds each
	double Then = -1;
	double Angle = 0;

	void Read(const FString& File)
	{
		FString Json;
		TSharedPtr<FJsonObject> Obj;
		if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / File)) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Obj))
		{
			return;
		}
		const TCHAR* const Names[] = { TEXT("fringe"), TEXT("right"), TEXT("left"), TEXT("back") };
		for (int32 I = 0; I < 4; ++I)
		{
			const TArray<TSharedPtr<FJsonValue>>* Curves = nullptr;
			for (const TSharedPtr<FJsonValue>& Curve : Obj->TryGetArrayField(Names[I], Curves) ? *Curves : TArray<TSharedPtr<FJsonValue>>())
			{
				TArray<FVector> Points;
				double Long = 0;
				for (const TSharedPtr<FJsonValue>& Value : Curve->AsArray())
				{
					const TArray<TSharedPtr<FJsonValue>>& At = Value->AsArray();
					if (At.Num() == 3)
					{
						Points.Add(FVector(At[0]->AsNumber(), At[1]->AsNumber(), At[2]->AsNumber()));
						Long += Points.Num() > 1 ? (Points.Last() - Points[Points.Num() - 2]).Size() : 0;
					}
				}
				using FiveBells::EHairKind;
				Places[I].Add(Hair.Add(I == 0 ? EHairKind::Fringe : Long < 14 ? EHairKind::Side : I == 3 && Long > 18 ? EHairKind::Tail : EHairKind::Long, Points));
			}
		}
		Hair.Settle();
	}

	void Live(const FLife& Life)
	{
		if (Then < 0 || Life.Seconds - Then > 1)
		{
			Then = Life.Seconds - 0.05; // it was not on show
		}
		FiveBells::FHairAir Air;
		Air.Wind = Life.Wind;
		// Whoever speaks moves their head a little, and whoever listens turns it away.
		for (constexpr double Delta = 1.0 / 120; Then + Delta <= Life.Seconds; Then += Delta)
		{
			const double Goal = Life.bSpeaks ? 0.10 * FMath::Sin(Then * 1.9) * FMath::Sin(Then * 0.7) : -0.16;
			Angle += (Goal - Angle) * (1 - FMath::Exp(-6 * Delta));
			Hair.Step(Delta, Then, Angle, Air);
			for (int32 I = 0; I < 4; ++I)
			{
				Lean[I] += (Gone(I) - Lean[I]) * (Delta / 2.5);
			}
		}
	}

	FVector Gone(int32 Place) const
	{
		FVector Sum = FVector::ZeroVector;
		for (const int32 Guide : Places[Place])
		{
			Sum += Hair.Offset(Guide) / Places[Place].Num();
		}
		return Sum;
	}

	/** Where one place of the picture goes, as a part of its width and height. The camera stands 24 degrees to one side and sees 39.1 units from top to bottom. */
	FVector2D Shift(int32 Place) const
	{
		const FVector Sum = Gone(Place) - Lean[Place] * 0.8; // the swing more than the lean, or a steady wind would use up the little room there is
		// In a breeze real hair moves by a pixel here, so the swing is drawn larger than life, as weapons are. It has a soft end, because
		// flat sheets cannot turn with a lock that flies right round.
		const auto Soft = [](double Far) { constexpr double Times = 6, Most = 0.024; return Most * FMath::Tanh(Times * Far / Most); };
		return FVector2D(Soft((0.407 * Sum.X - 0.914 * Sum.Z) / (39.1 * 800 / 960)), Soft(-Sum.Y / 39.1));
	}
};
}

const FSlateBrush* LivingOf(const FString& Name, const TArray<FiveBells::FUnit>& Units, const FLife& Life)
{
	struct FAlive
	{
		TStrongObjectPtr<UMaterialInstanceDynamic> Skin;
		FSlateBrush Brush;
		FHead Head;
		bool bLids = false;
	};
	static TMap<FString, TUniquePtr<FAlive>> Kept;
	const FSlateBrush* Still = PortraitOf(Name, Units);
	if (!Still)
	{
		return nullptr;
	}
	// Several people may share the picture of their kind, and then they share this as well.
	TUniquePtr<FAlive>& Alive = Kept.FindOrAdd(Still->GetResourceObject()->GetName());
	if (!Alive)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_Portrait.M_Portrait"));
		if (!Base)
		{
			return Still;
		}
		Alive = MakeUnique<FAlive>();
		Alive->Skin.Reset(UMaterialInstanceDynamic::Create(Base, GetTransientPackage()));
		const auto Give = [&Alive](const TCHAR* Slot, const FSlateBrush* From)
		{
			UTexture* Sheet = From ? Cast<UTexture>(From->GetResourceObject()) : nullptr;
			if (Sheet)
			{
				Alive->Skin->SetTextureParameterValue(Slot, Sheet);
			}
			return Sheet != nullptr;
		};
		if (!Give(TEXT("Bare"), PictureOf(Name, Units, TEXT("_bare"))) || !Give(TEXT("Hair"), PictureOf(Name, Units, TEXT("_front"))) || !Give(TEXT("Back"), PictureOf(Name, Units, TEXT("_back"))))
		{
			Alive.Reset();
			return Still; // a picture without its sheets stays still
		}
		Alive->bLids = Give(TEXT("Lids"), BlinkOf(Name, Units));
		if (Give(TEXT("Loose"), PictureOf(Name, Units, TEXT("_loose"))))
		{
			Alive->Head.Read(FileOf(Name, Units) + TEXT("_hair.json"));
		}
		Alive->Brush.SetResourceObject(Alive->Skin.Get());
		Alive->Brush.ImageSize = Still->ImageSize;
	}
	Alive->Head.Live(Life);
	const FVector2D Fringe = Alive->Head.Shift(0), One = Alive->Head.Shift(1), Other = Alive->Head.Shift(2), Back = Alive->Head.Shift(3);
	Alive->Skin->SetVectorParameterValue(TEXT("Front"), FLinearColor(Fringe.X, Fringe.Y, One.X, One.Y));
	Alive->Skin->SetVectorParameterValue(TEXT("Rear"), FLinearColor(Other.X, Other.Y, Back.X, Back.Y));
	Alive->Skin->SetScalarParameterValue(TEXT("Shut"), Life.bShut && Alive->bLids ? 1.f : 0.f);
	return &Alive->Brush;
}

bool IsBlinking(const FString& Name, double Seconds)
{
	const uint32 Own = GetTypeHash(Name);
	const double Every = 3.1 + Own % 23 * 0.1;
	const double Since = FMath::Fmod(Seconds + Own % 97, Every);
	const bool bTwice = static_cast<int64>((Seconds + Own % 97) / Every) % 4 == 3;
	return Since < 0.12 || (bTwice && Since > 0.26 && Since < 0.37);
}

const FSlateBrush* TokenOf(const FString& Name)
{
	struct FToken
	{
		TStrongObjectPtr<UTexture2D> Picture;
		TUniquePtr<FSlateImageBrush> Brush;
	};
	static TMap<FString, FToken> Kept;
	if (const FToken* Found = Kept.Find(Name))
	{
		return Found->Brush.Get();
	}
	FToken& New = Kept.Add(Name);
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + TEXT(".png");
	FImage Bust;
	if (Name.IsEmpty() || !FPaths::FileExists(Path) || !FImageUtils::LoadImage(*Path, Bust) || Bust.SizeX != 800 || Bust.SizeY != 960)
	{
		return nullptr;
	}
	Bust.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const TArrayView64<FColor> From = Bust.AsBGRA8();
	constexpr int32 Size = 80, Step = 6; // the face lies in a square of Size * Step
	constexpr int32 Left = 195, Top = 110;
	FImage Small(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const TArrayView64<FColor> To = Small.AsBGRA8();
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			FVector3f Sum(0.f);
			float Cover = 0.f;
			for (int32 I = 0; I < Step * Step; ++I)
			{
				const FColor& C = From[int64(Top + Y * Step + I / Step) * Bust.SizeX + Left + X * Step + I % Step];
				Sum += FVector3f(C.R, C.G, C.B) * (C.A / 255.f);
				Cover += C.A / 255.f;
			}
			const float Out = FVector2f(X + 0.5f - Size / 2.f, Y + 0.5f - Size / 2.f).Size();
			const FVector3f Behind = FMath::Lerp(FVector3f(104, 92, 96), FVector3f(58, 48, 56), float(Y) / Size);
			const FVector3f Face = (Sum + Behind * (Step * Step - Cover)) / float(Step * Step);
			const FVector3f Shown = FMath::Lerp(Face, FVector3f(232, 190, 104), FMath::Clamp(Out - 34.5f, 0.f, 1.f)); // a gold rim
			To[Y * Size + X] = FColor(uint8(Shown.X), uint8(Shown.Y), uint8(Shown.Z), uint8(255 * FMath::Clamp(Size / 2.f - 0.5f - Out, 0.f, 1.f)));
		}
	}
	if (UTexture2D* Texture = FImageUtils::CreateTexture2DFromImage(Small))
	{
		New.Picture.Reset(Texture);
		New.Brush = MakeUnique<FSlateImageBrush>(Texture, FVector2f(Size, Size));
	}
	return New.Brush.Get();
}
