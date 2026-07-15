// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AnimFeatureDataAccess.h"
#include "AnimFeatureDataInterface.h"
#include "Animation/AnimBlueprint.h"

/**
 * AnimBP 侧 FeatureData：经 IAnimFeatureDataInterface::GetDefaultFeatureDataTypes 取配置。
 */
namespace FeatureDataAnimBPAccess
{
	using AnimFeatureDataAccess::MirrorVarPrefix;
	using AnimFeatureDataAccess::MakeMirrorVarName;
	using AnimFeatureDataAccess::ForEachProperty;
	using AnimFeatureDataAccess::IsBindableProperty;

	inline const FName DefaultFeatureDataTypesPropName(TEXT("DefaultFeatureDataTypes"));

	inline const TArray<TObjectPtr<UScriptStruct>>* TryGetDefaultFeatureDataTypesFromObject(UObject* Object)
	{
		if (!Object)
		{
			return nullptr;
		}
		if (const IAnimFeatureDataInterface* SM = Cast<IAnimFeatureDataInterface>(Object))
		{
			return &SM->GetDefaultFeatureDataTypes();
		}
		return nullptr;
	}

	inline const TArray<TObjectPtr<UScriptStruct>>* TryGetDefaultFeatureDataTypesFromClass(UClass* Class)
	{
		if (!Class)
		{
			return nullptr;
		}
		return TryGetDefaultFeatureDataTypesFromObject(Class->GetDefaultObject(/*bCreateIfNeeded=*/true));
	}

	/** 优先 GeneratedClass CDO（Class Defaults），再 Skeleton，再 Parent。 */
	inline const TArray<TObjectPtr<UScriptStruct>>* GetDefaultFeatureDataTypes(const UAnimBlueprint* AnimBlueprint)
	{
		if (!AnimBlueprint)
		{
			return nullptr;
		}

		if (const TArray<TObjectPtr<UScriptStruct>>* Types =
				TryGetDefaultFeatureDataTypesFromClass(AnimBlueprint->GeneratedClass))
		{
			return Types;
		}
		if (const TArray<TObjectPtr<UScriptStruct>>* Types =
				TryGetDefaultFeatureDataTypesFromClass(AnimBlueprint->SkeletonGeneratedClass))
		{
			return Types;
		}
		for (UClass* Class = AnimBlueprint->ParentClass; Class; Class = Class->GetSuperClass())
		{
			if (const TArray<TObjectPtr<UScriptStruct>>* Types = TryGetDefaultFeatureDataTypesFromClass(Class))
			{
				return Types;
			}
		}
		return nullptr;
	}

	inline void ForEachDefaultFeatureDataType(
		const UAnimBlueprint* AnimBlueprint,
		TFunctionRef<void(UScriptStruct*)> InFunc)
	{
		const TArray<TObjectPtr<UScriptStruct>>* Types = GetDefaultFeatureDataTypes(AnimBlueprint);
		if (!Types)
		{
			return;
		}
		for (UScriptStruct* Struct : *Types)
		{
			if (Struct)
			{
				InFunc(Struct);
			}
		}
	}

	inline void ForEachDefaultFeatureDataBindableProperty(
		const UAnimBlueprint* AnimBlueprint,
		TFunctionRef<void(UScriptStruct*, const FProperty*)> InFunc)
	{
		ForEachDefaultFeatureDataType(AnimBlueprint, [&InFunc](UScriptStruct* Struct)
		{
			ForEachProperty(Struct, [Struct, &InFunc](const FProperty* Prop)
			{
				if (IsBindableProperty(Prop))
				{
					InFunc(Struct, Prop);
				}
			});
		});
	}

	inline TArray<FString> MakeMirrorPropertyPath(const UScriptStruct* Struct, const FProperty* Prop)
	{
		const FName VarName = MakeMirrorVarName(Struct);
		if (VarName.IsNone() || !Prop)
		{
			return {};
		}
		return TArray<FString>{ VarName.ToString(), Prop->GetName() };
	}
}
