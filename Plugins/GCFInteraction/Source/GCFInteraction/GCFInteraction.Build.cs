// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using UnrealBuildTool;

public class GCFInteraction : ModuleRules
{
	public GCFInteraction(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		// Modules whose headers are included from this module's Public/ headers.
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"GameplayAbilities",
				"GameplayTags",
				"GameplayMessageRuntime",
				"ModularGameplay",
				"GameCoreFramework",
			}
			);

		// Modules used only from Private/ sources.
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"GameplayTasks",
			}
			);
	}
}
