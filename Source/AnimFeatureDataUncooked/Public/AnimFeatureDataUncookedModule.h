// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FFeatureDataPropertyAccessBinding;

class FAnimFeatureDataUncookedModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void HandleBlueprintPreCompile(UBlueprint* Blueprint);
	void HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& PropertyChangedEvent);

	TUniquePtr<FFeatureDataPropertyAccessBinding> FeatureDataPropertyAccessBinding;
	FDelegateHandle BlueprintPreCompileHandle;
	FDelegateHandle ObjectPropertyChangedHandle;
};
