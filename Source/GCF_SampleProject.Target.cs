// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class GCF_SampleProjectTarget : TargetRules
{
	public GCF_SampleProjectTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("GCF_SampleProject");

		// Non-unity build for include checks. Use this instead of -DisableUnity: with an installed engine,
		// that option makes UBT look for its caches in the wrong folder and rebuild everything every time.
		if (Target.Arguments != null && Target.Arguments.HasOption("-GCFNonUnity"))
		{
			bUseUnityBuild = false;
		}
	}
}
