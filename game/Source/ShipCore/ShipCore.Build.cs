using UnrealBuildTool;

// ShipCore holds the ship physics as plain C++ with no Unreal types, so the same code can be
// unit-tested outside the engine (see Tests/ShipCoreTests) and reused by server-side tools.
public class ShipCore : ModuleRules
{
	public ShipCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
	}
}
