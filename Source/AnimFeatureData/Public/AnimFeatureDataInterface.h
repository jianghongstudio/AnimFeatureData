// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimNodeFunctionBinding.h"
#include "UObject/Interface.h"
#include "AnimFeatureDataInterface.generated.h"

class UScriptStruct;

UINTERFACE(MinimalAPI, BlueprintType, NotBlueprintable)
class UAnimFeatureDataInterface : public UInterface
{
	GENERATED_BODY()
};

/** FeatureData：Register / DefaultTypes / GetFeatureDataMemory / GetFeatureDataRef；AnimNode Tag 注册。 */
class ANIMFEATUREDATA_API IAnimFeatureDataInterface
{
	GENERATED_BODY()

public:
	virtual void RegisterFeatureData(UScriptStruct* InStruct) = 0;

	/** Init / AnimBP Sync 使用的默认 FeatureData 类型列表。 */
	virtual const TArray<TObjectPtr<UScriptStruct>>& GetDefaultFeatureDataTypes() const = 0;

	virtual void* GetFeatureDataMemory(UScriptStruct* InStruct) = 0;
	virtual const void* GetFeatureDataMemory(UScriptStruct* InStruct) const = 0;

	/** 按 AnimGraph 节点 Tag 注册 / 移除 InitialUpdate / BecomeRelevant / Update 回调。 */
	virtual FAnimNodeFunctionBinding& RegisterAnimNodeFunction(FName AnimNodeTag) = 0;
	virtual void UnregisterAnimNodeFunction(FName AnimNodeTag) = 0;
	virtual void ClearAnimNodeFunctions() = 0;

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

	/** 取得 FeatureData 引用；若尚未注册则 RegisterFeatureData 后再取。 */
	template <typename T>
	T& GetFeatureDataRef()
	{
		UScriptStruct* Struct = T::StaticStruct();
		void* Memory = GetFeatureDataMemory(Struct);
		if (!Memory)
		{
			RegisterFeatureData(Struct);
			Memory = GetFeatureDataMemory(Struct);
		}
		checkf(Memory, TEXT("GetFeatureDataRef<%s>: register failed."), Struct ? *Struct->GetName() : TEXT("null"));
		return *static_cast<T*>(Memory);
	}
};
