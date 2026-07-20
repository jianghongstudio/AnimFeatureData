// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/UnrealType.h"
#include "AnimFeatureDataSlot.generated.h"

/** 一份 FeatureData 载荷；同链多类型经 Index 共享同一槽。 */
USTRUCT()
struct ANIMINSTANCEEXT_API FAnimFeatureDataSlot
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UScriptStruct> StructType;

	/** Bind 后写入；Get 热路径只读此指针。 */
	void* CachedMemory = nullptr;

	FStructProperty* ExternalProperty = nullptr;

	UPROPERTY()
	FInstancedStruct OwnedData;

	FORCEINLINE bool IsExternal() const { return ExternalProperty != nullptr; }

	void Reset()
	{
		StructType = nullptr;
		CachedMemory = nullptr;
		ExternalProperty = nullptr;
		OwnedData.Reset();
	}

	void RefreshCachedMemory(UObject* Owner)
	{
		if (ExternalProperty && Owner)
		{
			CachedMemory = ExternalProperty->ContainerPtrToValuePtr<void>(Owner);
		}
		else if (OwnedData.IsValid())
		{
			CachedMemory = OwnedData.GetMutableMemory();
		}
		else
		{
			CachedMemory = nullptr;
		}
	}
};
