// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "IPropertyAccessBlueprintBinding.h"
#include "Templates/SharedPointer.h"

class FExtender;

/** Transition Result Pin Binding：FeatureData | Struct | Field。 */
class FFeatureDataPropertyAccessBinding : public IPropertyAccessBlueprintBinding
{
public:
	virtual bool CanBindToContext(const FContext& InContext) const override;
	virtual TSharedPtr<FExtender> MakeBindingMenuExtender(const FContext& InContext, const FBindingMenuArgs& InArgs) const override;
};
