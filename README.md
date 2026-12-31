# Global Conflicts Sungate (`gc-sungate`)

Reusable Arma Reforger portal/ring-dialer mod, **Rift Operations Command (ROC)** underground bunker (`Granite Peak Complex — Level 28`), operator loadouts, and GC Lobby mission prefabs.

- **Addon ID:** `GlobalConflictsSungate`
- **Addon GUID:** `6E53473100000001`
- **Title:** `Global Conflicts Sungate`

## Features

- **Sungates (`GC_SG_Sungate.et` / `GC_SG_Sungate_SGC.et`)**
  - Alternating CW/CCW inner ring rotation with quintic smoothstep easing, dynamic arc-based duration, and synchronized ring-spin audio.
  - Top encoding chevron clamp-in/hold/retract hand-off animation across all 7 locking steps, plus a 7th-chevron tension beat and unstable eruption vortex (`kawoosh`).
  - Animated Titanium Aperture Shield (Iris) support, dynamic drone transit, and multi-map interworld jump hooks.
- **3D Interactable Ring Dialers & ROC Dialing Computers**
  - Physical 3D crystal keycaps, Center Dome / Execute Dial button, Iris indicator beacon, and cycle/clear controls (`GC_SG_DHD.et`, `GC_SG_SGC_Console.et`).
  - Non-blocking top-right on-screen address hint HUD (`GC_SG_DialHintHUD.layout`) showing target name, 6-symbol address, highlighted next key, and entered buffer.
  - Off-world Ring Dialers light preview chevrons `1–6` live on each key press and default to `ROC Prime`.
- **Granite Peak Complex (Level 28)**
  - Reusable underground ROC bunker composition (`GC_SG_SGC_Complete.et`) with gateroom, embarkation ramp, control room, hallways, and troop assembly/briefing room.
- **Operator Loadouts & Groups**
  - 17 `Character_GC_SGC_*.et` character prefabs and 8 native `US` `Group_GC_SGC_*.et` groups (four 4-man `RG` recon/assault teams + HQ, Security, Heavy Weapons & Demo, and Medevac).
- **Example GC Lobby Mission**
  - `COOP (20-38) Pyramid Recovery` on **Anizay** (`worlds/Sungate_PyramidOp/`, `Missions/COOP38_Sungate_PyramidOp.conf`): 17:15 clear dusk, 7 GC briefing pages, black auto-framed AO, 120s setup zone, 38 playable US slots, unified USSR OPFOR, and a staged Recon Drone stand-in beside the ramp/control room.

## Required Dependencies (`addon.gproj`)

Ensure these approved GC modpack addons are available when opening or testing the project:

| GUID | Addon |
| --- | --- |
| `58D0FB3206B6F859` | Arma Reforger (Base) |
| `1337C0DE5DABBEEF` | RHS: Content Pack 01 |
| `BADC0DEDABBEDA5E` | RHS: Content Pack 02 |
| `595F2BF2F44836FB` | RHS: Status Quo |
| `5AE50EC5B8D6F4AE` | British Forces |
| `6266DCA9193C705E` | Anizay |
| `65AD60E204191D37` | Realistic Combat Drones |
| `6A115D5DFF7ED870` | Global Conflicts Lobby |

## Repository Structure

```text
addon.gproj      # Enfusion project manifest & dependency GUIDs
Art/             # Procedural asset generator scripts & UI references
Assets/          # Models (.txo/.xob), materials (.emat), textures (.png/.edds)
Configs/         # Mod configuration files
Missions/        # Mission headers (.conf)
Prefabs/         # Reusable gates, dialers, bunker, characters, groups, compositions
Sounds/          # Audio project (.acp) and sound assets
UI/              # Layouts (.layout) and UI textures
scripts/         # Enforce Script gameplay, networking, HUD, and mission logic
worlds/          # Test world (SungateTest) and example GC Lobby missions
```

## Contributing

1. **Open the addon:** Launch Enfusion Workbench and open `addon.gproj` with the required GC modpack dependencies installed.
2. **Branch & PR workflow:**
   ```bash
   git checkout -b feature/my-change
   git commit -m "Describe your change"
   git push -u origin feature/my-change
   ```
   Open a Pull Request on GitHub against `main` (or push directly if added as a collaborator).
3. **Verify in Workbench:** Reload scripts and confirm **0 mod `SCRIPT (E)` errors** before opening a PR.
4. **Repository guardrails:**
   - **Copyright-safe naming:** Do **not** use copyrighted third-party sci-fi franchise names in player-facing UI, hints, actions, signage, briefings, or mission titles. Use `Sungate`, `ROC`, `ROC Prime`, `Granite Peak Complex`, `RG-1..RG-5`, `Ring Dialer`, `Aperture Shield`, and `Recon Drone`.
   - **Encoding:** Save all Enfusion text files (`.et`, `.conf`, `.layer`, `.layout`, `.meta`, `.c`) as **UTF-8 without BOM**. (Avoid PowerShell 5.1 `Set-Content -Encoding UTF8`.)
   - **Generated files:** Do **not** commit `resourceDatabase.rdb`, `UserMaps.desc`, or Python `__pycache__/` files (already covered by `.gitignore`).
