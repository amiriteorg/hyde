using UnrealBuildTool;

public class HydeEditorTarget : TargetRules
{
    public HydeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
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
