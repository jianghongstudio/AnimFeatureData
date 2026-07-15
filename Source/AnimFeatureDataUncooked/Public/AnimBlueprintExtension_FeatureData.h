// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AnimBlueprintExtension.h"
#include "AnimBlueprintExtension_FeatureData.generated.h"

class UAnimBlueprint;
class IAnimBlueprintCompilerCreationContext;

/** AnimBP 扩展：按 DefaultFeatureDataTypes 同步整包 FeatureData 变量（无 AnimSubsystem）。 */
UCLASS()
class ANIMFEATUREDATAUNCOOKED_API UAnimBlueprintExtension_FeatureData : public UAnimBlueprintExtension
{
	GENERATED_BODY()

public:
	/**
	 * 按 DefaultFeatureDataTypes 增删 AnimFeatureData_* 整包变量。
	 * @param TypesOverride 若非空则用这份列表，否则从 GeneratedClass CDO 读取。
	 */
	static UAnimBlueprintExtension_FeatureData* SyncFeatureDataVariables(
		UAnimBlueprint* AnimBlueprint,
		const TArray<TObjectPtr<UScriptStruct>>* TypesOverride = nullptr);

protected:
	virtual void HandleBeginCompilation(IAnimBlueprintCompilerCreationContext& InCreationContext) override;
};
