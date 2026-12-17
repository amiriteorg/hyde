using UnrealBuildTool;

public class HydeSimCore : ModuleRules
{
    public HydeSimCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        bEnableExceptions = true;

        // Pure standard C++20 simulation module — minimal UE Core dependency solely for IMPLEMENT_MODULE registration.
        PrivateDependencyModuleNames.Add("Core");
        PublicIncludePaths.Add(ModuleDirectory + "/Public");
    }
}
