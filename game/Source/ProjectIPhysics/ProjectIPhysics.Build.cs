using System.IO;
using UnrealBuildTool;

// The game's link to the physics core (../physics-core). Holds the one thin adapter that converts
// units and axes. No flight maths here: the core does all of it.
//
// The core is linked as a prebuilt library, made by Tools/BuildPhysicsCore.bat, so it keeps its
// own strict floating-point settings. See docs/b3-physics-adapter.md.
public class ProjectIPhysics : ModuleRules
{
	public ProjectIPhysics(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});

		// ModuleDirectory is game/Source/ProjectIPhysics.
		string GameDir = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", ".."));
		string CoreIncludeDir = Path.GetFullPath(Path.Combine(GameDir, "..", "physics-core", "include"));
		string CoreLibrary = Path.Combine(GameDir, "ThirdParty", "PhysicsCore", "Win64", "physics_core.lib");

		if (!File.Exists(CoreLibrary))
		{
			throw new BuildException(
				"The physics core library is missing: " + CoreLibrary +
				". Run game\\Tools\\BuildPhysicsCore.bat once, then build again.");
		}

		PublicSystemIncludePaths.Add(CoreIncludeDir);
		PublicAdditionalLibraries.Add(CoreLibrary);

		// The core reports bad ship or plan files by throwing C++ exceptions. Unreal turns
		// exceptions off by default; this module catches them where it calls the core.
		bEnableExceptions = true;
	}
}
