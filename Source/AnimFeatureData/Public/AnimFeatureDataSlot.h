// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/UnrealType.h"
#include "AnimFeatureDataSlot.generated.h"

/**
 * FeatureData 注册槽：要么绑定 ABP 整包 Struct 属性，要么自持 OwnedData。
 * ExternalProperty 为裸指针（非 UPROPERTY）；Map 本身 Transient。
 */
USTRUCT()
struct ANIMFEATUREDATA_API FAnimFeatureDataSlot
{
	GENERATED_BODY()

	/** 非空：内存在 Owner 上的该 Struct 属性（ABP 整包变量）。 */
	FStructProperty* ExternalProperty = nullptr;

	/** ExternalProperty 为空时使用。 */
	UPROPERTY()
	FInstancedStruct OwnedData;

	bool UsesExternalProperty() const { return ExternalProperty != nullptr; }

	void* GetMemory(UObject* Owner)
	{
		if (ExternalProperty && Owner)
		{
			return ExternalProperty->ContainerPtrToValuePtr<void>(Owner);
		}
		if (OwnedData.IsValid())
		{
			return OwnedData.GetMutableMemory();
		}
		return nullptr;
	}

	const void* GetMemory(const UObject* Owner) const
	{
		if (ExternalProperty && Owner)
		{
			return ExternalProperty->ContainerPtrToValuePtr<void>(Owner);
		}
		if (OwnedData.IsValid())
		{
			return OwnedData.GetMemory();
		}
		return nullptr;
	}
};
