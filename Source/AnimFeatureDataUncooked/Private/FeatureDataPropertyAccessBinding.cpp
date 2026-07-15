// Copyright Epic Games, Inc. All Rights Reserved.

#include "FeatureDataPropertyAccessBinding.h"

#include "AnimGraphNode_Base.h"
#include "Animation/AnimBlueprint.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/MultiBox/MultiBoxExtender.h"
#include "ScopedTransaction.h"
#include "FeatureDataAnimBPAccess.h"
#include "FeatureDataPinBinding.h"
#include "Textures/SlateIcon.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "FFeatureDataPropertyAccessBinding"

bool FFeatureDataPropertyAccessBinding::CanBindToContext(const FContext& InContext) const
{
	if (!InContext.Blueprint || !InContext.Blueprint->IsA<UAnimBlueprint>())
	{
		return false;
	}
	if (!InContext.Pin || !Cast<UAnimGraphNode_Base>(InContext.Node))
	{
		return false;
	}
	const UAnimBlueprint* AnimBP = CastChecked<UAnimBlueprint>(InContext.Blueprint);
	const TArray<TObjectPtr<UScriptStruct>>* Types = FeatureDataAnimBPAccess::GetDefaultFeatureDataTypes(AnimBP);
	return Types && Types->Num() > 0;
}

TSharedPtr<FExtender> FFeatureDataPropertyAccessBinding::MakeBindingMenuExtender(
	const FContext& InContext,
	const FBindingMenuArgs& /*InArgs*/) const
{
	if (!CanBindToContext(InContext))
	{
		return nullptr;
	}

	UAnimGraphNode_Base* AnimGraphNode = const_cast<UAnimGraphNode_Base*>(CastChecked<UAnimGraphNode_Base>(InContext.Node));
	const FName BindingName = InContext.Pin->GetFName();
	const UAnimBlueprint* AnimBP = CastChecked<UAnimBlueprint>(InContext.Blueprint);
	const FEdGraphPinType PinType = InContext.Pin->PinType;
	const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

	TSharedPtr<FExtender> Extender = MakeShared<FExtender>();
	Extender->AddMenuExtension(
		"BindingActions",
		EExtensionHook::Before,
		nullptr,
		FMenuExtensionDelegate::CreateLambda([AnimGraphNode, BindingName, AnimBP, PinType, Schema](FMenuBuilder& MenuBuilder)
		{
			FeatureDataAnimBPAccess::ForEachDefaultFeatureDataBindableProperty(
				AnimBP,
				[&MenuBuilder, AnimGraphNode, BindingName, &PinType, Schema](UScriptStruct* Struct, const FProperty* Prop)
				{
					FEdGraphPinType PropPinType;
					if (!Schema->ConvertPropertyToPinType(Prop, PropPinType))
					{
						return;
					}
					if (PropPinType.PinCategory != PinType.PinCategory)
					{
						return;
					}
					if (PinType.PinCategory == UEdGraphSchema_K2::PC_Struct
						&& PropPinType.PinSubCategoryObject != PinType.PinSubCategoryObject)
					{
						return;
					}

					MenuBuilder.AddMenuEntry(
						FText::Format(
							LOCTEXT("EntryFmt", "{0} | {1}"),
							FText::FromName(Struct->GetFName()),
							FText::FromName(Prop->GetFName())),
						LOCTEXT("EntryTooltip", "Bind to field inside FeatureData struct mirror."),
						FSlateIcon(),
						FUIAction(FExecuteAction::CreateLambda([AnimGraphNode, BindingName, Struct, Prop]()
						{
							FScopedTransaction Transaction(LOCTEXT("BindTxn", "Bind FeatureData"));
							FeatureDataPinBinding::ApplyFeatureDataPropertyBinding(
								AnimGraphNode, BindingName, Struct, Prop);
						})));
				});
		}));

	return Extender;
}

#undef LOCTEXT_NAMESPACE
