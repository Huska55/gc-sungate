modded enum ChimeraMenuPreset
{
	GC_SG_DialMenu
}

//! Translucent monochrome Riftgate dialing terminal UI supporting Known Gates and 39-glyph manual entry.
class GC_SG_DialMenu : ChimeraMenuBase
{
	protected static GC_SG_StargateComponent s_ActiveGate;

	protected GC_SG_StargateComponent m_TargetGate;
	protected Widget m_Root;
	protected Widget m_PanelRoot;
	protected TextWidget m_TitleText;
	protected TextWidget m_StatusText;
	protected VerticalLayoutWidget m_GateList;
	protected Widget m_GlyphGrid;
	protected ButtonWidget m_DialBtn;
	protected ButtonWidget m_ShutdownBtn;
	protected ButtonWidget m_ClearBtn;
	protected ButtonWidget m_BackBtn;
	protected ButtonWidget m_CloseBtn;
	protected Widget m_DialBtnBorder;
	protected TextWidget m_DialBtnLabel;
	protected Widget m_ShutdownBtnBorder;
	protected TextWidget m_ShutdownBtnLabel;

	protected SCR_ButtonBaseComponent m_DialBtnComp;
	protected SCR_ButtonBaseComponent m_ShutdownBtnComp;
	protected SCR_ButtonBaseComponent m_ClearBtnComp;
	protected SCR_ButtonBaseComponent m_BackBtnComp;
	protected SCR_ButtonBaseComponent m_CloseBtnComp;

	protected ref array<int> m_aEnteredGlyphs = {};
	protected ref array<GC_SG_StargateComponent> m_aListedGates = {};
	protected ref array<ref GC_SG_ExternalWorldEntry> m_aListedExternalWorlds = {};
	protected ref array<ButtonWidget> m_aGateRowButtons = {};
	protected ref array<SCR_ButtonBaseComponent> m_aGateRowBtnComps = {};
	protected ref array<Widget> m_aGateRowEdges = {};
	protected ref array<ButtonWidget> m_aGlyphButtons = {};
	protected ref array<SCR_ButtonBaseComponent> m_aGlyphBtnComps = {};
	protected ref array<Widget> m_aGlyphBorders = {};
	protected ref array<TextWidget> m_aChevronValueTexts = {};
	protected ref array<Widget> m_aChevronSlotBgs = {};
	protected ref array<Widget> m_aChevronSlotBorders = {};
	protected int m_iSelectedGateRow = -1;
	protected float m_fLastStatusRefresh;

	protected static const int COLOR_PANEL_IDLE = 0xEB08090C;
	protected static const int COLOR_GLYPH_ACTIVE = 0x38E5A820;
	protected static const int COLOR_BORDER_YELLOW = 0xF2EBC430;
	protected static const int COLOR_BORDER_MUTED = 0xFF474C59;
	protected static const int COLOR_BORDER_GLYPH_IDLE = 0xCC3D424F;
	protected static const int COLOR_BORDER_PRIMARY = 0xE6858D9E;
	protected static const int COLOR_BORDER_DISABLED = 0x9930343B;
	protected static const int COLOR_TEXT_BRIGHT = 0xFFF7FAFC;
	protected static const int COLOR_TEXT_DISABLED = 0xFF666C78;

