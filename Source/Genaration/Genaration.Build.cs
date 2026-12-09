// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Genaration : ModuleRules
{
	public Genaration(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"ProceduralMeshComponent",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Genaration",
			"Genaration/Variant_Platforming",
			"Genaration/Variant_Platforming/Animation",
			"Genaration/Variant_Combat",
			"Genaration/Variant_Combat/AI",
			"Genaration/Variant_Combat/Animation",
			"Genaration/Variant_Combat/Gameplay",
			"Genaration/Variant_Combat/Interfaces",
			"Genaration/Variant_Combat/UI",
			"Genaration/Variant_SideScrolling",
			"Genaration/Variant_SideScrolling/AI",
			"Genaration/Variant_SideScrolling/Gameplay",
			"Genaration/Variant_SideScrolling/Interfaces",
			"Genaration/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
