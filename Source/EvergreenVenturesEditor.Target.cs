using UnrealBuildTool;
using System.Collections.Generic;

public class EvergreenVenturesEditorTarget : TargetRules
{
	public EvergreenVenturesEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("EvergreenVentures");
	}
}
