using UnrealBuildTool;
using System.Collections.Generic;

public class GTA7Target : TargetRules
{
	public GTA7Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GTA7");
	}
}
