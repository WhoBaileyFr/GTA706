using UnrealBuildTool;
using System.Collections.Generic;

public class GTA7EditorTarget : TargetRules
{
	public GTA7EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GTA7");
	}
}