	//------------------------------------------------------------------------------------------------
	static void SetActiveGate(GC_SG_StargateComponent gate)
	{
		s_ActiveGate = gate;
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_StargateComponent GetActiveGate()
	{
		return s_ActiveGate;
	}

	//------------------------------------------------------------------------------------------------
	Widget GetPanelRootWidget()
	{
		return m_PanelRoot;
	}

	//------------------------------------------------------------------------------------------------
	SCR_ButtonBaseComponent GetDialButtonComponent()
	{
		return m_DialBtnComp;
	}

	//------------------------------------------------------------------------------------------------
	SCR_ButtonBaseComponent GetGateRowButtonComponent(int index)
	{
		if (index < 0 || index >= m_aGateRowBtnComps.Count())
			return null;

		return m_aGateRowBtnComps[index];
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuInit()
	{
		super.OnMenuInit();
		m_TargetGate = s_ActiveGate;
		m_Root = GetRootWidget();
		if (!m_Root)
			return;

		m_PanelRoot = m_Root.FindAnyWidget("PanelRoot");
		m_TitleText = TextWidget.Cast(m_Root.FindAnyWidget("HeaderTitle"));
		m_StatusText = TextWidget.Cast(m_Root.FindAnyWidget("HeaderStatus"));
		m_GateList = VerticalLayoutWidget.Cast(m_Root.FindAnyWidget("KnownGatesList"));
		m_GlyphGrid = m_Root.FindAnyWidget("GlyphGrid");
		m_DialBtn = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnDial"));
		m_ShutdownBtn = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnShutdown"));
		m_ClearBtn = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnClear"));
		m_BackBtn = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnBack"));
		m_CloseBtn = ButtonWidget.Cast(m_Root.FindAnyWidget("BtnClose"));
		m_DialBtnBorder = m_Root.FindAnyWidget("BtnDial_Border");
		m_DialBtnLabel = TextWidget.Cast(m_Root.FindAnyWidget("BtnDial_Lbl"));
		m_ShutdownBtnBorder = m_Root.FindAnyWidget("BtnShutdown_Border");
		m_ShutdownBtnLabel = TextWidget.Cast(m_Root.FindAnyWidget("BtnShutdown_Lbl"));

		BindActionButtons();
		BindStaticChevronSlots();
		BindGlyphButtons();
		PopulateKnownGates();
		RefreshHeaderAndState();
		RefreshAddressReadout();
		RefreshGlyphHighlights();

		InputManager inputMgr = GetGame().GetInputManager();
		if (inputMgr)
			inputMgr.AddActionListener("MenuBack", EActionTrigger.DOWN, OnBackAction);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		WidgetManager.SetCursor(0);

		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;

		if (m_DialBtn && m_DialBtn.IsEnabled())
			ws.SetFocusedWidget(m_DialBtn);
		else if (m_aGateRowButtons.Count() > 0 && m_aGateRowButtons[0] && m_aGateRowButtons[0].IsVisible())
			ws.SetFocusedWidget(m_aGateRowButtons[0]);
		else if (m_CloseBtn)
			ws.SetFocusedWidget(m_CloseBtn);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuFocusGained()
	{
		super.OnMenuFocusGained();
		WidgetManager.SetCursor(0);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuClose()
	{
		GetGame().GetCallqueue().Remove(Close);

		InputManager inputMgr = GetGame().GetInputManager();
		if (inputMgr)
			inputMgr.RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnBackAction);

		UnbindButtonListeners();

		s_ActiveGate = null;
		m_TargetGate = null;
		super.OnMenuClose();
	}

	//------------------------------------------------------------------------------------------------
	protected void BindActionButtons()
	{
		if (m_DialBtn)
		{
			m_DialBtnComp = SCR_ButtonBaseComponent.Cast(m_DialBtn.FindHandler(SCR_ButtonBaseComponent));
			if (m_DialBtnComp)
				m_DialBtnComp.m_OnClicked.Insert(OnDialClicked);
		}
		if (m_ShutdownBtn)
		{
			m_ShutdownBtnComp = SCR_ButtonBaseComponent.Cast(m_ShutdownBtn.FindHandler(SCR_ButtonBaseComponent));
			if (m_ShutdownBtnComp)
				m_ShutdownBtnComp.m_OnClicked.Insert(OnShutdownClicked);
		}
		if (m_ClearBtn)
		{
			m_ClearBtnComp = SCR_ButtonBaseComponent.Cast(m_ClearBtn.FindHandler(SCR_ButtonBaseComponent));
			if (m_ClearBtnComp)
				m_ClearBtnComp.m_OnClicked.Insert(OnClearClicked);
		}
		if (m_BackBtn)
		{
			m_BackBtnComp = SCR_ButtonBaseComponent.Cast(m_BackBtn.FindHandler(SCR_ButtonBaseComponent));
			if (m_BackBtnComp)
				m_BackBtnComp.m_OnClicked.Insert(OnBackClicked);
		}
		if (m_CloseBtn)
		{
			m_CloseBtnComp = SCR_ButtonBaseComponent.Cast(m_CloseBtn.FindHandler(SCR_ButtonBaseComponent));
			if (m_CloseBtnComp)
				m_CloseBtnComp.m_OnClicked.Insert(OnCloseClicked);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UnbindButtonListeners()
	{
		if (m_DialBtnComp)
			m_DialBtnComp.m_OnClicked.Remove(OnDialClicked);
		if (m_ShutdownBtnComp)
			m_ShutdownBtnComp.m_OnClicked.Remove(OnShutdownClicked);
		if (m_ClearBtnComp)
			m_ClearBtnComp.m_OnClicked.Remove(OnClearClicked);
		if (m_BackBtnComp)
			m_BackBtnComp.m_OnClicked.Remove(OnBackClicked);
		if (m_CloseBtnComp)
			m_CloseBtnComp.m_OnClicked.Remove(OnCloseClicked);

		foreach (SCR_ButtonBaseComponent rowComp : m_aGateRowBtnComps)
		{
			if (rowComp)
				rowComp.m_OnClicked.Remove(OnGateRowClicked);
		}

		foreach (SCR_ButtonBaseComponent glyphComp : m_aGlyphBtnComps)
		{
			if (glyphComp)
				glyphComp.m_OnClicked.Remove(OnGlyphButtonClicked);
		}

		m_DialBtnComp = null;
		m_ShutdownBtnComp = null;
		m_ClearBtnComp = null;
		m_BackBtnComp = null;
		m_CloseBtnComp = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBackAction()
	{
		if (IsFocused())
			GetGame().GetCallqueue().CallLater(Close, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void BindStaticChevronSlots()
	{
		m_aChevronValueTexts.Clear();
		m_aChevronSlotBgs.Clear();
		m_aChevronSlotBorders.Clear();
		for (int i = 0; i < 7; i++)
		{
			m_aChevronValueTexts.Insert(TextWidget.Cast(m_Root.FindAnyWidget(string.Format("ChevronVal_%1", i))));
			m_aChevronSlotBgs.Insert(m_Root.FindAnyWidget(string.Format("ChevronBg_%1", i)));
			m_aChevronSlotBorders.Insert(m_Root.FindAnyWidget(string.Format("ChevronBorder_%1", i)));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BindGlyphButtons()
	{
		m_aGlyphButtons.Clear();
		m_aGlyphBtnComps.Clear();
		m_aGlyphBorders.Clear();
		for (int i = 0; i < GC_SG_GlyphRegistry.GLYPH_COUNT; i++)
		{
			ButtonWidget btn = ButtonWidget.Cast(m_Root.FindAnyWidget(string.Format("GlyphBtn_%1", i)));
			SCR_ButtonBaseComponent comp = null;
			if (btn)
			{
				comp = SCR_ButtonBaseComponent.Cast(btn.FindHandler(SCR_ButtonBaseComponent));
				if (comp)
					comp.m_OnClicked.Insert(OnGlyphButtonClicked);
			}

			Widget border = m_Root.FindAnyWidget(string.Format("GlyphBorder_%1", i));
			TextWidget lbl = TextWidget.Cast(m_Root.FindAnyWidget(string.Format("GlyphLbl_%1", i)));
			if (lbl)
				lbl.SetText(GC_SG_GlyphRegistry.FormatGlyphLabel(i));

			m_aGlyphButtons.Insert(btn);
			m_aGlyphBtnComps.Insert(comp);
			m_aGlyphBorders.Insert(border);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void PopulateKnownGates()
	{
		m_aListedGates.Clear();
		m_aListedExternalWorlds.Clear();
		m_aGateRowButtons.Clear();
		m_aGateRowBtnComps.Clear();
		m_aGateRowEdges.Clear();
		m_iSelectedGateRow = -1;

		if (!m_TargetGate)
			return;

		GC_SG_GateNetworkManager.GetAllGates(m_aListedGates, true, m_TargetGate);
		m_TargetGate.GetDiscoverableExternalWorlds(m_aListedExternalWorlds);
		int localCount = m_aListedGates.Count();
		int totalCount = localCount + m_aListedExternalWorlds.Count();

		for (int i = 0; i < 8; i++)
		{
			ButtonWidget rowBtn = ButtonWidget.Cast(m_Root.FindAnyWidget(string.Format("GateRowBtn_%1", i)));
			Widget rowEdge = m_Root.FindAnyWidget(string.Format("GateRowEdge_%1", i));
			TextWidget rowName = TextWidget.Cast(m_Root.FindAnyWidget(string.Format("GateRowName_%1", i)));
			TextWidget rowMeta = TextWidget.Cast(m_Root.FindAnyWidget(string.Format("GateRowMeta_%1", i)));

			if (!rowBtn)
				continue;

			SCR_ButtonBaseComponent rowComp = SCR_ButtonBaseComponent.Cast(rowBtn.FindHandler(SCR_ButtonBaseComponent));
			if (rowComp)
			{
				rowComp.m_OnClicked.Insert(OnGateRowClicked);
				rowComp.SetToggled(false, false, false);
			}

			if (rowEdge)
				rowEdge.SetVisible(false);

			if (i < localCount)
			{
				GC_SG_StargateComponent gate = m_aListedGates[i];
				rowBtn.SetVisible(true);
				if (rowName)
					rowName.SetText(gate.GetGateName());
				if (rowMeta)
					rowMeta.SetText(string.Format("%1   %2", gate.GetNormalizedAddress(), gate.GetStateLabel()));
			}
			else if (i < totalCount)
			{
				GC_SG_ExternalWorldEntry ext = m_aListedExternalWorlds[i - localCount];
				rowBtn.SetVisible(true);
				if (rowName)
					rowName.SetText(ext.m_sPlanetName);
				if (rowMeta)
					rowMeta.SetText(string.Format("%1   [OFF-WORLD]", GC_SG_GlyphRegistry.NormalizeAddress(ext.m_sAddress6)));
			}
			else
			{
				rowBtn.SetVisible(false);
			}

			m_aGateRowButtons.Insert(rowBtn);
			m_aGateRowBtnComps.Insert(rowComp);
			m_aGateRowEdges.Insert(rowEdge);
		}

		if (totalCount > 0)
			SelectGateRow(0);
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectGateRow(int rowIndex)
	{
		m_iSelectedGateRow = rowIndex;
		for (int i = 0; i < m_aGateRowBtnComps.Count(); i++)
		{
			bool selected = (i == rowIndex);
			if (m_aGateRowBtnComps[i])
				m_aGateRowBtnComps[i].SetToggled(selected, false, false);
			if (m_aGateRowEdges[i])
				m_aGateRowEdges[i].SetVisible(selected);
		}

		string addr;
		if (rowIndex >= 0 && rowIndex < m_aListedGates.Count())
		{
			addr = m_aListedGates[rowIndex].GetNormalizedAddress();
		}
		else if (rowIndex >= m_aListedGates.Count() && rowIndex < m_aListedGates.Count() + m_aListedExternalWorlds.Count())
		{
			addr = m_aListedExternalWorlds[rowIndex - m_aListedGates.Count()].m_sAddress6;
		}

		if (!addr.IsEmpty())
		{
			array<int> parsed = {};
			if (GC_SG_GlyphRegistry.ParseAddress(addr, parsed))
			{
				m_aEnteredGlyphs.Clear();
				foreach (int g : parsed)
					m_aEnteredGlyphs.Insert(g);
			}
			RefreshAddressReadout();
			RefreshGlyphHighlights();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshAddressReadout()
	{
		int origin = 0;
		if (m_TargetGate)
			origin = m_TargetGate.GetPointOfOrigin();

		for (int i = 0; i < 6; i++)
		{
			TextWidget txt = m_aChevronValueTexts[i];
			Widget bg = m_aChevronSlotBgs[i];
			Widget border = m_aChevronSlotBorders[i];
			if (i < m_aEnteredGlyphs.Count())
			{
				if (txt)
					txt.SetText(GC_SG_GlyphRegistry.FormatGlyphLabel(m_aEnteredGlyphs[i]));
				if (bg)
					bg.SetColor(Color.FromInt(COLOR_GLYPH_ACTIVE));
				if (border)
					border.SetColor(Color.FromInt(COLOR_BORDER_YELLOW));
			}
			else
			{
				if (txt)
					txt.SetText("-- ---");
				if (bg)
					bg.SetColor(Color.FromInt(COLOR_PANEL_IDLE));
				if (border)
					border.SetColor(Color.FromInt(COLOR_BORDER_MUTED));
			}
		}

		if (m_aChevronValueTexts.Count() >= 7 && m_aChevronValueTexts[6])
		{
			m_aChevronValueTexts[6].SetText(GC_SG_GlyphRegistry.FormatGlyphLabel(origin));
			bool addressComplete = (m_aEnteredGlyphs.Count() == GC_SG_GlyphRegistry.ADDRESS_LENGTH);
			if (m_aChevronSlotBgs[6])
			{
				if (addressComplete)
					m_aChevronSlotBgs[6].SetColor(Color.FromInt(COLOR_GLYPH_ACTIVE));
				else
					m_aChevronSlotBgs[6].SetColor(Color.FromInt(COLOR_PANEL_IDLE));
			}
			if (m_aChevronSlotBorders[6])
			{
				if (addressComplete)
					m_aChevronSlotBorders[6].SetColor(Color.FromInt(COLOR_BORDER_YELLOW));
				else
					m_aChevronSlotBorders[6].SetColor(Color.FromInt(COLOR_BORDER_MUTED));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshGlyphHighlights()
	{
		for (int i = 0; i < m_aGlyphBtnComps.Count(); i++)
		{
			bool active = m_aEnteredGlyphs.Contains(i);
			if (m_aGlyphBtnComps[i])
				m_aGlyphBtnComps[i].SetToggled(active, false, false);
			if (m_aGlyphBorders[i])
			{
				if (active)
					m_aGlyphBorders[i].SetColor(Color.FromInt(COLOR_BORDER_YELLOW));
				else
					m_aGlyphBorders[i].SetColor(Color.FromInt(COLOR_BORDER_GLYPH_IDLE));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshHeaderAndState()
	{
		if (!m_TargetGate)
		{
			if (m_TitleText)
				m_TitleText.SetText("RIFTGATE  /  OFFLINE");
			if (m_StatusText)
				m_StatusText.SetText("NO GATE");
			return;
		}

		if (m_TitleText)
		{
			string upperName = m_TargetGate.GetGateName();
			upperName.ToUpper();
			m_TitleText.SetText(string.Format("RIFTGATE  /  %1", upperName));
		}

		if (m_StatusText)
		{
			string msg = m_TargetGate.GetLastStatusMessage();
			if (m_TargetGate.GetGateState() != GC_SG_EGateState.IDLE)
				m_StatusText.SetText(m_TargetGate.GetStateLabel());
			else if (!msg.IsEmpty())
				m_StatusText.SetText(msg);
			else
				m_StatusText.SetText("READY");
		}

		bool canDial = (m_TargetGate.GetGateState() == GC_SG_EGateState.IDLE && m_aEnteredGlyphs.Count() == GC_SG_GlyphRegistry.ADDRESS_LENGTH);
		if (m_DialBtnComp)
			m_DialBtnComp.SetEnabled(canDial);
		else if (m_DialBtn)
			m_DialBtn.SetEnabled(canDial);

		if (m_DialBtnBorder)
		{
			if (canDial)
				m_DialBtnBorder.SetColor(Color.FromInt(COLOR_BORDER_PRIMARY));
			else
				m_DialBtnBorder.SetColor(Color.FromInt(COLOR_BORDER_DISABLED));
		}
		if (m_DialBtnLabel)
		{
			if (canDial)
				m_DialBtnLabel.SetColor(Color.FromInt(COLOR_TEXT_BRIGHT));
			else
				m_DialBtnLabel.SetColor(Color.FromInt(COLOR_TEXT_DISABLED));
		}

		bool canShutdown = (m_TargetGate.GetGateState() == GC_SG_EGateState.DIALING || m_TargetGate.GetGateState() == GC_SG_EGateState.OPEN_OUTGOING || m_TargetGate.GetGateState() == GC_SG_EGateState.OPEN_INTERWORLD);
		if (m_ShutdownBtnComp)
			m_ShutdownBtnComp.SetEnabled(canShutdown);
		else if (m_ShutdownBtn)
			m_ShutdownBtn.SetEnabled(canShutdown);

		if (m_ShutdownBtnBorder)
		{
			if (canShutdown)
				m_ShutdownBtnBorder.SetColor(Color.FromInt(COLOR_BORDER_MUTED));
			else
				m_ShutdownBtnBorder.SetColor(Color.FromInt(COLOR_BORDER_DISABLED));
		}
		if (m_ShutdownBtnLabel)
		{
			if (canShutdown)
				m_ShutdownBtnLabel.SetColor(Color.FromInt(COLOR_TEXT_BRIGHT));
			else
				m_ShutdownBtnLabel.SetColor(Color.FromInt(COLOR_TEXT_DISABLED));
		}

		// Keep directory statuses fresh
		for (int i = 0; i < m_aListedGates.Count() && i < 8; i++)
		{
			GC_SG_StargateComponent gate = m_aListedGates[i];
			TextWidget rowMeta = TextWidget.Cast(m_Root.FindAnyWidget(string.Format("GateRowMeta_%1", i)));
			if (gate && rowMeta)
				rowMeta.SetText(string.Format("%1   %2", gate.GetNormalizedAddress(), gate.GetStateLabel()));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCloseClicked(SCR_ButtonBaseComponent btn)
	{
		Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnClearClicked(SCR_ButtonBaseComponent btn)
	{
		m_aEnteredGlyphs.Clear();
		m_iSelectedGateRow = -1;
		SelectGateRow(-1);
		RefreshAddressReadout();
		RefreshGlyphHighlights();
		RefreshHeaderAndState();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBackClicked(SCR_ButtonBaseComponent btn)
	{
		if (!m_aEnteredGlyphs.IsEmpty())
			m_aEnteredGlyphs.Remove(m_aEnteredGlyphs.Count() - 1);

		m_iSelectedGateRow = -1;
		SelectGateRow(-1);
		RefreshAddressReadout();
		RefreshGlyphHighlights();
		RefreshHeaderAndState();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnDialClicked(SCR_ButtonBaseComponent btn)
	{
		if (!m_TargetGate || m_aEnteredGlyphs.Count() != GC_SG_GlyphRegistry.ADDRESS_LENGTH)
			return;

		string addr = GC_SG_GlyphRegistry.FormatAddress(m_aEnteredGlyphs);
		bool started = false;
		if (Replication.IsServer())
		{
			int playerId = SCR_PlayerController.GetLocalPlayerId();
			started = m_TargetGate.ServerRequestDial(addr, playerId);
		}
		else
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
			{
				pc.GC_SG_RequestDial(m_TargetGate.GetGateRplId(), addr);
				started = true;
			}
		}

		if (started)
			Close();
		else
			RefreshHeaderAndState();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnShutdownClicked(SCR_ButtonBaseComponent btn)
	{
		if (!m_TargetGate)
			return;

		if (Replication.IsServer())
		{
			m_TargetGate.ServerRequestShutdown();
		}
		else
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				pc.GC_SG_RequestShutdown(m_TargetGate.GetGateRplId());
		}

		Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnGateRowClicked(SCR_ButtonBaseComponent btn)
	{
		int rowIndex = m_aGateRowBtnComps.Find(btn);
		if (rowIndex < 0)
			return;

		SelectGateRow(rowIndex);
		RefreshHeaderAndState();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnGlyphButtonClicked(SCR_ButtonBaseComponent btn)
	{
		int glyphIdx = m_aGlyphBtnComps.Find(btn);
		if (glyphIdx < 0)
			return;

		OnGlyphClicked(glyphIdx);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnGlyphClicked(int glyphIdx)
	{
		if (m_aEnteredGlyphs.Contains(glyphIdx))
			m_aEnteredGlyphs.RemoveItem(glyphIdx);
		else if (m_aEnteredGlyphs.Count() < GC_SG_GlyphRegistry.ADDRESS_LENGTH)
			m_aEnteredGlyphs.Insert(glyphIdx);

		if (m_TargetGate)
			m_TargetGate.PlayLocalDHDKeySound();

		m_iSelectedGateRow = -1;
		for (int i = 0; i < m_aGateRowBtnComps.Count(); i++)
		{
			if (m_aGateRowBtnComps[i])
				m_aGateRowBtnComps[i].SetToggled(false, false, false);
			if (m_aGateRowEdges[i])
				m_aGateRowEdges[i].SetVisible(false);
		}

		RefreshAddressReadout();
		RefreshGlyphHighlights();
		RefreshHeaderAndState();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (!m_TargetGate || !m_TargetGate.GetOwner())
		{
			Close();
			return;
		}

		m_fLastStatusRefresh += tDelta;
		if (m_fLastStatusRefresh >= 0.15)
		{
			m_fLastStatusRefresh = 0.0;
			RefreshHeaderAndState();
		}
	}
}
