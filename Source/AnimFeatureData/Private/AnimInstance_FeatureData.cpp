// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimInstance_FeatureData.h"

#include "AnimFeatureDataAccess.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimNodeReference.h"
#include "Animation/AnimSubsystem_Tag.h"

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
	ClearAnimNodeFunctions();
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

void UAnimInstance_FeatureData::ClearAnimNodeFunctions()
{
	AnimNodeFunctionBindings.Reset();
}

FAnimNodeFunctionBinding& UAnimInstance_FeatureData::RegisterAnimNodeFunction(FName AnimNodeTag)
{
	int32 NodeIndex = INDEX_NONE;
	if (AnimNodeTag != NAME_None)
	{
		if (IAnimClassInterface* AnimClass = IAnimClassInterface::GetFromClass(GetClass()))
		{
			if (const FAnimSubsystem_Tag* TagSubsystem = AnimClass->FindSubsystem<FAnimSubsystem_Tag>())
			{
				NodeIndex = TagSubsystem->FindNodeIndexByTag(AnimNodeTag);
			}
		}
	}

	if (NodeIndex == INDEX_NONE)
	{
		UE_LOG(LogAnimFeatureData, Warning,
			TEXT("RegisterAnimNodeFunction: no AnimGraph node for Tag '%s' on '%s'."),
			*AnimNodeTag.ToString(), *GetClass()->GetName());
	}

	return AnimNodeFunctionBindings.FindOrAdd(NodeIndex);
}

void UAnimInstance_FeatureData::UnregisterAnimNodeFunction(FName AnimNodeTag)
{
	if (AnimNodeTag == NAME_None)
	{
		return;
	}

	int32 NodeIndex = INDEX_NONE;
	if (IAnimClassInterface* AnimClass = IAnimClassInterface::GetFromClass(GetClass()))
	{
		if (const FAnimSubsystem_Tag* TagSubsystem = AnimClass->FindSubsystem<FAnimSubsystem_Tag>())
		{
			NodeIndex = TagSubsystem->FindNodeIndexByTag(AnimNodeTag);
		}
	}

	AnimNodeFunctionBindings.Remove(NodeIndex);
}

FAnimNodeFunctionBinding* UAnimInstance_FeatureData::FindAnimNodeFunctionBinding(const FAnimNodeReference& Node)
{
	const FAnimNode_Base* NodePtr = Node.GetAnimNodePtr<FAnimNode_Base>();
	if (!NodePtr)
	{
		return nullptr;
	}

	return AnimNodeFunctionBindings.Find(NodePtr->GetNodeIndex());
}

void UAnimInstance_FeatureData::AnimNode_OnInitialUpdate(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (FAnimNodeFunctionBinding* Binding = FindAnimNodeFunctionBinding(Node))
	{
		Binding->OnInitialUpdate.Broadcast(Context, Node);
	}
}

void UAnimInstance_FeatureData::AnimNode_OnBecomeRelevant(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (FAnimNodeFunctionBinding* Binding = FindAnimNodeFunctionBinding(Node))
	{
		Binding->OnBecomeRelevant.Broadcast(Context, Node);
	}
}

void UAnimInstance_FeatureData::AnimNode_OnUpdate(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (FAnimNodeFunctionBinding* Binding = FindAnimNodeFunctionBinding(Node))
	{
		Binding->OnUpdate.Broadcast(Context, Node);
	}
}
