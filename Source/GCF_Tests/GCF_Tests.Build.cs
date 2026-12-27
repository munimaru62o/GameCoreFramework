// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using UnrealBuildTool;

/** Automation tests for GameCoreFramework. Not included in Shipping builds. See GCFTestPawns.h for details. */
public class GCF_Tests : ModuleRules
{
	public GCF_Tests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule",
			"Core",
			"CoreUObject",
			"Engine",
			"EnhancedInput",
			"GameCoreFramework",
			"GCFCombat",
			"GCFInteraction",
			"GCFMover",
			"GameplayAbilities",
			"GameplayMessageRuntime",
			"GameplayTags",
			"ModularGameplay",
			"Mover",
			"Projects",
			"UMG",
		});
	}
}
