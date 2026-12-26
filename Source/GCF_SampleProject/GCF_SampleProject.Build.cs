// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GCF_SampleProject : ModuleRules
{
	public GCF_SampleProject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		// Depend on GameCoreFramework and its add-on plugins as a plugin consumer would.
		// Do NOT add GCF's own dependencies (GameplayAbilities, ModularGameplay, etc.) here:
		// they must be propagated through GCF's PublicDependencyModuleNames.
		// GCFHeaderCompileTest.cpp verifies this by including every GCF public header.
		PrivateDependencyModuleNames.AddRange(new string[] { "GameCoreFramework", "GCFCombat", "GCFInteraction", "GCFMover", "GCFVehicles" });

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
