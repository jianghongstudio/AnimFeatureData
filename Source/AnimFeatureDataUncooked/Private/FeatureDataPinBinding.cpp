// Copyright Epic Games, Inc. All Rights Reserved.

#include "FeatureDataPinBinding.h"

#include "AnimBlueprintExtension_FeatureData.h"
#include "AnimBlueprintExtension_PropertyAccess.h"
#include "AnimGraphNodeBinding.h"
#include "Animation/AnimBlueprint.h"
#include "FeatureDataAnimBPAccess.h"
#include "UObject/UnrealType.h"

bool FeatureDataPinBinding::ApplyFeatureDataPropertyBinding(
	UAnimGraphNode_Base* AnimGraphNode,
	FName BindingName,
	UScriptStruct* Struct,
	const FProperty* Property)
{
	if (!AnimGraphNode || BindingName.IsNone() || !Struct || !Property)
	{
		return false;
	}

	UAnimBlueprint* AnimBlueprint = AnimGraphNode->GetTypedOuter<UAnimBlueprint>();
	if (!AnimBlueprint || !UAnimBlueprintExtension_FeatureData::SyncFeatureDataVariables(AnimBlueprint))
	{
		return false;
	}

	UAnimGraphNodeBinding* BindingObj = AnimGraphNode->GetMutableBinding();
	if (!BindingObj)
	{
		return false;
	}

	FMapProperty* MapProperty = FindFProperty<FMapProperty>(BindingObj->GetClass(), TEXT("PropertyBindings"));
	if (!MapProperty)
	{
		return false;
	}

	const TArray<FString> PropertyPath = FeatureDataAnimBPAccess::MakeMirrorPropertyPath(Struct, Property);
	if (PropertyPath.Num() < 2)
	{
		return false;
	}

	AnimGraphNode->Modify();
	BindingObj->Modify();

	if (UEdGraphPin* Pin = AnimGraphNode->FindPin(BindingName))
	{
		Pin->BreakAllPinLinks();
	}

	void* MapPtr = MapProperty->ContainerPtrToValuePtr<void>(BindingObj);
	FScriptMapHelper MapHelper(MapProperty, MapPtr);

	FName Key = BindingName;
	int32 Index = MapHelper.FindMapIndexWithKey(&Key);
	if (Index == INDEX_NONE)
	{
		Index = MapHelper.AddDefaultValue_Invalid_NeedsRehash();
		*reinterpret_cast<FName*>(MapHelper.GetKeyPtr(Index)) = Key;
		MapHelper.Rehash();
		Index = MapHelper.FindMapIndexWithKey(&Key);
	}

	if (Index == INDEX_NONE)
	{
		return false;
	}

	const FText PathLabel = FText::Format(
		NSLOCTEXT("FeatureDataPinBinding", "PathFmt", "FeatureData | {0} | {1}"),
		FText::FromName(Struct->GetFName()),
		FText::FromName(Property->GetFName()));

	FAnimGraphNodePropertyBinding* PropertyBinding =
		reinterpret_cast<FAnimGraphNodePropertyBinding*>(MapHelper.GetValuePtr(Index));
	PropertyBinding->PropertyName = BindingName;
	PropertyBinding->PropertyPath = PropertyPath;
	PropertyBinding->PathAsText = PathLabel;
	PropertyBinding->Type = EAnimGraphNodePropertyBindingType::Property;
	PropertyBinding->bIsBound = true;
	PropertyBinding->ContextId = UAnimBlueprintExtension_PropertyAccess::ContextId_UnBatched_ThreadSafe;
	PropertyBinding->ArrayIndex = INDEX_NONE;
	PropertyBinding->bIsPromotion = false;
	PropertyBinding->bOnlyUpdateWhenActive = false;
	PropertyBinding->CompiledContext = FText::GetEmpty();
	PropertyBinding->CompiledContextDesc = FText::GetEmpty();

	if (UEdGraphPin* Pin = AnimGraphNode->FindPin(BindingName))
	{
		PropertyBinding->PinType = Pin->PinType;
	}

	AnimGraphNode->ReconstructNode();
	return true;
}
