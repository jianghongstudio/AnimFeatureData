// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimBlueprintExtension_FeatureData.h"

#include "FeatureDataAnimBPAccess.h"
#include "Animation/AnimBlueprint.h"
#include "EdGraphSchema_K2.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimBlueprintExtension_FeatureData)

namespace AnimBlueprintExtension_FeatureData_Private
{
	static bool SyncNewVariables(
		UAnimBlueprint* AnimBlueprint,
		const TArray<TObjectPtr<UScriptStruct>>* TypesOverride)
	{
		const TArray<TObjectPtr<UScriptStruct>>* Types = TypesOverride
			? TypesOverride
			: FeatureDataAnimBPAccess::GetDefaultFeatureDataTypes(AnimBlueprint);
		if (!Types)
		{
			return false;
		}

		bool bChanged = false;

		TSet<FName> WantedWholeVars;
		for (UScriptStruct* Struct : *Types)
		{
			if (!Struct)
			{
				continue;
			}
			const FName Name = FeatureDataAnimBPAccess::MakeMirrorVarName(Struct);
			if (!Name.IsNone())
			{
				WantedWholeVars.Add(Name);
			}
		}

		for (int32 Index = AnimBlueprint->NewVariables.Num() - 1; Index >= 0; --Index)
		{
			const FName VarName = AnimBlueprint->NewVariables[Index].VarName;
			const FString VarStr = VarName.ToString();

			const bool bIsFeatureDataMirror =
				VarStr.StartsWith(FeatureDataAnimBPAccess::MirrorVarPrefix, ESearchCase::IgnoreCase);
			const bool bIsLegacySharedMemoryMirror =
				VarStr.StartsWith(TEXT("AnimSharedMemory_"), ESearchCase::IgnoreCase);

			if ((bIsFeatureDataMirror && !WantedWholeVars.Contains(VarName)) || bIsLegacySharedMemoryMirror)
			{
				AnimBlueprint->Modify();
				AnimBlueprint->NewVariables.RemoveAt(Index);
				FBlueprintEditorUtils::RemoveVariableNodes(AnimBlueprint, VarName);
				bChanged = true;
			}
		}

		for (UScriptStruct* Struct : *Types)
		{
			if (!Struct)
			{
				continue;
			}
			const FName VarName = FeatureDataAnimBPAccess::MakeMirrorVarName(Struct);
			if (VarName.IsNone())
			{
				continue;
			}

			FEdGraphPinType StructType;
			StructType.PinCategory = UEdGraphSchema_K2::PC_Struct;
			StructType.PinSubCategoryObject = Struct;

			const uint64 DesiredFlags = CPF_Edit | CPF_BlueprintVisible;
			const uint64 ClearFlags = CPF_EditConst | CPF_BlueprintReadOnly | CPF_DisableEditOnInstance;

			int32 Index = FBlueprintEditorUtils::FindNewVariableIndex(AnimBlueprint, VarName);
			if (Index == INDEX_NONE)
			{
				TSet<FName> CurrentVars;
				FBlueprintEditorUtils::GetClassVariableList(AnimBlueprint, CurrentVars);
				if (!CurrentVars.Contains(VarName))
				{
					AnimBlueprint->Modify();

					FBPVariableDescription NewVar;
					NewVar.VarName = VarName;
					NewVar.VarGuid = FGuid::NewGuid();
					NewVar.FriendlyName = FName::NameToDisplayString(VarName.ToString(), false);
					NewVar.VarType = StructType;
					NewVar.PropertyFlags |= DesiredFlags;
					NewVar.PropertyFlags &= ~ClearFlags;
					NewVar.Category = FText::FromString(TEXT("FeatureData"));
					NewVar.ReplicationCondition = COND_None;
					AnimBlueprint->NewVariables.Add(NewVar);
					bChanged = true;
					Index = FBlueprintEditorUtils::FindNewVariableIndex(AnimBlueprint, VarName);
				}
			}

			if (AnimBlueprint->NewVariables.IsValidIndex(Index))
			{
				FBPVariableDescription& VarDesc = AnimBlueprint->NewVariables[Index];
				VarDesc.Category = FText::FromString(TEXT("FeatureData"));
				VarDesc.VarType = StructType;
				const uint64 Before = VarDesc.PropertyFlags;
				VarDesc.PropertyFlags |= DesiredFlags;
				VarDesc.PropertyFlags &= ~ClearFlags;
				if (VarDesc.PropertyFlags != Before)
				{
					bChanged = true;
				}
			}
		}

		return bChanged;
	}
}

UAnimBlueprintExtension_FeatureData* UAnimBlueprintExtension_FeatureData::SyncFeatureDataVariables(
	UAnimBlueprint* AnimBlueprint,
	const TArray<TObjectPtr<UScriptStruct>>* TypesOverride)
{
	if (!AnimBlueprint)
	{
		return nullptr;
	}

	const bool bChanged = AnimBlueprintExtension_FeatureData_Private::SyncNewVariables(
		AnimBlueprint, TypesOverride);

	if (bChanged)
	{
		if (!AnimBlueprint->bBeingCompiled && !AnimBlueprint->bQueuedForCompilation)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(AnimBlueprint);
		}
		else if (GEditor)
		{
			TWeakObjectPtr<UAnimBlueprint> WeakBP(AnimBlueprint);
			GEditor->GetTimerManager()->SetTimerForNextTick(FTimerDelegate::CreateLambda([WeakBP]()
			{
				UAnimBlueprint* BP = WeakBP.Get();
				if (!BP || BP->bBeingCompiled || BP->bQueuedForCompilation)
				{
					return;
				}
				RequestExtension<UAnimBlueprintExtension_FeatureData>(BP);
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			}));
		}
	}

	if (!AnimBlueprint->bBeingCompiled)
	{
		return RequestExtension<UAnimBlueprintExtension_FeatureData>(AnimBlueprint);
	}
	return FindExtension<UAnimBlueprintExtension_FeatureData>(AnimBlueprint);
}

void UAnimBlueprintExtension_FeatureData::HandleBeginCompilation(
	IAnimBlueprintCompilerCreationContext& InCreationContext)
{
	if (UAnimBlueprint* AnimBlueprint = GetAnimBlueprint())
	{
		AnimBlueprintExtension_FeatureData_Private::SyncNewVariables(AnimBlueprint, nullptr);
	}
}
