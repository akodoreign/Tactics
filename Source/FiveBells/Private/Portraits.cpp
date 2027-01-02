#include "Portraits.h"

#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

const FSlateBrush* PortraitOf(const FString& Name)
{
	struct FPortrait
	{
		TStrongObjectPtr<UTexture2D> Picture;
		TUniquePtr<FSlateImageBrush> Brush;
	};
	static TMap<FString, FPortrait> Kept;
	if (const FPortrait* Found = Kept.Find(Name))
	{
		return Found->Brush.Get();
	}
	FPortrait& New = Kept.Add(Name);
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + TEXT(".png");
	TArray64<uint8> Bytes;
	if (!Name.IsEmpty() && FPaths::FileExists(Path) && FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		if (UTexture2D* Picture = FImageUtils::ImportBufferAsTexture2D(Bytes))
		{
			New.Picture.Reset(Picture);
			New.Brush = MakeUnique<FSlateImageBrush>(Picture, FVector2f(Picture->GetSizeX(), Picture->GetSizeY()));
		}
	}
	return New.Brush.Get();
}
