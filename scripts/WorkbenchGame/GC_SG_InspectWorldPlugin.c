[WorkbenchPluginAttribute(name: "GC Stargate: Align Terrain & Frame Camera", wbModules: { "WorldEditor" })]
class GC_SG_InspectWorldPlugin : WorkbenchPlugin
{
	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		WorldEditor editor = Workbench.GetModule(WorldEditor);
		if (!editor)
			return;

		WorldEditorAPI api = editor.GetApi();
		if (!api)
			return;

		array<string> names = {
			"SG_Gate_SGC",
			"SG_DHD_SGC",
			"SG_Gate_Abydos",
			"SG_DHD_Abydos",
			"SG_Gate_Chulak",
			"SG_DHD_Chulak",
			"SG_Spawn_SGC"
		};

		api.BeginEntityAction("GC Stargate: Snap to terrain");
		foreach (string name : names)
		{
			IEntitySource src = api.FindEntityByName(name);
			if (!src)
			{
				Print(string.Format("[SG_INSPECT] Missing entity: %1", name), LogLevel.WARNING);
				continue;
			}

			vector pos;
			src.Get("coords", pos);
			float surfaceY = api.GetTerrainSurfaceY(pos[0], pos[2]);
			Print(string.Format("[SG_INSPECT] %1 at (%2, %3, %4) surfaceY=%5 (delta=%6)", name, pos[0], pos[1], pos[2], surfaceY, pos[1] - surfaceY));

			if (Math.AbsFloat(pos[1] - surfaceY) > 0.02)
			{
				vector newPos = Vector(pos[0], surfaceY, pos[2]);
				api.SetVariableValue(src, null, "coords", string.Format("%1 %2 %3", newPos[0], newPos[1], newPos[2]));
			}
		}
		api.EndEntityAction();

		// Frame SG_Gate_SGC and SG_DHD_SGC from front three-quarter view
		IEntitySource gate = api.FindEntityByName("SG_Gate_SGC");
		if (gate)
		{
			vector gpos;
			gate.Get("coords", gpos);
			vector target = gpos + Vector(0.8, 3.0, 0.0);
			vector camPos = gpos + Vector(6.5, 4.2, 12.5);
			vector lookVec = target - camPos;
			lookVec.Normalize();
			api.SetCamera(camPos, lookVec);
			Print(string.Format("[SG_INSPECT] Framed camera at %1 looking at %2", camPos, target));
		}
	}
}
