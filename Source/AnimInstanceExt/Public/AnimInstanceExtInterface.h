// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimNodeFunctionBinding.h"
#include "UObject/Interface.h"
#include "AnimInstanceExtInterface.generated.h"

class UScriptStruct;

UINTERFACE(MinimalAPI, BlueprintType, NotBlueprintable)
class UAnimInstanceExtInterface : public UInterface
{
	GENERATED_BODY()
};

/** AnimInstanceExt 宿主接口：FeatureData 槽 API + AnimNodeFunction Tag 注册。 */
class ANIMINSTANCEEXT_API IAnimInstanceExtInterface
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

	/**
	 * 取得 FeatureData 指针。
	 * @param bAutoRegister 未命中时是否尝试 RegisterFeatureData；Register 仍可能失败（External 升级拒绝、兄弟冲突等），调用方须容忍 nullptr。
	 */
	template <typename T>
	T* GetFeatureDataPtr(bool bAutoRegister = false)
	{
		UScriptStruct* Struct = T::StaticStruct();
		void* Memory = GetFeatureDataMemory(Struct);
		if (!Memory && bAutoRegister)
		{
			RegisterFeatureData(Struct);
			Memory = GetFeatureDataMemory(Struct);
		}
		return static_cast<T*>(Memory);
	}

	template <typename T>
	const T* GetFeatureDataPtr() const
	{
		return static_cast<const T*>(GetFeatureDataMemory(T::StaticStruct()));
	}
};
