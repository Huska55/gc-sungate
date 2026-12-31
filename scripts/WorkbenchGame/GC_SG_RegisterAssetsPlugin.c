[WorkbenchPluginAttribute(name: "GC Riftgate: Build Assets", wbModules: { "ResourceManager" })]
class GC_SG_RegisterAssetsPlugin : WorkbenchPlugin
{
	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		if (!rm)
		{
			Print("GC_SG_RegisterAssetsPlugin: ResourceManager unavailable.", LogLevel.ERROR);
			return;
		}

		// All .meta files already exist on disk and are registered in ResourceDB.
		// Rebuild binary .edds and .xob outputs directly without RegisterResourceFile dialogs.
		array<string> buildPaths = {
			"Assets/Props/Stargate/Data/SG_Naquadah_BCR.png",
			"Assets/Props/Stargate/Data/SG_Pedestal_BCR.png",
			"Assets/Props/Stargate/Data/SG_GlyphStrip_BCR.png",
			"Assets/Props/Stargate/Data/SG_EventHorizon_EM.png",
			"Assets/Props/Stargate/Data/SG_EventHorizon2_EM.png",
			"Assets/Props/Stargate/Data/SG_Kawoosh_EM.png",
			"Assets/Props/Stargate/Data/SG_DHD_Console_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Concrete_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Metal_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Metal_NMO.png",
			"Assets/Props/Stargate/Data/SG_SGC_WallPainted_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_WallPainted_NMO.png",
			"Assets/Props/Stargate/Data/SG_SGC_FloorConcrete_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Signage_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Screens_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Screens_EM.png",
			"Assets/Props/Stargate/Data/SG_Iris_BCR.png",
			"Assets/Props/Stargate/Data/SG_SGC_Console_BCR.png",
			"UI/Textures/Stargate/SG_WormholeTunnel_UI.png",
			"UI/Textures/Stargate/SG_WormholeTunnel2_UI.png",
			"Assets/Props/Stargate/SG_OuterRing.txo",
			"Assets/Props/Stargate/SG_OuterRing_SGC.txo",
			"Assets/Props/Stargate/SG_GlyphRing.txo",
			"Assets/Props/Stargate/SG_Chevron.txo",
			"Assets/Props/Stargate/SG_EventHorizon.txo",
			"Assets/Props/Stargate/SG_EventHorizon2.txo",
			"Assets/Props/Stargate/SG_Kawoosh.txo",
			"Assets/Props/Stargate/SG_KawooshCore.txo",
			"Assets/Props/Stargate/SG_DHD.txo",
			"Assets/Props/Stargate/SG_DHD_Dome.txo",
			"Assets/Props/Stargate/SG_SGC_Facility.txo",
			"Assets/Props/Stargate/SG_SGC_Console.txo",
			"Assets/Props/Stargate/SG_Iris.txo"
		};

		Print(string.Format("GC_SG_BuildAssets: Rebuilding %1 resources for PC...", buildPaths.Count()));
		rm.RebuildResourceFiles(buildPaths, "PC");
		Print("GC_SG_BuildAssets: RebuildResourceFiles(PC) complete.");
	}
}
