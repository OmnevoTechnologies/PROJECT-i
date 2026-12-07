using UnrealBuildTool;

// The ship designer (step B4): the parts catalogue, the design being built, and later the ship on
// the pad, the console and the panel. Its own module, as the rules keep systems modular.
// It reaches the physics core only through ProjectIPhysics. See docs/b4-ship-designer.md.
public class ProjectIDesigner : ModuleRules
{
	public ProjectIDesigner(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ProjectIPhysics",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InputCore",
			"Json",
			"Slate",
			"SlateCore",
		});

		// Calls into the physics core library, which can report errors as C++ exceptions.
		bEnableExceptions = true;
	}
}
