#!/usr/bin/env python3
"""Generates Enfusion configs, UI layout, prefabs, test world, and .meta files for gc-stargate."""

from pathlib import Path
import math

ROOT = Path(r"G:\GC Missions\gc-stargate")

GUID_MENU_CONF = "C747AFB6B750CE9A"  # Must match base game for additive MenuPreset merge
GUID_DIAL_LAYOUT = "6E53473100000301"

GUID_PF_GLYPH_RING = "6E53473100000401"
GUID_PF_CHEVRON = "6E53473100000402"
GUID_PF_EVENT_HORIZON = "6E53473100000403"
GUID_PF_KAWOOSH = "6E53473100000404"
GUID_PF_DHD_DOME = "6E53473100000405"
GUID_PF_STARGATE = "6E53473100000410"
GUID_PF_DHD = "6E53473100000411"

GUID_WORLD = "6E53473100000500"

FONT_REG = "{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt"
FONT_BOLD = "{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt"

GATE_CENTER_Y = 3.05


def write_meta(path: Path, guid: str, rel_path: str, res_class: str):
    content = f"""MetaFileClass {{
 Name "{{{guid}}}{rel_path}"
 Configurations {{
  {res_class} PC {{
  }}
  {res_class} XBOX_ONE : PC {{
  }}
  {res_class} XBOX_SERIES : PC {{
  }}
  {res_class} PS4 : PC {{
  }}
  {res_class} PS5 : PC {{
  }}
  {res_class} HEADLESS : PC {{
  }}
 }}
}}
"""
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


def gen_menu_config():
    p = ROOT / "Configs" / "System" / "chimeraMenus.conf"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(f"""MenuManager {{
 MenuPresets {{
  MenuPreset GC_SG_DialMenu {{
   Layout "{{{GUID_DIAL_LAYOUT}}}UI/layouts/Stargate/GC_SG_DialMenu.layout"
   ActionContext "MenuContext"
   Class "GC_SG_DialMenu"
  }}
 }}
}}
""", encoding="utf-8")
    write_meta(ROOT / "Configs" / "System" / "chimeraMenus.conf.meta", GUID_MENU_CONF, "Configs/System/chimeraMenus.conf", "CONFResourceClass")


def uid(tag: int) -> str:
    return f"6E534731{tag:08X}"


