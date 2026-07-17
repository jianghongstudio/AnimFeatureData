// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimFeatureDataInterface.h"
#include "AnimFeatureDataSlot.h"
#include "Animation/AnimInstance.h"
#include "AnimInstance_FeatureData.generated.h"

/**
 * FeatureData AnimInstance 基类。
 * NativeInitialize → InitFeatureData；NativeUninitialize → ResetFeatureData。
 * 子类配置 DefaultFeatureDataTypes 即可。
 */
UCLASS()
class ANIMFEATUREDATA_API UAnimInstance_FeatureData : public UAnimInstance, public IAnimFeatureDataInterface
{
	GENERATED_BODY()

public:
	UAnimInstance_FeatureData(const FObjectInitializer& ObjectInitializer);

	/**
	 * Init / Sync 共用的默认类型。
	 * 同链一份载荷；需要派生时挂叶子类型（Register 会把 Base/Ex 都写入 Index）。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FeatureData")
	TArray<TObjectPtr<UScriptStruct>> DefaultFeatureDataTypes;

	virtual const TArray<TObjectPtr<UScriptStruct>>& GetDefaultFeatureDataTypes() const override
	{
		return DefaultFeatureDataTypes;
	}

	virtual void RegisterFeatureData(UScriptStruct* InStruct) override;

	virtual void* GetFeatureDataMemory(UScriptStruct* InStruct) override
	{
		if (const int32* SlotIndex = FeatureDataIndex.Find(InStruct))
		{
			return FeatureDataSlots[*SlotIndex].CachedMemory;
		}
		return nullptr;
	}

	virtual const void* GetFeatureDataMemory(UScriptStruct* InStruct) const override
	{
		if (const int32* SlotIndex = FeatureDataIndex.Find(InStruct))
		{
			return FeatureDataSlots[*SlotIndex].CachedMemory;
		}
		return nullptr;
	}

protected:
	virtual void InitFeatureData();
	virtual void ResetFeatureData();

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;

	void BindSlot(FAnimFeatureDataSlot& Slot, UScriptStruct* InStruct);
	void IndexTypeChain(UScriptStruct* InStruct, int32 SlotIndex);

	/** 同链唯一载荷。 */
	UPROPERTY(Transient)
	TArray<FAnimFeatureDataSlot> FeatureDataSlots;

	/** 类型 → 槽下标（含 Super）；Get = Find → CachedMemory。 */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UScriptStruct>, int32> FeatureDataIndex;
};
