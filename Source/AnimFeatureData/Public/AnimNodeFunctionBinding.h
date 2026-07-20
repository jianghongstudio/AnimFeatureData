// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

struct FAnimUpdateContext;
struct FAnimNodeReference;

DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnAnimNodeFunction,
	const FAnimUpdateContext& /* Context */,
	const FAnimNodeReference& /* Node */);

/** 同一 AnimGraph Tag 上的 InitialUpdate / BecomeRelevant / Update 回调。 */
struct ANIMFEATUREDATA_API FAnimNodeFunctionBinding
{
	FOnAnimNodeFunction OnInitialUpdate;
	FOnAnimNodeFunction OnBecomeRelevant;
	FOnAnimNodeFunction OnUpdate;
};
