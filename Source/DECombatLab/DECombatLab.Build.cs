using UnrealBuildTool;

public class DECombatLab : ModuleRules
{
    public DECombatLab(ReadOnlyTargetRules target) : base(target)
    {
        // Keep the same translation units across git working sets, editor builds and packaged games.
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivatePCHHeaderFile = "LabPCH.h";
        // Identical arithmetic in a cooked build, the editor and the instrumented contact simulator.
        // Win64 game targets otherwise default to /fp:fast even when Editor uses /fp:precise.
        FPSemantics = FPSemanticsMode.Precise;
        PrivateIncludePaths.Add(ModuleDirectory);
        PrivateDependencyModuleNames.AddRange(new[] { "Renderer", "RHI" });
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
            "GameplayAbilities", "GameplayTasks", "GameplayTags", "Niagara",
            "MotionWarping", "AIModule", "NavigationSystem", "ProceduralMeshComponent",
            "Slate", "SlateCore", "AudioMixer", "DeveloperSettings", "RenderCore", "PhysicsCore",
            "OUUTags", "HairStrandsCore"
        });
    }
}
