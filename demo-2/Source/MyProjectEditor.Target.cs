// ============================================================================
// MyProjectEditor.Target.cs — Unreal Editor Build Target
// Configures UnrealBuildTool when compiling UnrealEditor-MyProject.dll for UE5.
// ============================================================================
using UnrealBuildTool;
using System.Collections.Generic;

public class MyProjectEditorTarget : TargetRules
{
	public MyProjectEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MyProject");
	}
}
