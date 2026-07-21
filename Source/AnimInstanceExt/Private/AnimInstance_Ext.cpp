// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimInstance_Ext.h"

#include "AnimFeatureDataAccess.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimNodeReference.h"
#include "Animation/AnimSubsystem_Tag.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimInstance_Ext)

DEFINE_LOG_CATEGORY_STATIC(LogAnimInstanceExt, Log, All);

UAnimInstance_Ext::UAnimInstance_Ext(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UAnimInstance_Ext::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	InitFeatureData();
}

void UAnimInstance_Ext::NativeUninitializeAnimation()
{
	ClearAnimNodeFunctions();
	ResetFeatureData();
	Super::NativeUninitializeAnimation();
}

void UAnimInstance_Ext::ResetFeatureData()
{
	FeatureDataSlots.Reset();
	FeatureDataIndex.Reset();
}

void UAnimInstance_Ext::InitFeatureData()
{
	ResetFeatureData();
	for (UScriptStruct* StructType : DefaultFeatureDataTypes)
	{
		RegisterFeatureData(StructType);
	}
}

#if WITH_EDITOR
void UAnimInstance_Ext::HandleObjectsReinstanced(const TMap<UObject*, UObject*>& OldToNewInstanceMap)
{
	// Collect leaf types from the old instance before Super may re-init (EditorPreview).
	TArray<TObjectPtr<UScriptStruct>> TypesToRestore;
	const UAnimInstance_Ext* OldExt = nullptr;
	for (const TPair<UObject*, UObject*>& Pair : OldToNewInstanceMap)
	{
		if (Pair.Value == this)
		{
			OldExt = Cast<UAnimInstance_Ext>(Pair.Key);
			break;
		}
	}
	if (OldExt)
	{
		TypesToRestore.Reserve(OldExt->FeatureDataSlots.Num());
		for (const FAnimFeatureDataSlot& Slot : OldExt->FeatureDataSlots)
		{
			if (Slot.StructType)
			{
				TypesToRestore.Add(Slot.StructType);
			}
		}
	}

	Super::HandleObjectsReinstanced(OldToNewInstanceMap);

	if (!OldExt)
	{
		return;
	}

	// EditorPreview: Super already called InitializeAnimation → InitFeatureData (defaults only).
	// PIE/Game: Super only refreshes the proxy — Transient slots stay empty and must be rebuilt.
	const UWorld* World = GetWorld();
	const bool bDefaultsAlreadyInitialized = World && World->WorldType == EWorldType::EditorPreview;
	if (!bDefaultsAlreadyInitialized)
	{
		InitFeatureData();
	}

	for (UScriptStruct* Type : TypesToRestore)
	{
		RegisterFeatureData(Type);
	}
}
#endif

void UAnimInstance_Ext::BindSlot(FAnimFeatureDataSlot& Slot, UScriptStruct* InStruct)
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

void UAnimInstance_Ext::IndexTypeChain(UScriptStruct* InStruct, int32 SlotIndex)
{
	for (UScriptStruct* Type = InStruct; Type; Type = Cast<UScriptStruct>(Type->GetSuperStruct()))
	{
		FeatureDataIndex.Add(Type, SlotIndex);
	}
}

void UAnimInstance_Ext::RegisterFeatureData(UScriptStruct* InStruct)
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
				TEXT("AnimInstanceExt: cannot register '%s' — '%s' is already External (AnimBP mirror). "
					 "Put '%s' in DefaultFeatureDataTypes and Sync/compile the AnimBP "
					 "(Sync upgrades Base mirror to Ex and renames graph paths)."),
				*InStruct->GetName(),
				*Super->GetName(),
				*InStruct->GetName());
			UE_LOG(LogAnimInstanceExt, Error, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			return;
		}

		if (Slot.StructType && !InStruct->IsChildOf(Slot.StructType))
		{
			UE_LOG(LogAnimInstanceExt, Warning,
				TEXT("AnimInstanceExt: cannot register '%s' — slot already bound to sibling/incompatible '%s' "
					 "(shared ancestor '%s'). Same chain keeps one most-specific payload."),
				*InStruct->GetName(),
				*Slot.StructType->GetName(),
				*Super->GetName());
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

void UAnimInstance_Ext::ClearAnimNodeFunctions()
{
	AnimNodeFunctionBindings.Reset();
}

FAnimNodeFunctionBinding& UAnimInstance_Ext::RegisterAnimNodeFunction(FName AnimNodeTag)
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
		UE_LOG(LogAnimInstanceExt, Warning,
			TEXT("RegisterAnimNodeFunction: no AnimGraph node for Tag '%s' on '%s'."),
			*AnimNodeTag.ToString(), *GetClass()->GetName());
	}

	return AnimNodeFunctionBindings.FindOrAdd(NodeIndex);
}

void UAnimInstance_Ext::UnregisterAnimNodeFunction(FName AnimNodeTag)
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

FAnimNodeFunctionBinding* UAnimInstance_Ext::FindAnimNodeFunctionBinding(const FAnimNodeReference& Node)
{
	const FAnimNode_Base* NodePtr = Node.GetAnimNodePtr<FAnimNode_Base>();
	if (!NodePtr)
	{
		return nullptr;
	}

	return AnimNodeFunctionBindings.Find(NodePtr->GetNodeIndex());
}

void UAnimInstance_Ext::AnimNode_OnInitialUpdate(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (FAnimNodeFunctionBinding* Binding = FindAnimNodeFunctionBinding(Node))
	{
		Binding->OnInitialUpdate.Broadcast(Context, Node);
	}
}

void UAnimInstance_Ext::AnimNode_OnBecomeRelevant(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (FAnimNodeFunctionBinding* Binding = FindAnimNodeFunctionBinding(Node))
	{
		Binding->OnBecomeRelevant.Broadcast(Context, Node);
	}
}

void UAnimInstance_Ext::AnimNode_OnUpdate(const FAnimUpdateContext& Context, const FAnimNodeReference& Node)
{
	if (FAnimNodeFunctionBinding* Binding = FindAnimNodeFunctionBinding(Node))
	{
		Binding->OnUpdate.Broadcast(Context, Node);
	}
}
