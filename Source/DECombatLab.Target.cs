using UnrealBuildTool;

public class DECombatLabTarget : TargetRules
{
    public DECombatLabTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        // The installed engine enables its assistant by default. Keep its
        // development toolsets in the editor and out of the standalone player.
        DisablePlugins.Add("AIAssistant");
        ExtraModuleNames.Add("DECombatLab");
    }
}
