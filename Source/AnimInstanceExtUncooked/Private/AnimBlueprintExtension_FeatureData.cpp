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
	static constexpr int32 MaxDeferredStructuralModifyRetries = 8;

	static void ScheduleDeferredStructuralModify(TWeakObjectPtr<UAnimBlueprint> WeakBP, int32 RetryCount)
	{
		if (!GEditor || RetryCount >= MaxDeferredStructuralModifyRetries)
		{
			return;
		}

		GEditor->GetTimerManager()->SetTimerForNextTick(FTimerDelegate::CreateLambda(
			[WeakBP, RetryCount]()
			{
				UAnimBlueprint* BP = WeakBP.Get();
				if (!BP)
				{
					return;
				}
				if (BP->bBeingCompiled || BP->bQueuedForCompilation)
				{
					ScheduleDeferredStructuralModify(WeakBP, RetryCount + 1);
					return;
				}
				UAnimBlueprintExtension::RequestExtension<UAnimBlueprintExtension_FeatureData>(BP);
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			}));
	}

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
			const FBPVariableDescription& VarDesc = AnimBlueprint->NewVariables[Index];
			const FName VarName = VarDesc.VarName;
			const FString VarStr = VarName.ToString();

			bool bIsFeatureDataMirror = false;
			if (VarDesc.VarType.PinCategory == UEdGraphSchema_K2::PC_Struct)
			{
				if (const UScriptStruct* Struct = Cast<UScriptStruct>(VarDesc.VarType.PinSubCategoryObject.Get()))
				{
					bIsFeatureDataMirror = FeatureDataAnimBPAccess::MakeMirrorVarName(Struct) == VarName;
				}
			}
			// 清理旧约定遗留的 AnimFeatureData_* 前缀变量
			const bool bIsLegacyPrefixedMirror =
				VarStr.StartsWith(FeatureDataAnimBPAccess::LegacyMirrorVarPrefix, ESearchCase::IgnoreCase);

			if (bIsLegacyPrefixedMirror
				|| (bIsFeatureDataMirror && !WantedWholeVars.Contains(VarName)))
			{
				AnimBlueprint->Modify();
				AnimBlueprint->NewVariables.RemoveAt(Index);
				FBlueprintEditorUtils::RemoveVariableNodes(AnimBlueprint, VarName);
				bChanged = true;
			}
		}

		const FText FeatureDataCategory = FText::FromString(TEXT("FeatureData"));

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
					NewVar.Category = FeatureDataCategory;
					NewVar.ReplicationCondition = COND_None;
					AnimBlueprint->NewVariables.Add(NewVar);
					bChanged = true;
					Index = FBlueprintEditorUtils::FindNewVariableIndex(AnimBlueprint, VarName);
				}
			}

			if (AnimBlueprint->NewVariables.IsValidIndex(Index))
			{
				FBPVariableDescription& VarDesc = AnimBlueprint->NewVariables[Index];
				const FEdGraphPinType OldVarType = VarDesc.VarType;
				const FText OldCategory = VarDesc.Category;
				const uint64 BeforeFlags = VarDesc.PropertyFlags;

				VarDesc.Category = FeatureDataCategory;
				VarDesc.VarType = StructType;
				VarDesc.PropertyFlags |= DesiredFlags;
				VarDesc.PropertyFlags &= ~ClearFlags;

				if (VarDesc.PropertyFlags != BeforeFlags
					|| VarDesc.VarType != OldVarType
					|| !VarDesc.Category.EqualTo(OldCategory))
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
			AnimBlueprintExtension_FeatureData_Private::ScheduleDeferredStructuralModify(
				AnimBlueprint, 0);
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
