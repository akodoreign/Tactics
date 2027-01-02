#include "Portraits.h"

#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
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

const FSlateBrush* PortraitOf(const FString& Name, const TArray<FiveBells::FUnit>& Units)
{
	if (const FSlateBrush* Own = Picture(Name.ToLower().Replace(TEXT(" "), TEXT("_"))))
	{
		return Own;
	}
	const FiveBells::FUnit* U = Name.IsEmpty() ? nullptr : Units.FindByPredicate([&Name](const FiveBells::FUnit& X) { return X.Name == Name; });
	return U ? Picture(U->Key.ToString().ToLower()) : nullptr;
}
