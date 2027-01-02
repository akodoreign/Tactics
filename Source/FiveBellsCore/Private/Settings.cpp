#include "Settings.h"

#include "HAL/FileManager.h"
#include "JsonData.h"
#include "Misc/FileHelper.h"

namespace FiveBells
{
	namespace
	{
		int32 HighestOf(ESetting Which)
		{
			return Which == ESetting::Speed ? FSettings::FastestSpeed : Which == ESetting::Text ? 2 : Which == ESetting::Window || Which == ESetting::Graphics || Which == ESetting::Lessons ? 1 : FSettings::FullVolume;
		}

		const TCHAR* FieldOf(ESetting Which)
		{
			static const TCHAR* const Fields[] = { TEXT("speed"), TEXT("full_screen"), TEXT("graphics"), TEXT("text_size"), TEXT("master_volume"), TEXT("music_volume"), TEXT("effects_volume"), TEXT("lessons") };
			static_assert(UE_ARRAY_COUNT(Fields) == static_cast<int32>(ESetting::Num));
			return Fields[static_cast<int32>(Which)];
		}
	}

	const TCHAR* SettingName(ESetting Which)
	{
		static const TCHAR* const Names[] = { TEXT("Battle speed"), TEXT("Window"), TEXT("Graphics"), TEXT("Text size"), TEXT("Master volume"), TEXT("Music"), TEXT("Effects"), TEXT("Lessons") };
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ESetting::Num));
		return Names[static_cast<int32>(Which)];
	}

	int32 FSettings::Get(ESetting Which) const
	{
		switch (Which)
		{
		case ESetting::Speed: return Speed;
		case ESetting::Window: return bFullScreen ? 1 : 0;
		case ESetting::Graphics: return Graphics;
		case ESetting::Text: return Text;
		case ESetting::Master: return Master;
		case ESetting::Music: return Music;
		case ESetting::Effects: return Effects;
		case ESetting::Lessons: return bLessons ? 1 : 0;
		default: return 0;
		}
	}

	void FSettings::Set(ESetting Which, int32 Value)
	{
		switch (Which)
		{
		case ESetting::Speed: Speed = Value; break;
		case ESetting::Window: bFullScreen = Value == 1; break;
		case ESetting::Graphics: Graphics = Value; break;
		case ESetting::Text: Text = Value; break;
		case ESetting::Master: Master = Value; break;
		case ESetting::Music: Music = Value; break;
		case ESetting::Effects: Effects = Value; break;
		case ESetting::Lessons: bLessons = Value == 1; break;
		default: break;
		}
	}

	bool FSettings::Step(ESetting Which, int32 Direction)
	{
		const int32 Now = Get(Which);
		const int32 Then = FMath::Clamp(Now + FMath::Sign(Direction), 0, HighestOf(Which));
		Set(Which, Then);
		return Then != Now;
	}

	void FSettings::Cycle(ESetting Which)
	{
		if (!Step(Which, 1))
		{
			Set(Which, 0);
		}
	}

	FString FSettings::ValueText(ESetting Which) const
	{
		switch (Which)
		{
		case ESetting::Speed: return Speed == 0 ? TEXT("Normal") : Speed == 1 ? TEXT("Brisk") : TEXT("Fast");
		case ESetting::Window: return bFullScreen ? TEXT("Full screen") : TEXT("Window");
		case ESetting::Graphics: return Graphics == 0 ? TEXT("Light") : TEXT("Full");
		case ESetting::Text: return Text == 0 ? TEXT("Normal") : Text == 1 ? TEXT("Large") : TEXT("Largest");
		case ESetting::Lessons: return bLessons ? TEXT("On") : TEXT("Off");
		default: return Get(Which) == 0 ? FString(TEXT("Off")) : FString::Printf(TEXT("%d"), Get(Which));
		}
	}

	FString SettingsToJson(const FSettings& Settings)
	{
		const FObj Root = MakeShared<FJsonObject>();
		Root->SetNumberField(FieldOf(ESetting::Speed), Settings.Speed);
		Root->SetBoolField(FieldOf(ESetting::Window), Settings.bFullScreen);
		Root->SetNumberField(FieldOf(ESetting::Graphics), Settings.Graphics);
		Root->SetNumberField(FieldOf(ESetting::Text), Settings.Text);
		Root->SetNumberField(FieldOf(ESetting::Master), Settings.Master);
		Root->SetNumberField(FieldOf(ESetting::Music), Settings.Music);
		Root->SetNumberField(FieldOf(ESetting::Effects), Settings.Effects);
		Root->SetBoolField(FieldOf(ESetting::Lessons), Settings.bLessons);
		FString Json;
		FJsonSerializer::Serialize(Root.ToSharedRef(), TJsonWriterFactory<>::Create(&Json));
		return Json;
	}

	FSettings SettingsFromJson(const FString& Json)
	{
		FSettings S;
		FObj Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
		{
			return S;
		}
		const auto Read = [&Root](ESetting Which, int32& Value)
		{
			double Found = 0;
			if (Root->HasTypedField<EJson::Number>(FieldOf(Which)) && Root->TryGetNumberField(FieldOf(Which), Found)
				&& Found >= 0 && Found <= HighestOf(Which) && Found == FMath::FloorToDouble(Found))
			{
				Value = static_cast<int32>(Found);
			}
		};
		Read(ESetting::Speed, S.Speed);
		Read(ESetting::Graphics, S.Graphics);
		Read(ESetting::Text, S.Text);
		Read(ESetting::Master, S.Master);
		Read(ESetting::Music, S.Music);
		Read(ESetting::Effects, S.Effects);
		if (Root->HasTypedField<EJson::Boolean>(FieldOf(ESetting::Window)))
		{
			S.bFullScreen = Root->GetBoolField(FieldOf(ESetting::Window));
		}
		if (Root->HasTypedField<EJson::Boolean>(FieldOf(ESetting::Lessons)))
		{
			S.bLessons = Root->GetBoolField(FieldOf(ESetting::Lessons));
		}
		return S;
	}

	bool WriteSettings(const FString& Path, const FSettings& Settings)
	{
		const FString Temp = Path + TEXT(".tmp");
		return FFileHelper::SaveStringToFile(SettingsToJson(Settings), *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
			&& IFileManager::Get().Move(*Path, *Temp);
	}

	FSettings ReadSettings(const FString& Path)
	{
		FString Json;
		return IFileManager::Get().FileExists(*Path) && FFileHelper::LoadFileToString(Json, *Path) ? SettingsFromJson(Json) : FSettings();
	}
}
