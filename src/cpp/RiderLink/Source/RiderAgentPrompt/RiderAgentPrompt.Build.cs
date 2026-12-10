using UnrealBuildTool;

public class RiderAgentPrompt : ModuleRules
{
    public RiderAgentPrompt(ReadOnlyTargetRules Target) : base(Target)
    {
#if UE_4_22_OR_LATER
        PCHUsage = PCHUsageMode.NoPCHs;
#else
        PCHUsage = PCHUsageMode.NoSharedPCHs;
#endif

        bUseRTTI = true;
        bEnableExceptions = true;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "AssetRegistry",
                "ContentBrowser",
                "ContentBrowserData",
                "CoreUObject",
                "Engine",
                "InputCore",
                "LevelEditor",
                "PropertyEditor",
                "RD",
                "SceneOutliner",
                "Slate",
                "SlateCore",
                "RiderLink",
                "UnrealEd"
            }
        );
    }
}