// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimInstance_FeatureData.h"

#include "AnimFeatureDataAccess.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimInstance_FeatureData)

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
	FeatureData.Reset();
}

void UAnimInstance_FeatureData::InitFeatureData()
{
	FeatureData.Reset();
	for (UScriptStruct* StructType : DefaultFeatureDataTypes)
	{
		RegisterFeatureData(StructType);
	}
}

FInstancedStruct* UAnimInstance_FeatureData::GetFeatureData(UScriptStruct* InStruct)
{
	return const_cast<FInstancedStruct*>(
		static_cast<const UAnimInstance_FeatureData*>(this)->GetFeatureData(InStruct));
}

const FInstancedStruct* UAnimInstance_FeatureData::GetFeatureData(UScriptStruct* InStruct) const
{
	if (!InStruct)
	{
		return nullptr;
	}
	if (const FAnimFeatureDataSlot* Slot = FeatureData.Find(InStruct))
	{
		if (!Slot->UsesExternalProperty() && Slot->OwnedData.IsValid()
			&& Slot->OwnedData.GetScriptStruct() == InStruct)
		{
			return &Slot->OwnedData;
		}
	}
	return nullptr;
}

void* UAnimInstance_FeatureData::GetFeatureDataMemory(UScriptStruct* InStruct)
{
	return const_cast<void*>(
		static_cast<const UAnimInstance_FeatureData*>(this)->GetFeatureDataMemory(InStruct));
}

const void* UAnimInstance_FeatureData::GetFeatureDataMemory(UScriptStruct* InStruct) const
{
	if (!InStruct)
	{
		return nullptr;
	}
	if (const FAnimFeatureDataSlot* Slot = FeatureData.Find(InStruct))
	{
		return Slot->GetMemory(this);
	}
	return nullptr;
}

void UAnimInstance_FeatureData::RegisterFeatureData(UScriptStruct* InStruct)
{
	if (!InStruct || FeatureData.Contains(InStruct))
	{
		return;
	}

	FAnimFeatureDataSlot& Slot = FeatureData.Add(InStruct);
	if (FStructProperty* ExternalProp = AnimFeatureDataAccess::FindStructProperty(this, InStruct))
	{
		Slot.ExternalProperty = ExternalProp;
	}
	else
	{
		Slot.OwnedData.InitializeAs(InStruct);
	}
}
