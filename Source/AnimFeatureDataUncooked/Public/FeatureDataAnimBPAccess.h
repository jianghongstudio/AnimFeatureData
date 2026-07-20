// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AnimFeatureDataAccess.h"
#include "AnimInstanceExtInterface.h"
#include "Animation/AnimBlueprint.h"

/**
 * AnimBP 侧 FeatureData：经 IAnimInstanceExtInterface::GetDefaultFeatureDataTypes 取配置。
 */
namespace FeatureDataAnimBPAccess
{
	using AnimFeatureDataAccess::LegacyMirrorVarPrefix;
	using AnimFeatureDataAccess::MakeMirrorVarName;

	inline const FName DefaultFeatureDataTypesPropName(TEXT("DefaultFeatureDataTypes"));

	inline const TArray<TObjectPtr<UScriptStruct>>* TryGetDefaultFeatureDataTypesFromObject(UObject* Object)
	{
		if (!Object)
		{
			return nullptr;
		}
		if (const IAnimInstanceExtInterface* SM = Cast<IAnimInstanceExtInterface>(Object))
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
}
