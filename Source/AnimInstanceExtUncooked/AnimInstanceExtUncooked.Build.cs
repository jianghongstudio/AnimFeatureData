// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class AnimInstanceExtUncooked : ModuleRules
{
	public AnimInstanceExtUncooked(ReadOnlyTargetRules Target) : base(Target)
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
