[ComponentEditorProps(category: "GameScripted/Stargate", description: "Test harness placed only in StargateTest world to verify ROC bunker, hallways, assembly room, random map-wide off-world gate placement, dialing, UI, vortex eruption, alignment, transit overlay, exit facing, and shutdown.")]
class GC_SG_TestHarnessComponentClass : ScriptComponentClass
{
}

//! Automated live Play test driver for StargateTest.ent. Disabled via m_bAutoRunOnStart after verification.
class GC_SG_TestHarnessComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.CheckBox, "Automatically run the Riftgate verification sequence on Play start.")]
	protected bool m_bAutoRunOnStart;

	[Attribute("0", UIWidgets.CheckBox, "Spread off-world Riftgates and Ring Dialers to random flat open locations across the map at test start.")]
	protected bool m_bRandomizeOffworldGates;

	[Attribute("0", UIWidgets.CheckBox, "Run focused verification of 3D Console/DHD, on-screen Hint HUD, alternating CW/CCW spin, and weapon-visible transit.")]
	protected bool m_bRunFocused3DTest;

	protected int m_iPassed;
	protected int m_iFailed;
	protected GC_SG_StargateComponent m_GateSGC;
	protected GC_SG_StargateComponent m_GateDest;
	protected GC_SG_DHDComponent m_ConsoleSGC;
	protected GC_SG_DHDComponent m_DHDOffworld;
	protected int m_iSpinCheckCount;
	protected float m_fPrevSpinDelta;
	protected ref array<GC_SG_StargateComponent> m_aOffworldGates = {};
	protected bool m_bTempObstacleFound;

	//------------------------------------------------------------------------------------------------
	protected void AssertCheck(string label, bool condition, string detail = "")
	{
		if (condition)
		{
			m_iPassed++;
			Print(string.Format("[SG_TEST] PASS: %1 %2", label, detail));
		}
		else
		{
			m_iFailed++;
			Print(string.Format("[SG_TEST] FAIL: %1 %2", label, detail), LogLevel.ERROR);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!m_bAutoRunOnStart)
			return;

		if (!GetGame() || !GetGame().InPlayMode())
			return;

		if (m_bRunFocused3DTest)
		{
			Print("[SG_TEST] Scheduling FOCUSED 3D Console/DHD + Hint HUD + CW/CCW Spin + Weapon-Visible Transit test...");
			GetGame().GetCallqueue().CallLater(Focused_Step1_ConsoleView, 2500, false);
			return;
		}

		Print("[SG_TEST] Scheduling expanded ROC + random map-wide Riftgate verification sequence...");
		GetGame().GetCallqueue().CallLater(Step1_SGCAndRandomGates, 2500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void MovePlayerFacingEntity(IEntity targetEnt, float frontDist, float rightOffset, float yOffset)
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player || !targetEnt)
			return;

		vector tMat[4];
		targetEnt.GetWorldTransform(tMat);
		vector fwd = tMat[2];
		fwd[1] = 0.0;
		fwd.Normalize();
		vector right = tMat[0];
		right[1] = 0.0;
		right.Normalize();

		vector pos = tMat[3] + fwd * frontDist + right * rightOffset + Vector(0, yOffset, 0);
		vector lookDir = (tMat[3] + Vector(0, 1.05, 0)) - (pos + Vector(0, 1.50, 0));
		lookDir[1] = 0.0;
		float yawDeg = lookDir.ToYaw();
		while (yawDeg < 0.0)
			yawDeg += 360.0;

		vector entMat[4];
		Math3D.AnglesToMatrix(Vector(yawDeg, 0.0, 0.0), entMat);
		entMat[3] = pos;

		BaseGameEntity gameEnt = BaseGameEntity.Cast(player);
		if (gameEnt)
			gameEnt.Teleport(entMat);
		else
			player.SetWorldTransform(entMat);

		Physics phys = player.GetPhysics();
		if (phys)
		{
			phys.SetVelocity(vector.Zero);
			phys.SetAngularVelocity(vector.Zero);
		}

		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(player.FindComponent(CharacterControllerComponent));
		if (charCtrl)
			charCtrl.SetHeadingAngle(yawDeg * Math.DEG2RAD, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step1_ConsoleView()
	{
		m_GateSGC = GC_SG_GateNetworkManager.FindGateByName("ROC Prime");
		m_GateDest = GC_SG_GateNetworkManager.FindGateByName("R3V-880 Airfield");
		m_ConsoleSGC = GC_SG_DHDComponent.FindDHDForGate("ROC Prime");
		IEntity rampConsoleEnt = GetGame().GetWorld().FindEntityByName("SG_SGC_Console_Ramp");
		if (rampConsoleEnt)
			m_ConsoleSGC = GC_SG_DHDComponent.Cast(rampConsoleEnt.FindComponent(GC_SG_DHDComponent));
		m_DHDOffworld = GC_SG_DHDComponent.FindDHDForGate("R3V-880 Airfield");

		AssertCheck("Focused_GatesAndDialersFound", m_GateSGC && m_GateDest && m_ConsoleSGC && m_DHDOffworld);
		if (!m_GateSGC || !m_ConsoleSGC)
			return;

		// Check operator loadout inventory is populated (no empty 0-mag spawns!)
		IEntity sgChar = GetGame().GetWorld().FindEntityByName("SG_Showcase_RG1_TL");
		if (sgChar)
		{
			InventoryStorageManagerComponent invMgr = InventoryStorageManagerComponent.Cast(sgChar.FindComponent(InventoryStorageManagerComponent));
			if (invMgr)
			{
				array<IEntity> items = {};
				invMgr.GetItems(items);
				AssertCheck("ShowcaseOperatorInventoryPopulated", items.Count() >= 10, string.Format("(itemCount=%1)", items.Count()));
				Print(string.Format("[SG_TEST] LOADOUT_ITEMS count=%1", items.Count()));
			}
		}

		// Stand in front of ROC Ramp Console, trigger on-screen Hint HUD, press first 3 keys
		MovePlayerFacingEntity(m_ConsoleSGC.GetOwner(), 1.65, 0.0, 0.05);
		m_ConsoleSGC.NotifyLocalPlayerInspecting();
		m_ConsoleSGC.ServerPressKeySlot(m_ConsoleSGC.GetKeySlotForSequenceStep(0), -1);
		m_ConsoleSGC.ServerPressKeySlot(m_ConsoleSGC.GetKeySlotForSequenceStep(1), -1);
		m_ConsoleSGC.ServerPressKeySlot(m_ConsoleSGC.GetKeySlotForSequenceStep(2), -1);
		AssertCheck("ConsoleEntered3Keys", m_ConsoleSGC.GetEnteredCount() == 3, string.Format("(entered=%1)", m_ConsoleSGC.GetEnteredCount()));
		Print("[SG_TEST] PHASE_CONSOLE_HINT_READY");

		GetGame().GetCallqueue().CallLater(Focused_Step2_FinishConsoleDialAndWatchSpin, 5000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step2_FinishConsoleDialAndWatchSpin()
	{
		if (!m_ConsoleSGC || !m_GateSGC)
			return;

		m_ConsoleSGC.ServerPressKeySlot(m_ConsoleSGC.GetKeySlotForSequenceStep(3), -1);
		m_ConsoleSGC.ServerPressKeySlot(m_ConsoleSGC.GetKeySlotForSequenceStep(4), -1);
		m_ConsoleSGC.ServerPressKeySlot(m_ConsoleSGC.GetKeySlotForSequenceStep(5), -1);
		AssertCheck("ConsoleEnteredAll6Keys", m_ConsoleSGC.GetEnteredCount() == 6);

		m_ConsoleSGC.ServerEngageDial(-1);
		AssertCheck("ConsoleStartedDialing", m_GateSGC.GetGateState() == GC_SG_EGateState.DIALING);

		// Move player to clear gateroom view looking straight at ROC Prime ring & top Chevron_0
		MoveLocalPlayerToSGC(Vector(0.0, 0.10, 4.0), 180.0);
		m_iSpinCheckCount = 0;
		m_fPrevSpinDelta = 0.0;
		GetGame().GetCallqueue().CallLater(Focused_PollSpinDirection, 350, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_PollSpinDirection()
	{
		if (!m_GateSGC)
			return;

		GC_SG_EGateState st = m_GateSGC.GetGateState();
		float delta = m_GateSGC.GetLastSpinDeltaDeg();
		float curAng = m_GateSGC.GetCurrentRingAngle();
		int locked = m_GateSGC.GetLockedChevrons();

		if (Math.AbsFloat(delta) > 0.1 && Math.AbsFloat(delta - m_fPrevSpinDelta) > 0.5)
		{
			string dir = "CW";
			if (delta > 0.0)
				dir = "CCW";
			if (m_fPrevSpinDelta != 0.0)
			{
				bool alternated = (delta * m_fPrevSpinDelta) < 0.0;
				AssertCheck(string.Format("SpinAlternatedStep%1", m_iSpinCheckCount), alternated, string.Format("(dir=%1 delta=%2 prev=%3)", dir, delta, m_fPrevSpinDelta));
			}
			Print(string.Format("[SG_TEST] SPIN_STEP idx=%1 dir=%2 delta=%3 dur=%4 curAng=%5 locked=%6", m_iSpinCheckCount, dir, delta, m_GateSGC.GetLastSpinDuration(), curAng, locked));
			m_fPrevSpinDelta = delta;
			m_iSpinCheckCount++;
			if (m_iSpinCheckCount == 2)
				Print("[SG_TEST] PHASE_RING_SPIN_READY");
		}

		if (st == GC_SG_EGateState.OPEN_OUTGOING)
		{
			AssertCheck("ROCGateOpenedAfterSpin", locked == 7);
			Print("[SG_TEST] PHASE_OPEN_GATE_READY");
			GetGame().GetCallqueue().CallLater(Focused_Step3_TransitAndCheckWeapon, 1500, false);
			return;
		}

		if (st == GC_SG_EGateState.IDLE)
		{
			AssertCheck("SpinFailedReturnedIdle", false);
			return;
		}

		GetGame().GetCallqueue().CallLater(Focused_PollSpinDirection, 350, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step3_TransitAndCheckWeapon()
	{
		if (!m_GateSGC || !m_GateDest)
			return;

		m_GateSGC.DebugStepLocalPlayerIntoGate();
		GetGame().GetCallqueue().CallLater(Focused_Step4_CheckArrivalAndWeapon, 4600, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step4_CheckArrivalAndWeapon()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player && m_GateDest)
		{
			float dist = vector.Distance(player.GetOrigin(), m_GateDest.GetOwner().GetOrigin());
			vector pFwd = player.GetTransformAxis(2);
			pFwd[1] = 0.0;
			pFwd.Normalize();
			vector gFwd = m_GateDest.GetOwner().GetTransformAxis(2);
			gFwd[1] = 0.0;
			gFwd.Normalize();
			float dot = vector.Dot(pFwd, gFwd);
			AssertCheck("ArrivalAtR3V880", dist < 8.0, string.Format("(dist=%1)", dist));
			AssertCheck("ArrivalFacingForward", dot > 0.90, string.Format("(dot=%1)", dot));

			CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(player.FindComponent(CharacterControllerComponent));
			if (charCtrl)
			{
				CharacterInputContext inputCtx = charCtrl.GetInputContext();
				if (inputCtx)
				{
					vector aim = inputCtx.GetAimingAngles();
					float expectedRad = m_GateDest.GetOwner().GetYawPitchRoll()[0] * Math.DEG2RAD;
					float diff = aim[0] - expectedRad;
					while (diff > Math.PI)
						diff -= Math.PI * 2.0;
					while (diff < -Math.PI)
						diff += Math.PI * 2.0;
					AssertCheck("AimAnglesAlignedWithHeading", Math.AbsFloat(diff) < 0.15, string.Format("(aim=%1 expected=%2 diff=%3)", aim[0], expectedRad, diff));
				}
			}
		}
		Print("[SG_TEST] PHASE_ARRIVAL_WEAPON_READY");

		// Close incoming/outgoing link and test 3D Off-World Ring Dialer (DHD) live preview chevrons!
		if (m_GateSGC)
			m_GateSGC.DebugShutdown();
		GetGame().GetCallqueue().CallLater(Focused_Step5_TestOffworldDHD, 2200, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step5_TestOffworldDHD()
	{
		if (!m_DHDOffworld || !m_GateDest)
			return;

		// Stand directly in front of off-world Ring Dialer (-Z is operator side!)
		MovePlayerFacingEntity(m_DHDOffworld.GetOwner(), -1.55, 0.0, 0.05);
		m_DHDOffworld.NotifyLocalPlayerInspecting();

		string targetName;
		string targetAddr;
		array<int> glyphs = {};
		m_DHDOffworld.GetCurrentTargetInfo(targetName, targetAddr, glyphs);
		AssertCheck("OffworldDHDDefaultsToROCPrime", targetName == "ROC Prime", string.Format("(target=%1 addr=%2)", targetName, targetAddr));

		m_DHDOffworld.ServerPressKeySlot(m_DHDOffworld.GetKeySlotForSequenceStep(0), -1);
		m_DHDOffworld.ServerPressKeySlot(m_DHDOffworld.GetKeySlotForSequenceStep(1), -1);
		m_DHDOffworld.ServerPressKeySlot(m_DHDOffworld.GetKeySlotForSequenceStep(2), -1);
		AssertCheck("OffworldDHDPreviewChevrons3", m_GateDest.GetPreviewChevrons() == 3, string.Format("(preview=%1)", m_GateDest.GetPreviewChevrons()));
		Print("[SG_TEST] PHASE_DHD_PREVIEW_READY");

		GetGame().GetCallqueue().CallLater(Focused_Step6_EngageOffworldDHD, 5000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step6_EngageOffworldDHD()
	{
		if (!m_DHDOffworld || !m_GateDest)
			return;

		m_DHDOffworld.ServerPressKeySlot(m_DHDOffworld.GetKeySlotForSequenceStep(3), -1);
		m_DHDOffworld.ServerPressKeySlot(m_DHDOffworld.GetKeySlotForSequenceStep(4), -1);
		m_DHDOffworld.ServerPressKeySlot(m_DHDOffworld.GetKeySlotForSequenceStep(5), -1);
		m_DHDOffworld.ServerEngageDial(-1);
		Print("[SG_TEST] FOCUSED_ALL_CHECKS_WAIT_OPEN");
		GetGame().GetCallqueue().CallLater(Focused_Step7_Finish, 3500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Focused_Step7_Finish()
	{
		AssertCheck("OffworldDHDOpenedReturnWormhole", m_GateDest && m_GateDest.GetGateState() == GC_SG_EGateState.OPEN_OUTGOING);
		if (m_GateDest)
			m_GateDest.DebugShutdown();
		Print(string.Format("[SG_TEST] FOCUSED_COMPLETE passed=%1 failed=%2", m_iPassed, m_iFailed));
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveLocalPlayerToSGC(vector localOffset, float yawDeg)
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		vector targetPos = Vector(1280.0, 39.25, 2740.0) + localOffset;
		while (yawDeg < 0.0)
			yawDeg += 360.0;
		while (yawDeg >= 360.0)
			yawDeg -= 360.0;

		vector cleanAngles = Vector(yawDeg, 0.0, 0.0);
		vector mat[4];
		Math3D.AnglesToMatrix(cleanAngles, mat);
		mat[3] = targetPos;

		BaseGameEntity gameEnt = BaseGameEntity.Cast(player);
		if (gameEnt)
			gameEnt.Teleport(mat);
		else
			player.SetWorldTransform(mat);

		Physics phys = player.GetPhysics();
		if (phys)
		{
			phys.SetVelocity(vector.Zero);
			phys.SetAngularVelocity(vector.Zero);
		}

		float yawRad = yawDeg * Math.DEG2RAD;
		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(player.FindComponent(CharacterControllerComponent));
		if (charCtrl)
			charCtrl.SetHeadingAngle(yawRad, true);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CheckStaticObstacle(IEntity ent)
	{
		if (!ent)
			return true;

		vector mins;
		vector maxs;
		ent.GetBounds(mins, maxs);
		vector size = maxs - mins;
		// Ignore flat terrain tiles/roads/decals and tiny props; reject buildings, trees, rocks, walls
		if (size[1] > 1.8 && (size[0] > 1.5 || size[2] > 1.5))
		{
			m_bTempObstacleFound = true;
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void RandomizeOffworldGatesAcrossMap()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world || !m_GateSGC)
			return;

		vector wMins;
		vector wMaxs;
		world.GetBoundBox(wMins, wMaxs);
		float oceanY = world.GetOceanBaseHeight();
		vector sgcPos = m_GateSGC.GetOwner().GetOrigin();

		float minX = wMins[0] + 450.0;
		float maxX = wMaxs[0] - 450.0;
		float minZ = wMins[2] + 450.0;
		float maxZ = wMaxs[2] - 450.0;

		array<vector> placed = { sgcPos };

		foreach (GC_SG_StargateComponent gate : m_aOffworldGates)
		{
			if (!gate || !gate.GetOwner())
				continue;

			bool foundSpot = false;
			vector chosenPos = vector.Zero;
			float chosenYaw = 0.0;

			for (int attempt = 0; attempt < 180; attempt++)
			{
				float rx = Math.RandomFloatInclusive(minX, maxX);
				float rz = Math.RandomFloatInclusive(minZ, maxZ);
				float ry = world.GetSurfaceY(rx, rz);
				if (ry <= oceanY + 3.0)
					continue;

				vector candidate = Vector(rx, ry, rz);
				bool tooClose = false;
				for (int p = 0; p < placed.Count(); p++)
				{
					float minDist = 400.0;
					if (p == 0)
						minDist = 500.0;
					if (vector.DistanceXZ(candidate, placed[p]) < minDist)
					{
						tooClose = true;
						break;
					}
				}
				if (tooClose)
					continue;

				// 8-point terrain flatness check across radius 9.0 m
				float loY = ry;
				float hiY = ry;
				for (int k = 0; k < 8; k++)
				{
					float ang = k * (Math.PI * 0.25);
					float sy = world.GetSurfaceY(rx + Math.Cos(ang) * 9.0, rz + Math.Sin(ang) * 9.0);
					if (sy < loY)
						loY = sy;
					if (sy > hiY)
						hiY = sy;
				}
				if (hiY - loY > 1.2)
					continue;

				// Static obstacle clearance check (buildings, bunkers, large rocks/trees)
				m_bTempObstacleFound = false;
				world.QueryEntitiesBySphere(candidate + Vector(0, 2.0, 0), 8.5, CheckStaticObstacle, null, EQueryEntitiesFlags.STATIC);
				if (m_bTempObstacleFound)
					continue;

				chosenPos = candidate;
				chosenYaw = Math.RandomFloatInclusive(0.0, 359.0);
				foundSpot = true;
				break;
			}

			if (!foundSpot)
			{
				Print(string.Format("[SG_TEST] WARN: Could not find random clear flat spot for %1; keeping authored coords.", gate.GetGateName()), LogLevel.WARNING);
				placed.Insert(gate.GetOwner().GetOrigin());
				continue;
			}

			// Move gate to randomized terrain-safe clearing
			vector gateMat[4];
			Math3D.AnglesToMatrix(Vector(chosenYaw, 0.0, 0.0), gateMat);
			gateMat[3] = chosenPos;
			gate.GetOwner().SetWorldTransform(gateMat);
			gate.GetOwner().Update();
			gate.RefreshAllSlotTransforms();

			// Move paired DHD cleanly in front and offset right of the gate, facing back toward it
			GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDForGate(gate.GetGateName());
			if (dhd && dhd.GetOwner())
			{
				vector fwd = gateMat[2];
				vector right = gateMat[0];
				vector dhdPos = chosenPos + fwd * 7.5 + right * 2.6;
				dhdPos[1] = world.GetSurfaceY(dhdPos[0], dhdPos[2]);
				float dhdYaw = chosenYaw + 180.0;
				while (dhdYaw >= 360.0)
					dhdYaw -= 360.0;
				vector dhdMat[4];
				Math3D.AnglesToMatrix(Vector(dhdYaw, 0.0, 0.0), dhdMat);
				dhdMat[3] = dhdPos;
				dhd.GetOwner().SetWorldTransform(dhdMat);
				dhd.GetOwner().Update();
			}

			placed.Insert(chosenPos);
			float distSGC = vector.DistanceXZ(chosenPos, sgcPos);
			Print(string.Format("[SG_TEST] RANDOM_GATE_PLACED name=\"%1\" pos=%2 yaw=%3 distSGC=%4", gate.GetGateName(), chosenPos, chosenYaw, distSGC));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void LogSGCFloorClearance()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		float floorY = 39.25;
		float cNW = world.GetSurfaceY(1280.0 - 15.0, 2740.0 - 15.5);
		float cNE = world.GetSurfaceY(1280.0 + 15.0, 2740.0 - 15.5);
		float cSW = world.GetSurfaceY(1280.0 - 15.0, 2740.0 + 29.5);
		float cSE = world.GetSurfaceY(1280.0 + 15.0, 2740.0 + 29.5);
		Print(string.Format("[SG_TEST] SGC_FLOOR_CHECK floorY=%1 NW=%2 NE=%3 SW=%4 SE=%5", floorY, cNW, cNE, cSW, cSE));
		AssertCheck("SGCFloorAboveTerrain", floorY >= cNW && floorY >= cNE && floorY >= cSW && floorY >= cSE);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step1_SGCAndRandomGates()
	{
		array<GC_SG_StargateComponent> gates = {};
		GC_SG_GateNetworkManager.GetAllGates(gates, false, null);
		AssertCheck("RegistryCount", gates.Count() >= 6, string.Format("(count=%1)", gates.Count()));

		m_GateSGC = GC_SG_GateNetworkManager.FindGateByName("ROC Prime");
		AssertCheck("FindSGC", m_GateSGC != null);

		m_aOffworldGates.Clear();
		foreach (GC_SG_StargateComponent g : gates)
		{
			if (g && g != m_GateSGC)
				m_aOffworldGates.Insert(g);
		}
		AssertCheck("OffworldGateCount", m_aOffworldGates.Count() >= 5, string.Format("(count=%1)", m_aOffworldGates.Count()));

		LogSGCFloorClearance();

		if (m_bRandomizeOffworldGates)
			RandomizeOffworldGatesAcrossMap();

		// Verify all off-world gates are spread far across the map from SGC and from each other
		bool allSpread = true;
		vector sgcPos = m_GateSGC.GetOwner().GetOrigin();
		for (int i = 0; i < m_aOffworldGates.Count(); i++)
		{
			vector pi = m_aOffworldGates[i].GetOwner().GetOrigin();
			float ds = vector.DistanceXZ(pi, sgcPos);
			if (ds < 450.0)
				allSpread = false;

			for (int j = i + 1; j < m_aOffworldGates.Count(); j++)
			{
				vector pj = m_aOffworldGates[j].GetOwner().GetOrigin();
				if (vector.DistanceXZ(pi, pj) < 350.0)
					allSpread = false;
			}
		}
		AssertCheck("AllOffworldGatesSpreadAcrossMap", allSpread);

		if (m_aOffworldGates.Count() > 0)
			m_GateDest = m_aOffworldGates[0];

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player && m_GateSGC)
		{
			float distSGC = vector.Distance(player.GetOrigin(), sgcPos);
			// Spawn is inside the Troop Assembly / Briefing Room (~30m south of SGC gate)
			AssertCheck("SpawnedInsideSGCAssembly", distSGC >= 20.0 && distSGC <= 42.0, string.Format("(distSGC=%1 pos=%2)", distSGC, player.GetOrigin()));
		}

		// Stop A: Troop Assembly / Briefing & Armory Ready Room looking North (-Z) past benches, racks, lockers, down Center Blast Passage
		MoveLocalPlayerToSGC(Vector(0.0, 0.10, 24.5), 180.0);
		Print("[SG_TEST] PHASE_1A_SGC_ASSEMBLY_READY");
		GetGame().GetCallqueue().CallLater(Step1b_TourEastHallway, 2200, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step1b_TourEastHallway()
	{
		// Stop B: East Security Hallway looking North (-Z) down corridor with crates, lockers, and Gateroom arch
		MoveLocalPlayerToSGC(Vector(12.3, 0.10, 26.5), 180.0);
		Print("[SG_TEST] PHASE_1B_SGC_HALLWAY_READY");
		GetGame().GetCallqueue().CallLater(Step1c_TourControlRoom, 2000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step1c_TourControlRoom()
	{
		// Stop C: Inside Control Room looking across dialing console, flanking desks, panoramic glass, and Gateroom below
		MoveLocalPlayerToSGC(Vector(-4.5, 3.70, 14.0), 152.0);
		Print("[SG_TEST] PHASE_1C_SGC_CONTROL_ROOM_READY");
		GetGame().GetCallqueue().CallLater(Step2_MoveToGateroomAndOpenMenu, 2200, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step2_MoveToGateroomAndOpenMenu()
	{
		if (!m_GateSGC)
			return;

		// Stop D: Gateroom floor looking North (-Z) at Stargate, sandbags, floodlights, and ramp
		MoveLocalPlayerToSGC(Vector(0.0, 0.10, 5.5), 180.0);
		Print("[SG_TEST] PHASE_1D_SGC_GATEROOM_READY");
		GetGame().GetCallqueue().CallLater(Step2a_OpenDialMenu, 1400, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step2a_OpenDialMenu()
	{
		if (!m_GateSGC)
			return;

		m_GateSGC.DebugOpenDialMenu();
		MenuBase activeMenu = GetGame().GetMenuManager().FindMenuByPreset(ChimeraMenuPreset.GC_SG_DialMenu);
		AssertCheck("OpenDialMenu", activeMenu != null);

		GetGame().GetCallqueue().CallLater(Step2b_ClickDialFromMenu, 900, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step2b_ClickDialFromMenu()
	{
		GC_SG_DialMenu dialMenu = GC_SG_DialMenu.Cast(GetGame().GetMenuManager().FindMenuByPreset(ChimeraMenuPreset.GC_SG_DialMenu));
		AssertCheck("DialMenuInstanceValid", dialMenu != null);
		if (dialMenu)
		{
			Widget panelRoot = dialMenu.GetPanelRootWidget();
			float w = 0;
			float h = 0;
			if (panelRoot)
				panelRoot.GetScreenSize(w, h);
			AssertCheck("DialMenuPanelVisible", panelRoot != null && w > 400 && h > 250, string.Format("(w=%1 h=%2)", w, h));

			SCR_ButtonBaseComponent row0 = dialMenu.GetGateRowButtonComponent(0);
			AssertCheck("DialRow0Bound", row0 != null);
			if (row0)
				row0.m_OnClicked.Invoke(row0);

			SCR_ButtonBaseComponent dialBtn = dialMenu.GetDialButtonComponent();
			AssertCheck("DialButtonComponentBound", dialBtn != null);
			if (dialBtn)
				dialBtn.m_OnClicked.Invoke(dialBtn);
		}

		GetGame().GetCallqueue().CallLater(Step2c_VerifyDialStarted, 300, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step2c_VerifyDialStarted()
	{
		MenuBase afterClose = GetGame().GetMenuManager().FindMenuByPreset(ChimeraMenuPreset.GC_SG_DialMenu);
		AssertCheck("CloseDialMenu", afterClose == null);
		AssertCheck("DialFromMenuStarted", m_GateSGC && m_GateSGC.GetGateState() == GC_SG_EGateState.DIALING, string.Format("(state=%1)", m_GateSGC.GetGateStateInt()));

		// Determine actual dialed target gate so arrival verification works regardless of row sort order
		GetGame().GetCallqueue().CallLater(Step3_CheckKawoosh, 8400, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step3_CheckKawoosh()
	{
		if (!m_GateSGC)
			return;

		// Match whichever off-world gate switched to incoming state
		foreach (GC_SG_StargateComponent g : m_aOffworldGates)
		{
			if (g && g.GetGateState() == GC_SG_EGateState.OPEN_INCOMING)
				m_GateDest = g;
		}

		AssertCheck("KawooshStateSGC", m_GateSGC.GetGateState() == GC_SG_EGateState.KAWOOSH || m_GateSGC.GetGateState() == GC_SG_EGateState.OPEN_OUTGOING, string.Format("(state=%1, chevrons=%2)", m_GateSGC.GetGateStateInt(), m_GateSGC.GetLockedChevrons()));
		AssertCheck("SevenChevronsLocked", m_GateSGC.GetLockedChevrons() == 7, string.Format("(locked=%1)", m_GateSGC.GetLockedChevrons()));
		Print("[SG_TEST] PHASE_2_KAWOOSH_ACTIVE");

		GetGame().GetCallqueue().CallLater(Step4_CheckOpenAndAlignment, 3000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step4_CheckOpenAndAlignment()
	{
		if (!m_GateSGC)
			return;

		foreach (GC_SG_StargateComponent g : m_aOffworldGates)
		{
			if (g && g.GetGateState() == GC_SG_EGateState.OPEN_INCOMING)
				m_GateDest = g;
		}

		AssertCheck("OpenOutgoingSGC", m_GateSGC.GetGateState() == GC_SG_EGateState.OPEN_OUTGOING, string.Format("(state=%1)", m_GateSGC.GetGateStateInt()));
		AssertCheck("OpenIncomingDest", m_GateDest && m_GateDest.GetGateState() == GC_SG_EGateState.OPEN_INCOMING, string.Format("(dest=%1)", m_GateDest.GetGateName()));

		IEntity horizon = m_GateSGC.GetEventHorizonEntity();
		AssertCheck("EventHorizonEntityPresent", horizon != null);
		if (horizon)
		{
			vector gateFwd = m_GateSGC.GetOwner().GetTransformAxis(2);
			vector horFwd = horizon.GetTransformAxis(2);
			float alignDot = Math.AbsFloat(vector.Dot(gateFwd, horFwd));
			float centerDist = vector.Distance(horizon.GetOrigin(), m_GateSGC.GetApertureCenterWorld());
			AssertCheck("EventHorizonAligned", alignDot > 0.999 && centerDist < 0.12, string.Format("(dot=%1 dist=%2)", alignDot, centerDist));
		}

		m_GateSGC.DebugMovePlayerToObliqueView(5.8, 7.2, 0.05);
		Print("[SG_TEST] PHASE_3_OBLIQUE_EVENT_HORIZON_READY");

		GetGame().GetCallqueue().CallLater(Step5_StepIntoGate, 2500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step5_StepIntoGate()
	{
		if (!m_GateSGC)
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		AssertCheck("LocalPlayerPresent", player != null);
		if (!player)
			return;

		m_GateSGC.DebugStepLocalPlayerIntoGate();
		GetGame().GetCallqueue().CallLater(Step5b_VerifyTransitOverlay, 350, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step5b_VerifyTransitOverlay()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		bool overlayActive = (pc && pc.GC_SG_IsTransitOverlayActive());
		AssertCheck("TransitOverlayActive", overlayActive);
		Print("[SG_TEST] PHASE_4_TRANSIT_OVERLAY_ACTIVE");

		// Confirm longer 4.2s transit overlay is STILL playing at ~2.5s elapsed!
		GetGame().GetCallqueue().CallLater(Step5c_VerifyTransitStillActive, 2200, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step5c_VerifyTransitStillActive()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		AssertCheck("TransitOverlayLongDurationActive", pc && pc.GC_SG_IsTransitOverlayActive());

		GetGame().GetCallqueue().CallLater(Step6_VerifyArrivalAndFacing, 2200, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step6_VerifyArrivalAndFacing()
	{
		if (!m_GateSGC || !m_GateDest)
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player)
		{
			vector pPos = player.GetOrigin();
			float distDest = vector.Distance(pPos, m_GateDest.GetOwner().GetOrigin());
			float distSGC = vector.DistanceXZ(pPos, m_GateSGC.GetOwner().GetOrigin());
			float surfY = GetGame().GetWorld().GetSurfaceY(pPos[0], pPos[2]);
			AssertCheck("PlayerArrivedDistantGate", distDest < 8.0 && distSGC > 450.0, string.Format("(dest=\"%1\" distDest=%2 distSGC=%3 pos=%4)", m_GateDest.GetGateName(), distDest, distSGC, pPos));
			AssertCheck("PlayerAboveTerrain", pPos[1] >= surfY - 0.15, string.Format("(y=%1 surf=%2)", pPos[1], surfY));

			vector playerFwd = player.GetTransformAxis(2);
			playerFwd[1] = 0.0;
			playerFwd.Normalize();
			vector destFwd = m_GateDest.GetOwner().GetTransformAxis(2);
			destFwd[1] = 0.0;
			destFwd.Normalize();
			float facingDot = vector.Dot(playerFwd, destFwd);
			AssertCheck("PlayerFacingForwardOutOfGate", facingDot > 0.90, string.Format("(dot=%1 pYaw=%2 gYaw=%3)", facingDot, player.GetYawPitchRoll()[0], m_GateDest.GetOwner().GetYawPitchRoll()[0]));
		}

		AssertCheck("TransitCountIncremented", m_GateSGC.GetTotalTransitCount() == 1, string.Format("(count=%1)", m_GateSGC.GetTotalTransitCount()));
		Print("[SG_TEST] PHASE_5_ARRIVAL_FACING_READY");

		GetGame().GetCallqueue().CallLater(Step7_TestOneWayAndShutdown, 2500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step7_TestOneWayAndShutdown()
	{
		if (m_GateDest)
			m_GateDest.DebugStepLocalPlayerIntoGate();

		GetGame().GetCallqueue().CallLater(Step7b_VerifyOneWay, 900, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step7b_VerifyOneWay()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player && m_GateDest)
		{
			float distDest = vector.Distance(player.GetOrigin(), m_GateDest.GetOwner().GetOrigin());
			AssertCheck("OneWayBlocksReverse", distDest < 12.0, string.Format("(distDest=%1)", distDest));
		}

		if (m_GateSGC)
			m_GateSGC.DebugShutdown();

		GetGame().GetCallqueue().CallLater(Step8_VerifyIdle, 1800, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step8_VerifyIdle()
	{
		if (m_GateSGC)
			AssertCheck("SGCShutdownIdle", m_GateSGC.GetGateState() == GC_SG_EGateState.IDLE && m_GateSGC.GetLockedChevrons() == 0);
		if (m_GateDest)
			AssertCheck("DestShutdownIdle", m_GateDest.GetGateState() == GC_SG_EGateState.IDLE && m_GateDest.GetLockedChevrons() == 0);

		Step9_VerifyIrisUnitsAndInterworld();
	}

	//------------------------------------------------------------------------------------------------
	protected void Step9_VerifyIrisUnitsAndInterworld()
	{
		// 1. Verify Titanium-Trinium Iris toggle & blocked impact
		if (m_GateSGC)
		{
			AssertCheck("SGCHasIris", m_GateSGC.HasIris());
			m_GateSGC.ServerSetIrisClosed(true);
			AssertCheck("IrisClosed", m_GateSGC.IsIrisClosed());
			m_GateSGC.ServerRecordIrisImpact(null);
			AssertCheck("IrisImpactRecorded", m_GateSGC.GetIrisImpactCount() >= 1, string.Format("(impacts=%1)", m_GateSGC.GetIrisImpactCount()));
			m_GateSGC.ServerSetIrisClosed(false);
			AssertCheck("IrisReopened", !m_GateSGC.IsIrisClosed());
		}

		// 2. Verify all 8 reusable SG Team & Support Platoon SCR_AIGroup prefabs resolve cleanly
		array<ResourceName> grpPrefabs = {
			"{6E53473100002101}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_SG1_Recon.et",
			"{6E53473100002102}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_SG2_Recon.et",
			"{6E53473100002103}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_SG3_Assault.et",
			"{6E53473100002104}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_SG4_Recon.et",
			"{6E53473100002105}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_PlatoonHQ.et",
			"{6E53473100002106}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_SecuritySquad.et",
			"{6E53473100002107}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_WeaponsSection.et",
			"{6E53473100002108}Prefabs/Groups/BLUFOR/GC_SGC/Group_GC_SGC_MedevacTeam.et"
		};
		int okGrps = 0;
		foreach (ResourceName rn : grpPrefabs)
		{
			Resource res = Resource.Load(rn);
			if (res && res.IsValid())
				okGrps++;
		}
		AssertCheck("All8SGGroupPrefabsValid", okGrps == 8, string.Format("(valid=%1/8)", okGrps));

		// 3. Verify 2 reusable multi-map compositions load cleanly
		Resource comp1 = Resource.Load("{6E53473100002201}Prefabs/Compositions/Stargate/GC_SG_SGC_Complete.et");
		Resource comp2 = Resource.Load("{6E53473100002202}Prefabs/Compositions/Stargate/GC_SG_OffworldGate_Paired.et");
		AssertCheck("MultiMapCompositionsValid", comp1 && comp1.IsValid() && comp2 && comp2.IsValid());

		// 4. Verify Interworld external-map dial + safe Workbench dry-run jump
		if (m_GateSGC)
		{
			m_GateSGC.RegisterExternalWorld("R8V-404 (Everon)", "03-08-15-21-29-37", "{ECC61978EDCC2B5A}Missions/23_Campaign.conf", "", true);
			bool started = m_GateSGC.ServerDialByAddress("03-08-15-21-29-37");
			AssertCheck("InterworldDialStarted", started && m_GateSGC.GetGateState() == GC_SG_EGateState.DIALING);
			GetGame().GetCallqueue().CallLater(Step9b_VerifyInterworldOpenAndDryRun, 10800, false);
		}
		else
		{
			Print(string.Format("[SG_TEST] ALL_CHECKS_COMPLETE passed=%1 failed=%2", m_iPassed, m_iFailed));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Step9b_VerifyInterworldOpenAndDryRun()
	{
		if (m_GateSGC)
		{
			AssertCheck("InterworldOpenState", m_GateSGC.GetGateState() == GC_SG_EGateState.OPEN_INTERWORLD, string.Format("(state=%1)", m_GateSGC.GetGateStateInt()));
			m_GateSGC.ServerExecuteInterworldJump();
			string dryLog = m_GateSGC.GetLastInterworldDryRunLog();
			AssertCheck("InterworldDryRunLogged", !dryLog.IsEmpty(), dryLog);
		}

		Print(string.Format("[SG_TEST] ALL_CHECKS_COMPLETE passed=%1 failed=%2", m_iPassed, m_iFailed));
	}
}
