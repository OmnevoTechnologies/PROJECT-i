using UnrealBuildTool;
using System.Collections.Generic;

public class ProjectIEditorTarget : TargetRules
{
	public ProjectIEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "ProjectI", "ProjectIPhysics", "ProjectIDesigner" });
	}
}
