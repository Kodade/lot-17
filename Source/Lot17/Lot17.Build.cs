using UnrealBuildTool;

public class Lot17 : ModuleRules
{
    public Lot17(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "ProceduralMeshComponent" });
        RuntimeDependencies.Add("$(ProjectDir)/Art/Brand/fonts/*", StagedFileType.UFS);
    }
}
