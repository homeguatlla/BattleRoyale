// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BattleRoyale : ModuleRules
{
	public BattleRoyale(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseRTTI = true;
		
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"HeadMountedDisplay",
			//online subsystem
			"OnlineSubsystem",
			//"OnlineSubsystemUtils",
			//"OnlineSubsystemSteam",
			//GAS
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			//HUD
			"UMG",
			"MultiplayerSessions",
			//For inventory custom net replication
			"NetCore",
			"FunctionalTesting",
			//Enhanced input
			"EnhancedInput"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AnimGraphRuntime",
			//Project version shown in the main menu
			"EngineSettings",
			//Visor HUD prototype (rounded brushes, retainer, widget component)
			"Slate",
			"SlateCore"
		});

		DynamicallyLoadedModuleNames.AddRange(new string[]
		{
			"OnlineSubsystemNull"
		});
	}
}