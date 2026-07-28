// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class AnimInstanceExt : ModuleRules
{
	public AnimInstanceExt(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject", // FInstancedStruct (ex-StructUtils, inlined since UE 5.5)
				"Engine",
				"AnimGraphRuntime",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
			}
		);
	}
}
