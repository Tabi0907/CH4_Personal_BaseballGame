// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Tabi_BaseballGame : ModuleRules
{
	public Tabi_BaseballGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
	}
}
