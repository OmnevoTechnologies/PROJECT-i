using UnrealBuildTool;
using System.Collections.Generic;

public class ProjectITarget : TargetRules
{
	public ProjectITarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "ProjectI", "ProjectIPhysics", "ProjectIDesigner" });
	}
}
