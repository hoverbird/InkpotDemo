using UnrealBuildTool;

public class InkpotDemoEditor : ModuleRules
{
	public InkpotDemoEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"Inkpot",
				"InkpotEditor",
				"InputCore",
			});

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"AssetRegistry",
				"Json",
				"MessageLog",
				"Slate",
				"SlateCore",
				"ToolMenus",
				"UnrealEd",
			});
	}
}
