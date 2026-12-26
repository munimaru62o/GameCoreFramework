// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class GCF_SampleProjectEditorTarget : TargetRules
{
	public GCF_SampleProjectEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;

        DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("GCF_SampleProject");

		// Build-only link test. Not listed in the .uproject, so it is never loaded.
		ExtraModuleNames.Add("GCF_InheritanceLinkTest");
	}
}
