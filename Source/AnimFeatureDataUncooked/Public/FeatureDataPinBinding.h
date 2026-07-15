// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AnimGraphNode_Base.h"

class UScriptStruct;
class FProperty;

namespace FeatureDataPinBinding
{
	ANIMFEATUREDATAUNCOOKED_API bool ApplyFeatureDataPropertyBinding(
		UAnimGraphNode_Base* AnimGraphNode,
		FName BindingName,
		UScriptStruct* Struct,
		const FProperty* Property);
}
