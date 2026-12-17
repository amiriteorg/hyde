using UnrealBuildTool;

public class HydeTarget : TargetRules
{
    public HydeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        CppStandard = CppStandardVersion.Cpp20;

        ExtraModuleNames.AddRange(new string[]
        {
            "HydeSimCore",
            "Hyde"
        });
    }
}
