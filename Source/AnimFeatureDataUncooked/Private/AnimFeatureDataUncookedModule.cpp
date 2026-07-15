// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimFeatureDataUncookedModule.h"

#include "AnimBlueprintExtension_FeatureData.h"
#include "AnimFeatureDataInterface.h"
#include "Animation/AnimBlueprint.h"
#include "Editor.h"
#include "Features/IModularFeatures.h"
#include "Misc/CoreDelegates.h"
#include "FeatureDataAnimBPAccess.h"
#include "FeatureDataPropertyAccessBinding.h"
#include "UObject/UObjectGlobals.h"

#define LOCTEXT_NAMESPACE "FAnimFeatureDataUncookedModule"

void FAnimFeatureDataUncookedModule::StartupModule()
{
	FeatureDataPropertyAccessBinding = MakeUnique<FFeatureDataPropertyAccessBinding>();
	IModularFeatures::Get().RegisterModularFeature(
		TEXT("PropertyAccessBlueprintBinding"),
		FeatureDataPropertyAccessBinding.Get());

	auto BindPreCompile = [this]()
	{
		if (GEditor && !BlueprintPreCompileHandle.IsValid())
		{
			BlueprintPreCompileHandle = GEditor->OnBlueprintPreCompile().AddRaw(
				this, &FAnimFeatureDataUncookedModule::HandleBlueprintPreCompile);
		}
	};

	if (GEditor)
	{
		BindPreCompile();
	}
	else
	{
		FCoreDelegates::OnPostEngineInit.AddLambda(BindPreCompile);
	}

	ObjectPropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddRaw(
		this, &FAnimFeatureDataUncookedModule::HandleObjectPropertyChanged);
}

void FAnimFeatureDataUncookedModule::ShutdownModule()
{
	if (ObjectPropertyChangedHandle.IsValid())
	{
		FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ObjectPropertyChangedHandle);
		ObjectPropertyChangedHandle.Reset();
	}

	if (BlueprintPreCompileHandle.IsValid() && GEditor)
	{
		GEditor->OnBlueprintPreCompile().Remove(BlueprintPreCompileHandle);
		BlueprintPreCompileHandle.Reset();
	}

	if (FeatureDataPropertyAccessBinding)
	{
		IModularFeatures::Get().UnregisterModularFeature(
			TEXT("PropertyAccessBlueprintBinding"),
			FeatureDataPropertyAccessBinding.Get());
		FeatureDataPropertyAccessBinding.Reset();
	}
}

void FAnimFeatureDataUncookedModule::HandleBlueprintPreCompile(UBlueprint* Blueprint)
{
	UAnimBlueprint* AnimBlueprint = Cast<UAnimBlueprint>(Blueprint);
	if (!AnimBlueprint)
	{
		return;
	}
	if (!FeatureDataAnimBPAccess::GetDefaultFeatureDataTypes(AnimBlueprint))
	{
		return;
	}
	UAnimBlueprintExtension_FeatureData::SyncFeatureDataVariables(AnimBlueprint);
}

void FAnimFeatureDataUncookedModule::HandleObjectPropertyChanged(
	UObject* Object,
	FPropertyChangedEvent& PropertyChangedEvent)
{
	if (!Object || !PropertyChangedEvent.Property)
	{
		return;
	}

	const FName PropName = PropertyChangedEvent.GetPropertyName();
	const FName MemberName = PropertyChangedEvent.MemberProperty
		? PropertyChangedEvent.MemberProperty->GetFName()
		: NAME_None;
	if (PropName != FeatureDataAnimBPAccess::DefaultFeatureDataTypesPropName
		&& MemberName != FeatureDataAnimBPAccess::DefaultFeatureDataTypesPropName)
	{
		return;
	}

	if (!Cast<IAnimFeatureDataInterface>(Object))
	{
		return;
	}

	UClass* Class = Object->GetClass();
	UAnimBlueprint* AnimBlueprint = Class ? Cast<UAnimBlueprint>(Class->ClassGeneratedBy) : nullptr;
	if (!AnimBlueprint || AnimBlueprint->bBeingCompiled || AnimBlueprint->bQueuedForCompilation)
	{
		return;
	}

	const TArray<TObjectPtr<UScriptStruct>>* Types =
		FeatureDataAnimBPAccess::TryGetDefaultFeatureDataTypesFromObject(Object);
	UAnimBlueprintExtension_FeatureData::SyncFeatureDataVariables(AnimBlueprint, Types);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FAnimFeatureDataUncookedModule, AnimFeatureDataUncooked)
