#include "Portraits.h"

#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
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
const FSlateBrush* PictureOf(const FString& Name, const TArray<FiveBells::FUnit>& Units, const TCHAR* Kind)
{
	const FString Own = Name.ToLower().Replace(TEXT(" "), TEXT("_"));
	if (Picture(Own))
	{
		return Picture(Own + Kind);
	}
	const FiveBells::FUnit* U = Name.IsEmpty() ? nullptr : Units.FindByPredicate([&Name](const FiveBells::FUnit& X) { return X.Name == Name; });
	return U ? Picture(U->Key.ToString().ToLower() + Kind) : nullptr;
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

const FSlateBrush* LivingOf(const FString& Name, const TArray<FiveBells::FUnit>& Units, double Seconds, bool bShut)
{
	struct FAlive
	{
		TStrongObjectPtr<UMaterialInstanceDynamic> Skin;
		FSlateBrush Brush;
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
		Give(TEXT("Face"), Still);
		Alive->bLids = Give(TEXT("Lids"), BlinkOf(Name, Units));
		Alive->Skin->SetScalarParameterValue(TEXT("Sway"), Give(TEXT("Loose"), PictureOf(Name, Units, TEXT("_loose"))) ? 1.f : 0.f);
		Alive->Brush.SetResourceObject(Alive->Skin.Get());
		Alive->Brush.ImageSize = Still->ImageSize;
	}
	Alive->Skin->SetScalarParameterValue(TEXT("Seconds"), FMath::Fmod(Seconds, 3600.));
	Alive->Skin->SetScalarParameterValue(TEXT("Shut"), bShut && Alive->bLids ? 1.f : 0.f);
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
