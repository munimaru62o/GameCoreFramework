// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

using UnrealBuildTool;

public class GameCoreFramework : ModuleRules
{
	public GameCoreFramework(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...
			}
			);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
			);
			
		
		// Modules whose headers are included from this module's Public/ headers.
		// They must be public so that dependent modules can include GCF headers without
		// having to add these modules themselves.
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"NetCore",
				"GameplayTags",
				"GameplayAbilities",
				"GameFeatures",
				"ModularGameplay",
				"ModularGameplayActors",
				"EnhancedInput",
				"DeveloperSettings",
				"AIModule",
				"CommonUI",
				"CommonGame",
				"CommonLoadingScreen",
				"GameSubtitles",
				"UIExtension",
				"GameplayMessageRuntime",
				"ChaosVehicles",
				"PhysicsCore",
				"Chaos",
				"Mover",
			}
			);


		// Modules used only from Private/ sources.
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				"Projects",
				"CommonUser",
				"CommonInput",
				"UMG",
				"CoreOnline",
				"OnlineSubsystem",
				"OnlineSubsystemUtils",
				"AudioMixer",
				"EngineSettings",
				"GameplayTasks",
				"ApplicationCore",
				"AnimGraphRuntime",
			}
			);
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);

		// Module-local switches inherited from Lyra. Only referenced from this module's Private/ sources
		// (GCFGameInstance.cpp / GCFPlayerController.cpp), so they must not leak into dependent modules.
		PrivateDefinitions.Add("UE_WITH_DTLS=0");
		PrivateDefinitions.Add("USING_CHEAT_MANAGER=0");
    }
}