def gen_dial_menu_layout():
    """Generates monochrome translucent charcoal + yellow-state-only Dial Menu layout."""
    c_id = 0x1000

    def next_id():
        nonlocal c_id
        c_id += 1
        return uid(c_id)

    def make_text(name: str, text: str, size: int, color: str, bold: bool = False, extra_slot: str = ""):
        font = FONT_BOLD if bold else FONT_REG
        return f"""TextWidgetClass "{{{next_id()}}}" {{
 Name "{name}"
 {extra_slot}
 Color {color}
 Text "{text}"
 "Font Size" {size}
 "Min Font Size" {max(10, size - 2)}
 "Ignore Cursor" 1
 FontProperties FontProperties "{{{next_id()}}}" {{
  Font "{font}"
 }}
}}"""

    # Build 8 Known Gate row buttons (hidden when unused)
    gate_rows = []
    for i in range(8):
        gate_rows.append(f"""ButtonWidgetClass "{{{next_id()}}}" {{
 Name "GateRowBtn_{i}"
 Slot LayoutSlot "{{{next_id()}}}" {{
  HorizontalAlign 3
  Padding 0 0 0 6
 }}
 Color 1 1 1 0
 components {{
  SCR_ButtonBaseComponent "{{{next_id()}}}" {{
   m_fAnimationTime 0.05
   m_bCanBeToggled 1
   m_BackgroundDefault 1 1 1 0
   m_BackgroundHovered 1 1 1 0.07
   m_BackgroundSelected 0.90 0.68 0.14 0.22
   m_BackgroundSelectedHovered 0.90 0.68 0.14 0.30
   m_BackgroundClicked 0.90 0.68 0.14 0.40
   m_bShowBorderOnHover 0
   m_bShowBorderOnFocus 0
  }}
 }}
 {{
  SizeLayoutWidgetClass "{{{next_id()}}}" {{
   Name "GateRowSize_{i}"
   Slot ButtonWidgetSlot "{{{next_id()}}}" {{
    HorizontalAlign 3
    VerticalAlign 3
   }}
   AllowWidthOverride 1
   WidthOverride 246
   AllowHeightOverride 1
   HeightOverride 54
   "Ignore Cursor" 1
   {{
    OverlayWidgetClass "{{{next_id()}}}" {{
     Name "GateRowOvl_{i}"
     Slot AlignableSlot "{{{next_id()}}}" {{
      HorizontalAlign 3
      VerticalAlign 3
     }}
     "Ignore Cursor" 1
     {{
      PanelWidgetClass "{{{next_id()}}}" {{
       Name "Background"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 3
       }}
       Color 1 1 1 0
       style full
       "Ignore Cursor" 1
      }}
      FrameWidgetClass "{{{next_id()}}}" {{
       Name "GateRowEdgeWrap_{i}"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 3
       }}
       "Ignore Cursor" 1
       {{
        PanelWidgetClass "{{{next_id()}}}" {{
         Name "GateRowEdge_{i}"
         Slot FrameWidgetSlot "{{{next_id()}}}" {{
          Anchor 0 0 0 1
          OffsetLeft 0
          OffsetTop 0
          OffsetRight -3
          OffsetBottom 0
         }}
         Color 0.95 0.72 0.12 1
         style full
         "Ignore Cursor" 1
        }}
       }}
      }}
      VerticalLayoutWidgetClass "{{{next_id()}}}" {{
       Name "GateRowTxtWrap_{i}"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 1
        Padding 14 6 8 6
       }}
       "Ignore Cursor" 1
       {{
        {make_text(f"GateRowName_{i}", "GATE NAME", 16, "0.95 0.96 0.98 1", True)}
        {make_text(f"GateRowMeta_{i}", "00-00-00-00-00-00   READY", 12, "0.62 0.65 0.70 1", False)}
       }}
      }}
     }}
    }}
   }}
  }}
 }}
}}""")

    # Build 7 chevron readout slots (monochrome default; outline yellow when filled/locked)
    chevron_slots = []
    for i in range(7):
        lbl = f"CH {i + 1}" if i < 6 else "ORIG"
        chevron_slots.append(f"""SizeLayoutWidgetClass "{{{next_id()}}}" {{
 Name "ChevronSlot_{i}"
 Slot LayoutSlot "{{{next_id()}}}" {{
  Padding 0 0 8 0
 }}
 AllowWidthOverride 1
 WidthOverride 84
 AllowHeightOverride 1
 HeightOverride 46
 "Ignore Cursor" 1
 {{
  OverlayWidgetClass "{{{next_id()}}}" {{
   Name "ChevronOvl_{i}"
   Slot AlignableSlot "{{{next_id()}}}" {{
    HorizontalAlign 3
    VerticalAlign 3
   }}
   "Ignore Cursor" 1
   {{
    PanelWidgetClass "{{{next_id()}}}" {{
     Name "ChevronBg_{i}"
     Slot OverlayWidgetSlot "{{{next_id()}}}" {{
      HorizontalAlign 3
      VerticalAlign 3
     }}
     Color 0.030 0.033 0.040 0.90
     style full
     "Ignore Cursor" 1
    }}
    PanelWidgetClass "{{{next_id()}}}" {{
     Name "ChevronBorder_{i}"
     Slot OverlayWidgetSlot "{{{next_id()}}}" {{
      HorizontalAlign 3
      VerticalAlign 3
     }}
     Color 0.28 0.30 0.35 0.85
     style outline_2px
     "Ignore Cursor" 1
    }}
    VerticalLayoutWidgetClass "{{{next_id()}}}" {{
     Name "ChevronTxtWrap_{i}"
     Slot OverlayWidgetSlot "{{{next_id()}}}" {{
      HorizontalAlign 3
      VerticalAlign 1
      Padding 8 4 4 4
     }}
     "Ignore Cursor" 1
     {{
      {make_text(f"ChevronHdr_{i}", lbl, 11, "0.60 0.63 0.69 1", False)}
      {make_text(f"ChevronVal_{i}", "-- ---", 13, "0.96 0.97 0.99 1", True)}
     }}
    }}
   }}
  }}
 }}
}}""")

    # Build 39 glyph selector buttons in 6 rows x 7 columns
    glyph_rows = []
    for row in range(6):
        btns = []
        for col in range(7):
            gi = row * 7 + col
            if gi >= 39:
                break
            g_slot = f'Slot OverlayWidgetSlot "{{{next_id()}}}" {{\n       HorizontalAlign 1\n       VerticalAlign 1\n      }}'
            btns.append(f"""ButtonWidgetClass "{{{next_id()}}}" {{
 Name "GlyphBtn_{gi}"
 Slot LayoutSlot "{{{next_id()}}}" {{
  Padding 0 0 6 0
 }}
 Color 1 1 1 0
 components {{
  SCR_ButtonBaseComponent "{{{next_id()}}}" {{
   m_fAnimationTime 0.05
   m_bCanBeToggled 1
   m_BackgroundDefault 0.030 0.033 0.040 0.92
   m_BackgroundHovered 0.095 0.102 0.118 0.96
   m_BackgroundSelected 0.85 0.62 0.10 0.22
   m_BackgroundSelectedHovered 0.85 0.62 0.10 0.30
   m_BackgroundClicked 0.90 0.68 0.14 0.40
   m_bShowBorderOnHover 0
   m_bShowBorderOnFocus 0
  }}
 }}
 {{
  SizeLayoutWidgetClass "{{{next_id()}}}" {{
   Name "GlyphSz_{gi}"
   Slot ButtonWidgetSlot "{{{next_id()}}}" {{
    HorizontalAlign 3
    VerticalAlign 3
   }}
   AllowWidthOverride 1
   WidthOverride 86
   AllowHeightOverride 1
   HeightOverride 42
   "Ignore Cursor" 1
   {{
    OverlayWidgetClass "{{{next_id()}}}" {{
     Name "GlyphOvl_{gi}"
     Slot AlignableSlot "{{{next_id()}}}" {{
      HorizontalAlign 3
      VerticalAlign 3
     }}
     "Ignore Cursor" 1
     {{
      PanelWidgetClass "{{{next_id()}}}" {{
       Name "Background"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 3
       }}
       Color 0.030 0.033 0.040 0.92
       style full
       "Ignore Cursor" 1
      }}
      PanelWidgetClass "{{{next_id()}}}" {{
       Name "GlyphBorder_{gi}"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 3
       }}
       Color 0.24 0.26 0.31 0.80
       style outline_2px
       "Ignore Cursor" 1
      }}
      {make_text(f"GlyphLbl_{gi}", f"{gi:02d}", 13, "0.95 0.96 0.98 1", True, g_slot)}
     }}
    }}
   }}
  }}
 }}
}}""")
        glyph_rows.append(f"""HorizontalLayoutWidgetClass "{{{next_id()}}}" {{
 Name "GlyphRow_{row}"
 Slot LayoutSlot "{{{next_id()}}}" {{
  Padding 0 0 0 6
 }}
 {{
{chr(10).join(btns)}
 }}
}}""")

    def action_btn(name: str, label: str, width: int, primary: bool = False):
        border = "0.52 0.55 0.62 0.90" if primary else "0.28 0.30 0.35 0.85"
        fill = "0.042 0.046 0.055 0.94" if primary else "0.030 0.033 0.040 0.92"
        hover = "0.105 0.112 0.128 0.98" if primary else "0.090 0.096 0.110 0.96"
        a_slot = f'Slot OverlayWidgetSlot "{{{next_id()}}}" {{\n       HorizontalAlign 1\n       VerticalAlign 1\n      }}'
        return f"""ButtonWidgetClass "{{{next_id()}}}" {{
 Name "{name}"
 Slot LayoutSlot "{{{next_id()}}}" {{
  Padding 0 0 8 0
 }}
 Color 1 1 1 0
 components {{
  SCR_ButtonBaseComponent "{{{next_id()}}}" {{
   m_fAnimationTime 0.05
   m_bCanBeToggled 0
   m_BackgroundDefault {fill}
   m_BackgroundHovered {hover}
   m_BackgroundClicked 0.90 0.68 0.14 0.40
   m_bShowBorderOnHover 0
   m_bShowBorderOnFocus 0
  }}
 }}
 {{
  SizeLayoutWidgetClass "{{{next_id()}}}" {{
   Name "{name}_Sz"
   Slot ButtonWidgetSlot "{{{next_id()}}}" {{
    HorizontalAlign 3
    VerticalAlign 3
   }}
   AllowWidthOverride 1
   WidthOverride {width}
   AllowHeightOverride 1
   HeightOverride 36
   "Ignore Cursor" 1
   {{
    OverlayWidgetClass "{{{next_id()}}}" {{
     Name "{name}_Ovl"
     Slot AlignableSlot "{{{next_id()}}}" {{
      HorizontalAlign 3
      VerticalAlign 3
     }}
     "Ignore Cursor" 1
     {{
      PanelWidgetClass "{{{next_id()}}}" {{
       Name "Background"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 3
       }}
       Color {fill}
       style full
       "Ignore Cursor" 1
      }}
      PanelWidgetClass "{{{next_id()}}}" {{
       Name "{name}_Border"
       Slot OverlayWidgetSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        VerticalAlign 3
       }}
       Color {border}
       style outline_2px
       "Ignore Cursor" 1
      }}
      {make_text(f"{name}_Lbl", label, 13, "0.97 0.98 0.99 1", True, a_slot)}
     }}
    }}
   }}
  }}
 }}
}}"""

    hdr_title_slot = f'Slot LayoutSlot "{{{next_id()}}}" {{\n         VerticalAlign 1\n        }}'
    hdr_status_slot = f'Slot LayoutSlot "{{{next_id()}}}" {{\n         HorizontalAlign 2\n         VerticalAlign 1\n        }}'
    known_hdr_slot = f'Slot LayoutSlot "{{{next_id()}}}" {{\n           Padding 4 0 0 10\n          }}'
    addr_hdr_slot = f'Slot LayoutSlot "{{{next_id()}}}" {{\n           Padding 0 0 0 8\n          }}'
    glyphs_hdr_slot = f'Slot LayoutSlot "{{{next_id()}}}" {{\n           Padding 0 0 0 8\n          }}'

    layout = f"""FrameWidgetClass {{
 Name "rootFrame"
 Slot FrameWidgetSlot "{{{next_id()}}}" {{
  Anchor 0 0 1 1
  OffsetLeft 0
  OffsetTop 0
  OffsetRight 0
  OffsetBottom 0
 }}
 {{
  BlurWidgetClass "{{{next_id()}}}" {{
   Name "BackgroundBlur"
   Slot FrameWidgetSlot "{{{next_id()}}}" {{
    Anchor 0 0 1 1
    OffsetLeft 0
    OffsetTop 0
    OffsetRight 0
    OffsetBottom 0
   }}
   Color 0.25 0.27 0.30 1
   Intensity 0.65
   "Ignore Cursor" 1
  }}
  PanelWidgetClass "{{{next_id()}}}" {{
   Name "BackdropTint"
   Slot FrameWidgetSlot "{{{next_id()}}}" {{
    Anchor 0 0 1 1
    OffsetLeft 0
    OffsetTop 0
    OffsetRight 0
    OffsetBottom 0
   }}
   Color 0.005 0.006 0.008 0.50
   style full
   "Ignore Cursor" 1
  }}
  FrameWidgetClass "{{{next_id()}}}" {{
   Name "PanelRoot"
   Slot FrameWidgetSlot "{{{next_id()}}}" {{
    Anchor 0.5 0.5 0.5 0.5
    PositionX 0
    OffsetLeft 0
    PositionY 0
    OffsetTop 0
    SizeX 980
    OffsetRight -980
    SizeY 544
    OffsetBottom -544
    Alignment 0.5 0.5
   }}
   {{
    PanelWidgetClass "{{{next_id()}}}" {{
     Name "PanelBg"
     Slot FrameWidgetSlot "{{{next_id()}}}" {{
      Anchor 0 0 1 1
      OffsetLeft 0
      OffsetTop 0
      OffsetRight 0
      OffsetBottom 0
     }}
     Color 0.014 0.016 0.020 0.90
     style full
     "Ignore Cursor" 1
    }}
    PanelWidgetClass "{{{next_id()}}}" {{
     Name "PanelBorder"
     Slot FrameWidgetSlot "{{{next_id()}}}" {{
      Anchor 0 0 1 1
      OffsetLeft 0
      OffsetTop 0
      OffsetRight 0
      OffsetBottom 0
     }}
     Color 0.22 0.24 0.28 0.85
     style outline_2px
     "Ignore Cursor" 1
    }}
    VerticalLayoutWidgetClass "{{{next_id()}}}" {{
     Name "MainVertical"
     Slot FrameWidgetSlot "{{{next_id()}}}" {{
      Anchor 0 0 1 1
      OffsetLeft 1
      OffsetTop 1
      OffsetRight 1
      OffsetBottom 1
     }}
     {{
      HorizontalLayoutWidgetClass "{{{next_id()}}}" {{
       Name "HeaderBar"
       Slot LayoutSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        Padding 24 14 24 14
       }}
       {{
        {make_text("HeaderTitle", "STARGATE  /  SGC ALPHA", 22, "0.95 0.96 0.98 1", True, hdr_title_slot)}
        FrameWidgetClass "{{{next_id()}}}" {{
         Name "HeaderSpacer"
         Slot LayoutSlot "{{{next_id()}}}" {{
          SizeMode Fill
          FillWeight 1
         }}
         "Ignore Cursor" 1
        }}
        {make_text("HeaderStatus", "READY", 14, "0.68 0.70 0.75 1", True, hdr_status_slot)}
       }}
      }}
      SizeLayoutWidgetClass "{{{next_id()}}}" {{
       Name "HeaderDividerSz"
       Slot LayoutSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
       }}
       AllowHeightOverride 1
       HeightOverride 1
       "Ignore Cursor" 1
       {{
        PanelWidgetClass "{{{next_id()}}}" {{
         Name "HeaderDivider"
         Slot AlignableSlot "{{{next_id()}}}" {{
          HorizontalAlign 3
          VerticalAlign 3
         }}
         Color 0.16 0.18 0.21 0.75
         style full
         "Ignore Cursor" 1
        }}
       }}
      }}
      HorizontalLayoutWidgetClass "{{{next_id()}}}" {{
       Name "BodyRow"
       Slot LayoutSlot "{{{next_id()}}}" {{
        SizeMode Fill
        FillWeight 1
        HorizontalAlign 3
        VerticalAlign 3
       }}
       {{
        VerticalLayoutWidgetClass "{{{next_id()}}}" {{
         Name "Sidebar"
         Slot LayoutSlot "{{{next_id()}}}" {{
          Padding 16 14 14 14
          VerticalAlign 3
         }}
         {{
          {make_text("KnownGatesHdr", "KNOWN GATES", 12, "0.52 0.55 0.60 1", True, known_hdr_slot)}
          SizeLayoutWidgetClass "{{{next_id()}}}" {{
           Name "KnownGatesScrollSz"
           Slot LayoutSlot "{{{next_id()}}}" {{
            SizeMode Fill
            FillWeight 1
            HorizontalAlign 3
            VerticalAlign 3
           }}
           AllowWidthOverride 1
           WidthOverride 246
           {{
            ScrollLayoutWidgetClass "{{{next_id()}}}" {{
             Name "KnownGatesScroll"
             Slot AlignableSlot "{{{next_id()}}}" {{
              HorizontalAlign 3
              VerticalAlign 3
             }}
             {{
              VerticalLayoutWidgetClass "{{{next_id()}}}" {{
               Name "KnownGatesList"
               Slot AlignableSlot "{{{next_id()}}}" {{
                HorizontalAlign 3
                VerticalAlign 0
               }}
               {{
{chr(10).join(gate_rows)}
               }}
              }}
             }}
            }}
           }}
          }}
         }}
        }}
        SizeLayoutWidgetClass "{{{next_id()}}}" {{
         Name "SidebarDividerSz"
         Slot LayoutSlot "{{{next_id()}}}" {{
          VerticalAlign 3
         }}
         AllowWidthOverride 1
         WidthOverride 1
         "Ignore Cursor" 1
         {{
          PanelWidgetClass "{{{next_id()}}}" {{
           Name "SidebarDivider"
           Slot AlignableSlot "{{{next_id()}}}" {{
            HorizontalAlign 3
            VerticalAlign 3
           }}
           Color 0.16 0.18 0.21 0.75
           style full
           "Ignore Cursor" 1
          }}
         }}
        }}
        VerticalLayoutWidgetClass "{{{next_id()}}}" {{
         Name "DialColumn"
         Slot LayoutSlot "{{{next_id()}}}" {{
          SizeMode Fill
          FillWeight 1
          Padding 24 14 20 12
          HorizontalAlign 3
          VerticalAlign 3
         }}
         {{
          {make_text("AddressHdr", "ADDRESS", 12, "0.52 0.55 0.60 1", True, addr_hdr_slot)}
          HorizontalLayoutWidgetClass "{{{next_id()}}}" {{
           Name "ChevronStrip"
           Slot LayoutSlot "{{{next_id()}}}" {{
            Padding 0 0 0 14
           }}
           {{
{chr(10).join(chevron_slots)}
           }}
          }}
          {make_text("GlyphsHdr", "GLYPHS", 12, "0.52 0.55 0.60 1", True, glyphs_hdr_slot)}
          VerticalLayoutWidgetClass "{{{next_id()}}}" {{
           Name "GlyphGrid"
           Slot LayoutSlot "{{{next_id()}}}" {{
            SizeMode Fill
            FillWeight 1
           }}
           {{
{chr(10).join(glyph_rows)}
           }}
          }}
         }}
        }}
       }}
      }}
      SizeLayoutWidgetClass "{{{next_id()}}}" {{
       Name "FooterDividerSz"
       Slot LayoutSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
       }}
       AllowHeightOverride 1
       HeightOverride 1
       "Ignore Cursor" 1
       {{
        PanelWidgetClass "{{{next_id()}}}" {{
         Name "FooterDivider"
         Slot AlignableSlot "{{{next_id()}}}" {{
          HorizontalAlign 3
          VerticalAlign 3
         }}
         Color 0.16 0.18 0.21 0.75
         style full
         "Ignore Cursor" 1
        }}
       }}
      }}
      HorizontalLayoutWidgetClass "{{{next_id()}}}" {{
       Name "FooterBar"
       Slot LayoutSlot "{{{next_id()}}}" {{
        HorizontalAlign 3
        Padding 20 10 12 10
       }}
       {{
        {action_btn("BtnClear", "CLEAR", 86, False)}
        {action_btn("BtnBack", "BACK", 86, False)}
        {action_btn("BtnClose", "CLOSE", 86, False)}
        FrameWidgetClass "{{{next_id()}}}" {{
         Name "FooterSpacer"
         Slot LayoutSlot "{{{next_id()}}}" {{
          SizeMode Fill
          FillWeight 1
         }}
         "Ignore Cursor" 1
        }}
        {action_btn("BtnShutdown", "SHUT DOWN", 118, False)}
        {action_btn("BtnDial", "DIAL", 112, True)}
       }}
      }}
     }}
    }}
   }}
  }}
 }}
}}
"""
    p = ROOT / "UI" / "layouts" / "Stargate" / "GC_SG_DialMenu.layout"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(layout, encoding="utf-8")
    write_meta(ROOT / "UI" / "layouts" / "Stargate" / "GC_SG_DialMenu.layout.meta", GUID_DIAL_LAYOUT, "UI/layouts/Stargate/GC_SG_DialMenu.layout", "LayoutResourceClass")


