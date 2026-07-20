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

	static bool IsFeatureDataMirrorVar(const FBPVariableDescription& VarDesc)
	{
		if (VarDesc.VarType.PinCategory != UEdGraphSchema_K2::PC_Struct)
		{
			return false;
		}
		const UScriptStruct* Struct = Cast<UScriptStruct>(VarDesc.VarType.PinSubCategoryObject.Get());
		if (!Struct)
		{
			return false;
		}
		return FeatureDataAnimBPAccess::MakeMirrorVarName(Struct) == VarDesc.VarName;
	}

	static bool IsSuperOf(const UScriptStruct* Candidate, const UScriptStruct* Derived)
	{
		if (!Candidate || !Derived || Candidate == Derived)
		{
			return false;
		}
		for (const UStruct* Super = Derived->GetSuperStruct(); Super; Super = Super->GetSuperStruct())
		{
			if (Super == Candidate)
			{
				return true;
			}
		}
		return false;
	}

	/** Find NewVariables index for Ex: exact name, Base-typed mirror, or Base-named mirror. */
	static int32 FindUpgradeCandidateIndex(UAnimBlueprint* AnimBlueprint, UScriptStruct* Ex)
	{
		const FName ExName = FeatureDataAnimBPAccess::MakeMirrorVarName(Ex);
		if (ExName.IsNone())
		{
			return INDEX_NONE;
		}

		const int32 ExactIndex = FBlueprintEditorUtils::FindNewVariableIndex(AnimBlueprint, ExName);
		if (ExactIndex != INDEX_NONE)
		{
			return ExactIndex;
		}

		for (int32 Index = 0; Index < AnimBlueprint->NewVariables.Num(); ++Index)
		{
			const FBPVariableDescription& VarDesc = AnimBlueprint->NewVariables[Index];
			if (VarDesc.VarType.PinCategory != UEdGraphSchema_K2::PC_Struct)
			{
				continue;
			}
			const UScriptStruct* VarStruct = Cast<UScriptStruct>(VarDesc.VarType.PinSubCategoryObject.Get());
			if (!VarStruct)
			{
				continue;
			}

			if (IsSuperOf(VarStruct, Ex))
			{
				return Index;
			}

			if (FeatureDataAnimBPAccess::MakeMirrorVarName(VarStruct) == VarDesc.VarName)
			{
				for (UScriptStruct* Super = Cast<UScriptStruct>(Ex->GetSuperStruct());
					 Super;
					 Super = Cast<UScriptStruct>(Super->GetSuperStruct()))
				{
					if (VarDesc.VarName == FeatureDataAnimBPAccess::MakeMirrorVarName(Super))
					{
						return Index;
					}
				}
			}
		}

		return INDEX_NONE;
	}

	static void ApplyMirrorVarFlagsAndType(FBPVariableDescription& VarDesc, UScriptStruct* Struct)
	{
		FEdGraphPinType StructType;
		StructType.PinCategory = UEdGraphSchema_K2::PC_Struct;
		StructType.PinSubCategoryObject = Struct;

		constexpr uint64 DesiredFlags = CPF_Edit | CPF_BlueprintVisible;
		constexpr uint64 ClearFlags = CPF_EditConst | CPF_BlueprintReadOnly | CPF_DisableEditOnInstance;

		VarDesc.Category = FText::FromString(TEXT("FeatureData"));
		VarDesc.VarType = StructType;
		VarDesc.PropertyFlags |= DesiredFlags;
		VarDesc.PropertyFlags &= ~ClearFlags;
		VarDesc.FriendlyName = FName::NameToDisplayString(
			FeatureDataAnimBPAccess::MakeMirrorVarName(Struct).ToString(), false);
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

		// 1) Upgrade Base mirrors → Ex (retype + rename graph paths)
		for (UScriptStruct* Ex : *Types)
		{
			if (!Ex)
			{
				continue;
			}
			const FName ExName = FeatureDataAnimBPAccess::MakeMirrorVarName(Ex);
			if (ExName.IsNone())
			{
				continue;
			}

			const int32 CandidateIndex = FindUpgradeCandidateIndex(AnimBlueprint, Ex);
			if (CandidateIndex == INDEX_NONE)
			{
				continue;
			}

			FBPVariableDescription& VarDesc = AnimBlueprint->NewVariables[CandidateIndex];
			const FName OldName = VarDesc.VarName;
			const UScriptStruct* OldStruct = Cast<UScriptStruct>(VarDesc.VarType.PinSubCategoryObject.Get());
			const bool bNeedsRetype = OldStruct != Ex;
			const bool bNeedsRename = OldName != ExName;

			if (!bNeedsRetype && !bNeedsRename)
			{
				const FEdGraphPinType OldVarType = VarDesc.VarType;
				const FText OldCategory = VarDesc.Category;
				const uint64 BeforeFlags = VarDesc.PropertyFlags;
				ApplyMirrorVarFlagsAndType(VarDesc, Ex);
				if (VarDesc.PropertyFlags != BeforeFlags
					|| VarDesc.VarType != OldVarType
					|| !VarDesc.Category.EqualTo(OldCategory))
				{
					AnimBlueprint->Modify();
					bChanged = true;
				}
				continue;
			}

			AnimBlueprint->Modify();

			if (bNeedsRetype)
			{
				ApplyMirrorVarFlagsAndType(VarDesc, Ex);
			}
			if (bNeedsRename)
			{
				// Retype first so RenameMemberVariable sees the updated NewVariables entry.
				FBlueprintEditorUtils::RenameMemberVariable(AnimBlueprint, OldName, ExName);
			}
			bChanged = true;
		}

		// Refresh Wanted after possible renames (indices may have shifted; names are authoritative)
		WantedWholeVars.Reset();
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

		// 2) Delete FeatureData mirrors not in Wanted
		for (int32 Index = AnimBlueprint->NewVariables.Num() - 1; Index >= 0; --Index)
		{
			const FBPVariableDescription& VarDesc = AnimBlueprint->NewVariables[Index];
			if (!IsFeatureDataMirrorVar(VarDesc))
			{
				continue;
			}
			if (WantedWholeVars.Contains(VarDesc.VarName))
			{
				continue;
			}

			AnimBlueprint->Modify();
			const FName VarName = VarDesc.VarName;
			AnimBlueprint->NewVariables.RemoveAt(Index);
			FBlueprintEditorUtils::RemoveVariableNodes(AnimBlueprint, VarName);
			bChanged = true;
		}

		// 3) Add missing Wanted mirrors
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
					ApplyMirrorVarFlagsAndType(NewVar, Struct);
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

				ApplyMirrorVarFlagsAndType(VarDesc, Struct);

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
