[WorkbenchPluginAttribute(name: "GC Sungate: Build Assets", wbModules: { "ResourceManager" })]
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
			"Assets/Props/Sungate/Data/SG_Naquadah_BCR.png",
			"Assets/Props/Sungate/Data/SG_Pedestal_BCR.png",
			"Assets/Props/Sungate/Data/SG_GlyphStrip_BCR.png",
			"Assets/Props/Sungate/Data/SG_EventHorizon_EM.png",
			"Assets/Props/Sungate/Data/SG_EventHorizon2_EM.png",
			"Assets/Props/Sungate/Data/SG_Kawoosh_EM.png",
			"Assets/Props/Sungate/Data/SG_DHD_Console_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Concrete_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Metal_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Metal_NMO.png",
			"Assets/Props/Sungate/Data/SG_SGC_WallPainted_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_WallPainted_NMO.png",
			"Assets/Props/Sungate/Data/SG_SGC_FloorConcrete_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Signage_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Screens_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Screens_EM.png",
			"Assets/Props/Sungate/Data/SG_Iris_BCR.png",
			"Assets/Props/Sungate/Data/SG_SGC_Console_BCR.png",
			"UI/Textures/Sungate/SG_WormholeTunnel_UI.png",
			"UI/Textures/Sungate/SG_WormholeTunnel2_UI.png",
			"Assets/Props/Sungate/SG_OuterRing.txo",
			"Assets/Props/Sungate/SG_OuterRing_SGC.txo",
			"Assets/Props/Sungate/SG_GlyphRing.txo",
			"Assets/Props/Sungate/SG_Chevron.txo",
			"Assets/Props/Sungate/SG_EventHorizon.txo",
			"Assets/Props/Sungate/SG_EventHorizon2.txo",
			"Assets/Props/Sungate/SG_Kawoosh.txo",
			"Assets/Props/Sungate/SG_KawooshCore.txo",
			"Assets/Props/Sungate/SG_DHD.txo",
			"Assets/Props/Sungate/SG_DHD_Dome.txo",
			"Assets/Props/Sungate/SG_SGC_Facility.txo",
			"Assets/Props/Sungate/SG_SGC_Console.txo",
			"Assets/Props/Sungate/SG_Iris.txo",
			"Assets/Props/Sungate/SG_BlastDoor_Leaf.txo",
			"Assets/Props/Sungate/SG_BlastDoor_East.txo",
			"Assets/Props/Sungate/SG_BlastDoor_West.txo",
			"Assets/Props/Sungate/SG_SecurityPanel.txo",
			"Assets/Props/Sungate/SG_Dominion_Obelisk.txo",
			"Assets/Props/Sungate/SG_Dominion_Brazier.txo",
			"Assets/Props/Sungate/SG_Dominion_Banner.txo",
			"Assets/Props/Sungate/SG_PulseBolt.txo",
			"Assets/Props/Sungate/SG_LanceBolt.txo",
			"Assets/Props/Sungate/SG_PulseDisruptor_Shell.txo",
			"Assets/Props/Sungate/SG_EnergyLance_Shell.txo",
			"Assets/Props/Sungate/SG_EnergyCell_Blue.txo",
			"Assets/Props/Sungate/SG_EnergyCell_Gold.txo"
		};

		Print(string.Format("GC_SG_BuildAssets: Rebuilding %1 resources for PC...", buildPaths.Count()));
		rm.RebuildResourceFiles(buildPaths, "PC");
		Print("GC_SG_BuildAssets: RebuildResourceFiles(PC) complete.");
	}
}