def gen_prefabs():
    pf_dir = ROOT / "Prefabs" / "Props" / "Stargate"
    pf_dir.mkdir(parents=True, exist_ok=True)

    # Child prefabs
    children = [
        ("GC_SG_GlyphRing.et", GUID_PF_GLYPH_RING, "6E53473100000202", "Assets/Props/Stargate/SG_GlyphRing.xob", False, 1),
        ("GC_SG_Chevron.et", GUID_PF_CHEVRON, "6E53473100000203", "Assets/Props/Stargate/SG_Chevron.xob", True, 0),
        ("GC_SG_EventHorizon.et", GUID_PF_EVENT_HORIZON, "6E53473100000204", "Assets/Props/Stargate/SG_EventHorizon.xob", True, 1),
        ("GC_SG_Kawoosh.et", GUID_PF_KAWOOSH, "6E53473100000205", "Assets/Props/Stargate/SG_Kawoosh.xob", True, 1),
        ("GC_SG_DHD_Dome.et", GUID_PF_DHD_DOME, "6E53473100000207", "Assets/Props/Stargate/SG_DHD_Dome.xob", True, 0),
    ]
    for fname, pf_guid, xob_guid, xob_path, has_param, emissive in children:
        param_block = ""
        if has_param:
            param_block = f"""  ParametricMaterialInstanceComponent "{{{pf_guid[:14]}02}}" {{
   EmissiveMultiplier {emissive}
  }}
"""
        body = f"""GenericEntity {{
 ID "{pf_guid}"
 components {{
  MeshObject "{{{pf_guid[:14]}01}}" {{
   Object "{{{xob_guid}}}{xob_path}"
  }}
{param_block}  Hierarchy "{{{pf_guid[:14]}03}}" {{
  }}
 }}
}}
"""
        (pf_dir / fname).write_text(body, encoding="utf-8")
        write_meta(pf_dir / f"{fname}.meta", pf_guid, f"Prefabs/Props/Stargate/{fname}", "EntityTemplateResourceClass")

    # 9 Chevron EntitySlotInfo entries evenly spaced every 40° (Chevron_0 at 12 o'clock)
    chevron_slots = []
    for i in range(9):
        deg_cw = i * 40.0
        # Position on ring perimeter at radius 3.12m around (0, GATE_CENTER_Y, 0)
        # Angle 0 -> top (+Y): x = sin(deg), y = GATE_CENTER_Y + cos(deg)
        rad = math.radians(deg_cw)
        rx = 2.98 * math.sin(rad)
        ry = GATE_CENTER_Y + 2.98 * math.cos(rad)
        # Rotate chevron around Z so its nose (-Y) points inward toward gate center
        # At 12 o'clock (deg=0), angleZ=0; at 90 deg (+X), angleZ=-90 deg
        ang_z = -deg_cw
        chevron_slots.append(f"""    EntitySlotInfo Chevron_{i} {{
     Offset {rx:.4f} {ry:.4f} 0
     Angles 0 0 {ang_z:.2f}
     Prefab "{{{GUID_PF_CHEVRON}}}Prefabs/Props/Stargate/GC_SG_Chevron.et"
    }}""")

    stargate_et = f"""GenericEntity {{
 ID "{GUID_PF_STARGATE}"
 components {{
  MeshObject "{{6E53473100000421}}" {{
   Object "{{6E53473100000201}}Assets/Props/Stargate/SG_OuterRing.xob"
  }}
  RigidBody "{{6E53473100000422}}" {{
   ModelGeometry 1
   Static 1
  }}
  Hierarchy "{{6E53473100000423}}" {{
  }}
  RplComponent "{{6E53473100000424}}" {{
   Enabled 1
  }}
  SlotManagerComponent "{{6E53473100000425}}" {{
   Slots {{
    EntitySlotInfo GlyphRing {{
     Offset 0 {GATE_CENTER_Y:.2f} 0
     Prefab "{{{GUID_PF_GLYPH_RING}}}Prefabs/Props/Stargate/GC_SG_GlyphRing.et"
    }}
    EntitySlotInfo EventHorizon {{
     Offset 0 {GATE_CENTER_Y:.2f} 0
     Prefab "{{{GUID_PF_EVENT_HORIZON}}}Prefabs/Props/Stargate/GC_SG_EventHorizon.et"
    }}
    EntitySlotInfo KawooshVortex {{
     Offset 0 {GATE_CENTER_Y:.2f} 0
     Prefab "{{{GUID_PF_KAWOOSH}}}Prefabs/Props/Stargate/GC_SG_Kawoosh.et"
    }}
{chr(10).join(chevron_slots)}
   }}
  }}
  GC_SG_StargateComponent "{{6E53473100000426}}" {{
   m_sGateName "Gate Alpha"
   m_sGateAddress "01-05-12-19-27-34"
   m_iPointOfOrigin 0
   m_bDiscoverableInDirectory 1
   m_fChevronDialDuration 1.1
   m_fMaxOpenDuration 2280
   m_bLethalKawoosh 1
   m_bAllowVehicles 1
   m_fApertureRadius 2.25
   m_fExitForwardOffset 1.8
  }}
  ActionsManagerComponent "{{6E53473100000427}}" {{
   ActionContexts {{
    UserActionContext "{{6E53473100000428}}" {{
     ContextName "stargate_controls"
     Position PointInfo "{{6E53473100000429}}" {{
      Offset 0 1.4 1.3
     }}
     Radius 2.8
    }}
   }}
   additionalActions {{
    GC_SG_DialUserAction "{{6E5347310000042A}}" {{
     ParentContextList {{
      "stargate_controls"
     }}
     VisibilityRange 4.5
    }}
    GC_SG_ShutdownUserAction "{{6E5347310000042B}}" {{
     ParentContextList {{
      "stargate_controls"
     }}
     VisibilityRange 4.5
    }}
   }}
  }}
 }}
}}
"""
    (pf_dir / "GC_SG_Stargate.et").write_text(stargate_et, encoding="utf-8")
    write_meta(pf_dir / "GC_SG_Stargate.et.meta", GUID_PF_STARGATE, "Prefabs/Props/Stargate/GC_SG_Stargate.et", "EntityTemplateResourceClass")

    # DHD prefab
    dhd_et = f"""GenericEntity {{
 ID "{GUID_PF_DHD}"
 components {{
  MeshObject "{{6E53473100000431}}" {{
   Object "{{6E53473100000206}}Assets/Props/Stargate/SG_DHD.xob"
  }}
  RigidBody "{{6E53473100000432}}" {{
   ModelGeometry 1
   Static 1
  }}
  Hierarchy "{{6E53473100000433}}" {{
  }}
  RplComponent "{{6E53473100000434}}" {{
   Enabled 1
  }}
  SlotManagerComponent "{{6E53473100000435}}" {{
   Slots {{
    EntitySlotInfo Dome {{
     Offset 0 1.13 -0.05
     Angles 26 0 0
     Prefab "{{{GUID_PF_DHD_DOME}}}Prefabs/Props/Stargate/GC_SG_DHD_Dome.et"
    }}
   }}
  }}
  GC_SG_DHDComponent "{{6E53473100000436}}" {{
   m_sLinkedGateName ""
   m_fAutoLinkRadius 35
  }}
  ActionsManagerComponent "{{6E53473100000437}}" {{
   ActionContexts {{
    UserActionContext "{{6E53473100000438}}" {{
     ContextName "dhd_controls"
     Position PointInfo "{{6E53473100000439}}" {{
      Offset 0 1.05 -0.2
     }}
     Radius 2.0
    }}
   }}
   additionalActions {{
    GC_SG_DialUserAction "{{6E5347310000043A}}" {{
     ParentContextList {{
      "dhd_controls"
     }}
     VisibilityRange 3.5
    }}
    GC_SG_ShutdownUserAction "{{6E5347310000043B}}" {{
     ParentContextList {{
      "dhd_controls"
     }}
     VisibilityRange 3.5
    }}
   }}
  }}
 }}
}}
"""
    (pf_dir / "GC_SG_DHD.et").write_text(dhd_et, encoding="utf-8")
    write_meta(pf_dir / "GC_SG_DHD.et.meta", GUID_PF_DHD, "Prefabs/Props/Stargate/GC_SG_DHD.et", "EntityTemplateResourceClass")


