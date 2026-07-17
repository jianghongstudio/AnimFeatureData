// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimInstance_FeatureData.h"

#include "AnimFeatureDataAccess.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimInstance_FeatureData)

DEFINE_LOG_CATEGORY_STATIC(LogAnimFeatureData, Log, All);

UAnimInstance_FeatureData::UAnimInstance_FeatureData(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UAnimInstance_FeatureData::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	InitFeatureData();
}

void UAnimInstance_FeatureData::NativeUninitializeAnimation()
{
	ResetFeatureData();
	Super::NativeUninitializeAnimation();
}

void UAnimInstance_FeatureData::ResetFeatureData()
{
	FeatureDataSlots.Reset();
	FeatureDataIndex.Reset();
}

void UAnimInstance_FeatureData::InitFeatureData()
{
	ResetFeatureData();
	for (UScriptStruct* StructType : DefaultFeatureDataTypes)
	{
		RegisterFeatureData(StructType);
	}
}

void UAnimInstance_FeatureData::BindSlot(FAnimFeatureDataSlot& Slot, UScriptStruct* InStruct)
{
	Slot.Reset();
	Slot.StructType = InStruct;

	if (FStructProperty* Prop = AnimFeatureDataAccess::FindStructProperty(this, InStruct))
	{
		Slot.ExternalProperty = Prop;
	}
	else
	{
		Slot.OwnedData.InitializeAs(InStruct);
	}

	Slot.RefreshCachedMemory(this);
}

void UAnimInstance_FeatureData::IndexTypeChain(UScriptStruct* InStruct, int32 SlotIndex)
{
	for (UScriptStruct* Type = InStruct; Type; Type = Cast<UScriptStruct>(Type->GetSuperStruct()))
	{
		FeatureDataIndex.Add(Type, SlotIndex);
	}
}

void UAnimInstance_FeatureData::RegisterFeatureData(UScriptStruct* InStruct)
{
	if (!InStruct || FeatureDataIndex.Contains(InStruct))
	{
		return;
	}

	for (UScriptStruct* Super = Cast<UScriptStruct>(InStruct->GetSuperStruct());
		 Super;
		 Super = Cast<UScriptStruct>(Super->GetSuperStruct()))
	{
		const int32* ExistingIndex = FeatureDataIndex.Find(Super);
		if (!ExistingIndex)
		{
			continue;
		}

		FAnimFeatureDataSlot& Slot = FeatureDataSlots[*ExistingIndex];
		if (Slot.IsExternal())
		{
			const FString Message = FString::Printf(
				TEXT("AnimFeatureData: cannot register '%s' — '%s' is already External (AnimBP mirror). "
					 "Put '%s' in DefaultFeatureDataTypes and Sync/compile the AnimBP "
					 "(meta FeatureDataMirrorName to keep the old variable name if needed)."),
				*InStruct->GetName(),
				*Super->GetName(),
				*InStruct->GetName());
			UE_LOG(LogAnimFeatureData, Error, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			return;
		}

		BindSlot(Slot, InStruct);
		IndexTypeChain(InStruct, *ExistingIndex);
		return;
	}

	const int32 NewIndex = FeatureDataSlots.AddDefaulted();
	BindSlot(FeatureDataSlots[NewIndex], InStruct);
	IndexTypeChain(InStruct, NewIndex);
}
