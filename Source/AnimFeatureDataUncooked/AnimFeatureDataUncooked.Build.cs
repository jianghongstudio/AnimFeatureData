// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class AnimFeatureDataUncooked : ModuleRules
{
	public AnimFeatureDataUncooked(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"AnimGraph",
				"AnimInstanceExt",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"BlueprintGraph",
				"UnrealEd",
				"KismetCompiler",
			}
		);
	}
}
