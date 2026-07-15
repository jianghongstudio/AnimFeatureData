// Copyright Epic Games, Inc. All Rights Reserved.

using System.IO;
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
				"AnimFeatureData",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"InputCore",
				"BlueprintGraph",
				"UnrealEd",
				"GraphEditor",
				"KismetCompiler",
				"PropertyAccessEditor",
				"ToolMenus",
			}
		);

		PrivateIncludePaths.AddRange(
			new string[]
			{
				Path.Combine(EngineDirectory, "Source/Editor/AnimGraph/Internal"),
			}
		);
	}
}
