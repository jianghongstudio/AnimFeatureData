// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AnimFeatureDataInterface.generated.h"

class UScriptStruct;

UINTERFACE(MinimalAPI, BlueprintType, NotBlueprintable)
class UAnimFeatureDataInterface : public UInterface
{
	GENERATED_BODY()
};

/** FeatureData：Register / DefaultTypes / GetFeatureDataMemory（→ CachedMemory）。 */
class ANIMFEATUREDATA_API IAnimFeatureDataInterface
{
	GENERATED_BODY()

public:
	virtual void RegisterFeatureData(UScriptStruct* InStruct) = 0;

	/** Init / AnimBP Sync 使用的默认 FeatureData 类型列表。 */
	virtual const TArray<TObjectPtr<UScriptStruct>>& GetDefaultFeatureDataTypes() const = 0;

	virtual void* GetFeatureDataMemory(UScriptStruct* InStruct) = 0;
	virtual const void* GetFeatureDataMemory(UScriptStruct* InStruct) const = 0;

	template <typename T>
	T* GetFeatureDataPtr()
	{
		return static_cast<T*>(GetFeatureDataMemory(T::StaticStruct()));
	}

	template <typename T>
	const T* GetFeatureDataPtr() const
	{
		return static_cast<const T*>(GetFeatureDataMemory(T::StaticStruct()));
	}
};