def gen_test_world():
    wdir = ROOT / "worlds" / "StargateTest"
    ldir = wdir / "StargateTest_Layers"
    ldir.mkdir(parents=True, exist_ok=True)
    (wdir / "StargateTest.ent").write_text('SubScene {\n Parent "{A9806AF617972E97}worlds/Arland/Arland.ent"\n}\n', encoding="utf-8")
    write_meta(wdir / "StargateTest.ent.meta", GUID_WORLD, "worlds/StargateTest/StargateTest.ent", "ENTResourceClass")

    # 3 gates across Arland (terrain heights refined in Workbench edit-mode pass)
    layer = f"""SCR_BaseGameMode StargateTest_GameMode : "{{1B76F75A3175E85C}}Prefabs/MP/Modes/Plain/GameMode_Plain.et" {{
 coords 1430 39.2 2560
}}
SCR_SpawnPoint SG_Spawn_SGC : "{{5A2220DD0C16958B}}Prefabs/MP/Spawning/SpawnPoint_US.et" {{
 coords 1430 39.2 2574
 angles 0 180 0
}}
GenericEntity SG_Gate_SGC : "{{{GUID_PF_STARGATE}}}Prefabs/Props/Stargate/GC_SG_Stargate.et" {{
 components {{
  GC_SG_StargateComponent "{{6E53473100000426}}" {{
   m_sGateName "SGC Alpha"
   m_sGateAddress "01-05-12-19-27-34"
   m_iPointOfOrigin 0
   m_bDiscoverableInDirectory 1
  }}
 }}
 coords 1430 39.15 2560
 angles 0 0 0
}}
GenericEntity SG_DHD_SGC : "{{{GUID_PF_DHD}}}Prefabs/Props/Stargate/GC_SG_DHD.et" {{
 components {{
  GC_SG_DHDComponent "{{6E53473100000436}}" {{
   m_sLinkedGateName "SGC Alpha"
  }}
 }}
 coords 1434.2 39.15 2566.5
 angles 0 155 0
}}
GenericEntity SG_Gate_Abydos : "{{{GUID_PF_STARGATE}}}Prefabs/Props/Stargate/GC_SG_Stargate.et" {{
 components {{
  GC_SG_StargateComponent "{{6E53473100000426}}" {{
   m_sGateName "P3X-888 Abydos"
   m_sGateAddress "26-06-14-31-11-29"
   m_iPointOfOrigin 1
   m_bDiscoverableInDirectory 1
  }}
 }}
 coords 2180 86.0 2180
 angles 0 220 0
}}
GenericEntity SG_DHD_Abydos : "{{{GUID_PF_DHD}}}Prefabs/Props/Stargate/GC_SG_DHD.et" {{
 components {{
  GC_SG_DHDComponent "{{6E53473100000436}}" {{
   m_sLinkedGateName "P3X-888 Abydos"
  }}
 }}
 coords 2174.5 86.0 2176.0
 angles 0 30 0
}}
GenericEntity SG_Gate_Chulak : "{{{GUID_PF_STARGATE}}}Prefabs/Props/Stargate/GC_SG_Stargate.et" {{
 components {{
  GC_SG_StargateComponent "{{6E53473100000426}}" {{
   m_sGateName "P2X-416 Chulak"
   m_sGateAddress "18-02-30-12-25-33"
   m_iPointOfOrigin 2
   m_bDiscoverableInDirectory 1
  }}
 }}
 coords 1180 39.0 2960
 angles 0 90 0
}}
GenericEntity SG_DHD_Chulak : "{{{GUID_PF_DHD}}}Prefabs/Props/Stargate/GC_SG_DHD.et" {{
 components {{
  GC_SG_DHDComponent "{{6E53473100000436}}" {{
   m_sLinkedGateName "P2X-416 Chulak"
  }}
 }}
 coords 1186.5 39.0 2964.2
 angles 0 250 0
}}
"""
    (ldir / "default.layer").write_text(layer, encoding="utf-8")


def main():
    gen_menu_config()
    gen_dial_menu_layout()
    gen_prefabs()
    gen_test_world()
    print("Generated configs, UI layout, prefabs, and StargateTest world.")


if __name__ == "__main__":
    main()
