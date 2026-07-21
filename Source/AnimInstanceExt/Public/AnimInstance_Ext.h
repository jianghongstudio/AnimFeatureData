// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimInstanceExtInterface.h"
#include "AnimFeatureDataSlot.h"
#include "AnimNodeFunctionBinding.h"
#include "Animation/AnimInstance.h"
#include "AnimInstance_Ext.generated.h"

struct FAnimNodeReference;
struct FAnimUpdateContext;

/**
 * AnimInstanceExt 基类：FeatureData 槽 + AnimNode Tag 分发。
 * NativeInitialize → InitFeatureData；NativeUninitialize → ResetFeatureData。
 * 子类配置 DefaultFeatureDataTypes 即可；AnimNode 三入口 + RegisterAnimNodeFunction。
 */
UCLASS()
class ANIMINSTANCEEXT_API UAnimInstance_Ext : public UAnimInstance, public IAnimInstanceExtInterface
{
	GENERATED_BODY()

public:
	UAnimInstance_Ext(const FObjectInitializer& ObjectInitializer);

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
			const FAnimFeatureDataSlot& Slot = FeatureDataSlots[*SlotIndex];
			if (Slot.StructType && (Slot.StructType == InStruct || Slot.StructType->IsChildOf(InStruct)))
			{
				return Slot.CachedMemory;
			}
		}
		return nullptr;
	}

	virtual const void* GetFeatureDataMemory(UScriptStruct* InStruct) const override
	{
		if (const int32* SlotIndex = FeatureDataIndex.Find(InStruct))
		{
			const FAnimFeatureDataSlot& Slot = FeatureDataSlots[*SlotIndex];
			if (Slot.StructType && (Slot.StructType == InStruct || Slot.StructType->IsChildOf(InStruct)))
			{
				return Slot.CachedMemory;
			}
		}
		return nullptr;
	}

	/** 按 AnimGraph 节点 Tag 注册 InitialUpdate / BecomeRelevant / Update 回调。 */
	virtual FAnimNodeFunctionBinding& RegisterAnimNodeFunction(FName AnimNodeTag) override;
	virtual void UnregisterAnimNodeFunction(FName AnimNodeTag) override;
	virtual void ClearAnimNodeFunctions() override;

	/** AnimBP 统一入口：节点 Tag → 已注册回调（BlueprintThreadSafe）。 */
	UFUNCTION(BlueprintCallable, Category = "AnimNodeFunctions", meta = (BlueprintThreadSafe))
	void AnimNode_OnInitialUpdate(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	UFUNCTION(BlueprintCallable, Category = "AnimNodeFunctions", meta = (BlueprintThreadSafe))
	void AnimNode_OnBecomeRelevant(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	UFUNCTION(BlueprintCallable, Category = "AnimNodeFunctions", meta = (BlueprintThreadSafe))
	void AnimNode_OnUpdate(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

    
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;

#if WITH_EDITOR
	/** AnimBP 重编译 reinstancing：Transient 槽表不会被拷贝，PIE 也不会走 InitializeAnimation，需重建 FeatureData。 */
	virtual void HandleObjectsReinstanced(const TMap<UObject*, UObject*>& OldToNewInstanceMap) override;
#endif

protected:
	virtual void InitFeatureData();
	virtual void ResetFeatureData();

	void BindSlot(FAnimFeatureDataSlot& Slot, UScriptStruct* InStruct);
	void IndexTypeChain(UScriptStruct* InStruct, int32 SlotIndex);

	FAnimNodeFunctionBinding* FindAnimNodeFunctionBinding(const FAnimNodeReference& Node);

	/** 同链唯一载荷。 */
	UPROPERTY(Transient)
	TArray<FAnimFeatureDataSlot> FeatureDataSlots;

	/** 类型 → 槽下标（含 Super）；Get = Find → CachedMemory。 */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UScriptStruct>, int32> FeatureDataIndex;

	/** 节点 Index → 回调（Register 时由 Tag 解析 Index）。 */
	TMap<int32, FAnimNodeFunctionBinding> AnimNodeFunctionBindings;
};
