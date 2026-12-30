#pragma once

#include "Chapter.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

/** Reading the game's own JSON data. Save files are checked more strictly, in Campaign.cpp. */
namespace FiveBells
{
	using FObj = TSharedPtr<FJsonObject>;
	using FArr = TArray<TSharedPtr<FJsonValue>>;

	/** Collects the first problem found; later reads carry on with defaults. */
	struct FReader
	{
		FString Error;

		void Fail(const FString& Why)
		{
			if (Error.IsEmpty())
			{
				Error = Why;
			}
		}

		FObj Parse(const FString& Text, const TCHAR* What)
		{
			FObj Obj;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
			if (!FJsonSerializer::Deserialize(Reader, Obj) || !Obj.IsValid())
			{
				Fail(FString::Printf(TEXT("%s is not valid JSON: %s"), What, *Reader->GetErrorMessage()));
				return MakeShared<FJsonObject>();
			}
			return Obj;
		}

		int32 Int(const FObj& Obj, const TCHAR* Field, int32 Default = 0)
		{
			int32 Value = Default;
			Obj->TryGetNumberField(Field, Value);
			return Value;
		}

		bool Bool(const FObj& Obj, const TCHAR* Field)
		{
			bool bValue = false;
			Obj->TryGetBoolField(Field, bValue);
			return bValue;
		}

		FString Str(const FObj& Obj, const TCHAR* Field, const TCHAR* Default = TEXT(""))
		{
			FString Value = Default;
			Obj->TryGetStringField(Field, Value);
			return Value;
		}

		FArr Array(const FObj& Obj, const TCHAR* Field)
		{
			const FArr* Value = nullptr;
			return Obj->TryGetArrayField(Field, Value) ? *Value : FArr();
		}

		FObj Object(const TSharedPtr<FJsonValue>& Value)
		{
			const FObj* Obj = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Obj))
			{
				return *Obj;
			}
			Fail(TEXT("Expected an object"));
			return MakeShared<FJsonObject>();
		}

		TArray<int32> Ints(const FArr& Values, int32 Count, const FString& What)
		{
			TArray<int32> Out;
			for (const TSharedPtr<FJsonValue>& Value : Values)
			{
				Out.Add(static_cast<int32>(Value->AsNumber()));
			}
			if (Out.Num() != Count)
			{
				Fail(FString::Printf(TEXT("%s needs %d numbers but has %d"), *What, Count, Out.Num()));
				Out.SetNumZeroed(Count);
			}
			return Out;
		}
	};

	template <typename T>
	T Pick(FReader& R, const FString& Name, std::initializer_list<TPair<const TCHAR*, T>> Options, T Default)
	{
		if (Name.IsEmpty())
		{
			return Default;
		}
		for (const TPair<const TCHAR*, T>& Option : Options)
		{
			if (Name == Option.Key)
			{
				return Option.Value;
			}
		}
		R.Fail(FString::Printf(TEXT("Unknown name \"%s\""), *Name));
		return Default;
	}

	/** The unit as Units.json describes it, at level 1. */
	FUnit ReadUnit(FReader& R, const FObj& Units, const FString& Key);
	TArray<FLine> ReadLines(FReader& R, const FObj& Obj, const TCHAR* Field);
}
