// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimFeatureDataInterface.h"
#include "AnimFeatureDataSlot.h"
#include "Animation/AnimInstance.h"
#include "AnimInstance_FeatureData.generated.h"

/**
 * 具备完整 FeatureData 能力的 AnimInstance 基类。
 * NativeInitializeAnimation → InitFeatureData；NativeUninitializeAnimation → ResetFeatureData。
 * 子类在构造或 Class Defaults 配置 DefaultFeatureDataTypes 即可，无需再手动 Init/Reset。
 */
UCLASS()
class ANIMFEATUREDATA_API UAnimInstance_FeatureData : public UAnimInstance, public IAnimFeatureDataInterface
{
	GENERATED_BODY()

public:
	UAnimInstance_FeatureData(const FObjectInitializer& ObjectInitializer);

	/**
	 * Init 时按此列表 RegisterFeatureData（始终入 FeatureData 槽表）。
	 * AnimBP Sync 生成 AnimFeatureData_* 整包变量时，槽绑定 ExternalProperty；否则 OwnedData。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FeatureData")
	TArray<TObjectPtr<UScriptStruct>> DefaultFeatureDataTypes;

	virtual const TArray<TObjectPtr<UScriptStruct>>& GetDefaultFeatureDataTypes() const override
	{
		return DefaultFeatureDataTypes;
	}

	virtual void RegisterFeatureData(UScriptStruct* InStruct) override;
	virtual void* GetFeatureDataMemory(UScriptStruct* InStruct) override;
	virtual const void* GetFeatureDataMemory(UScriptStruct* InStruct) const override;

protected:
	/** Reset 槽表并按 DefaultFeatureDataTypes 重新 Register。由 NativeInitializeAnimation 调用。 */
	virtual void InitFeatureData();

	/** 清空槽表。由 NativeUninitializeAnimation 调用。 */
	virtual void ResetFeatureData();

	virtual FInstancedStruct* GetFeatureData(UScriptStruct* InStruct) override;
	virtual const FInstancedStruct* GetFeatureData(UScriptStruct* InStruct) const override;

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UScriptStruct>, FAnimFeatureDataSlot> FeatureData;
};
