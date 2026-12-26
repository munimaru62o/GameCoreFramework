// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using UnrealBuildTool;

/** Build-only module. See GCFInheritanceLinkTest.h for details. */
public class GCF_InheritanceLinkTest : ModuleRules
{
	public GCF_InheritanceLinkTest(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Subclassing a GCF class also links against the engine modules that its base classes come from.
		// Unlike includes, these are not propagated through GCF's PublicDependencyModuleNames.
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameCoreFramework",
			"GCFCombat",
			"GCFInteraction",
			"GCFMover",
			"GCFVehicles",
			"AIModule",
			"Chaos",
			"ChaosVehicles",
			"CommonGame",
			"CommonUI",
			"DeveloperSettings",
			"EnhancedInput",
			"GameFeatures",
			"GameplayAbilities",
			"GameplayMessageRuntime",
			"GameplayTags",
			"GameplayTasks",
			"ModularGameplay",
			"ModularGameplayActors",
			"Mover",
			"NetCore",
			"PhysicsCore",
			"Slate",
			"SlateCore",
			"UIExtension",
			"UMG",
		});
	}
}
