// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AnimFeatureDataInterface.generated.h"

class UScriptStruct;
struct FInstancedStruct;

UINTERFACE(MinimalAPI, BlueprintType, NotBlueprintable)
class UAnimFeatureDataInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 泛型 FeatureData：Register / DefaultTypes / GetFeatureDataMemory。
 */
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
	bool GetFeatureData(T& OutMemory) const
	{
		if (const T* Ptr = GetFeatureDataPtr<T>())
		{
			OutMemory = *Ptr;
			return true;
		}
		return false;
	}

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

protected:
	/** 仅 Owned 槽返回 InstancedStruct；External 返回 nullptr。优先 GetFeatureDataPtr。 */
	virtual FInstancedStruct* GetFeatureData(UScriptStruct* InStruct) = 0;
	virtual const FInstancedStruct* GetFeatureData(UScriptStruct* InStruct) const = 0;
};
