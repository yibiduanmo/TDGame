// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TDGame : ModuleRules
{
	public TDGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"TDGame",
			"TDGame/Vitals",
			"TDGame/Variant_Platforming",
			"TDGame/Variant_Platforming/Animation",
			"TDGame/Variant_Combat",
			"TDGame/Variant_Combat/AI",
			"TDGame/Variant_Combat/Animation",
			"TDGame/Variant_Combat/Gameplay",
			"TDGame/Variant_Combat/Interfaces",
			"TDGame/Variant_Combat/UI",
			"TDGame/Variant_SideScrolling",
			"TDGame/Variant_SideScrolling/AI",
			"TDGame/Variant_SideScrolling/Gameplay",
			"TDGame/Variant_SideScrolling/Interfaces",
			"TDGame/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
