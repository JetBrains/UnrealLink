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
                "ContentBrowser",
                "CoreUObject",
                "Engine",
                "InputCore",
                "LevelEditor",
                "Slate",
                "SlateCore",
                "RiderLink",
                "UnrealEd"
            }
        );

        if (Target.Version.MajorVersion >= 5)
        {
            // The virtual folder paths of the content browser.
            PrivateDependencyModuleNames.Add("ContentBrowserData");
        }
    }
}