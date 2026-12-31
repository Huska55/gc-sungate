#!/usr/bin/env python3
"""Procedural generator for Global Conflicts Stargate SG-1 assets.

Generates Enfusion .txo meshes, .png textures, .emat materials, synthesized .wav
audio samples, GC_SG_Stargate.acp, all corresponding .meta files, and the UI
concept mockup under Art/References/DialMenu/concept_v1.png.
"""

from __future__ import annotations

import math
import os
import random
import struct
import wave
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(r"G:\GC Missions\gc-stargate")
ASSET_DIR = ROOT / "Assets" / "Props" / "Stargate"
DATA_DIR = ASSET_DIR / "Data"
SOUND_DIR = ROOT / "Sounds" / "Stargate"
SAMPLE_DIR = SOUND_DIR / "Samples"
UI_REF_DIR = ROOT / "Art" / "References" / "DialMenu"
UI_TEX_DIR = ROOT / "UI" / "Textures" / "Stargate"

# Stargate SG-1 Milky Way physical proportions (metres)
GATE_CENTER_Y = 3.05
OUTER_R = 3.35
INNER_R = 2.66
GATE_HALF_THICK = 0.28
GLYPH_INNER_R = 2.34
GLYPH_OUTER_R = 2.68
GLYPH_HALF_THICK = 0.21
NUM_GLYPHS = 39

# Exact GUID table (namespace 6E534731000001xx .. 02xx)
GUIDS = {
    # Meshes (.xob)
    "SG_OuterRing.xob": "6E53473100000201",
    "SG_GlyphRing.xob": "6E53473100000202",
    "SG_Chevron.xob": "6E53473100000203",
    "SG_EventHorizon.xob": "6E53473100000204",
    "SG_Kawoosh.xob": "6E53473100000205",
    "SG_DHD.xob": "6E53473100000206",
    "SG_DHD_Dome.xob": "6E53473100000207",
    "SG_OuterRing_SGC.xob": "6E53473100000208",
    "SG_EventHorizon2.xob": "6E53473100000209",
    "SG_KawooshCore.xob": "6E5347310000020A",
    "SG_SGC_Facility.xob": "6E5347310000020B",
    "SG_SGC_Console.xob": "6E5347310000020C",
    # Textures (.edds)
    "SG_Naquadah_BCR.edds": "6E53473100000211",
    "SG_Pedestal_BCR.edds": "6E53473100000212",
    "SG_GlyphStrip_BCR.edds": "6E53473100000213",
    "SG_EventHorizon_EM.edds": "6E53473100000214",
    "SG_Kawoosh_EM.edds": "6E53473100000215",
    "SG_DHD_Console_BCR.edds": "6E53473100000216",
    "SG_EventHorizon2_EM.edds": "6E53473100000217",
    "SG_SGC_Concrete_BCR.edds": "6E53473100000218",
    "SG_SGC_Metal_BCR.edds": "6E53473100000219",
    "SG_SGC_Console_BCR.edds": "6E5347310000021A",
    "SG_WormholeTunnel_UI.edds": "6E5347310000021B",
    # Materials (.emat)
    "SG_Naquadah_Dark.emat": "6E53473100000221",
    "SG_Pedestal_Stone.emat": "6E53473100000222",
    "SG_GlyphRing.emat": "6E53473100000223",
    "SG_Chevron_Frame.emat": "6E53473100000224",
    "SG_Chevron_Glow.emat": "6E53473100000225",
    "SG_EventHorizon.emat": "6E53473100000226",
    "SG_Kawoosh.emat": "6E53473100000227",
    "SG_DHD_Console.emat": "6E53473100000228",
    "SG_DHD_Dome.emat": "6E53473100000229",
    "SG_EventHorizon2.emat": "6E5347310000022A",
    "SG_KawooshCore.emat": "6E5347310000022B",
    "SG_SGC_Concrete.emat": "6E5347310000022C",
    "SG_SGC_Metal.emat": "6E5347310000022D",
    "SG_SGC_Glass.emat": "6E5347310000022E",
    "SG_SGC_Console.emat": "6E5347310000022F",
    # Audio (.acp and .wav)
    "GC_SG_Stargate.acp": "6E53473100000100",
    "SG_RingSpin.wav": "6E53473100000101",
    "SG_ChevronLock.wav": "6E53473100000102",
    "SG_Kawoosh.wav": "6E53473100000103",
    "SG_WormholeLoop.wav": "6E53473100000104",
    "SG_Transit.wav": "6E53473100000105",
    "SG_Close.wav": "6E53473100000106",
    "SG_DialFail.wav": "6E53473100000107",
    "SG_DHDButton.wav": "6E53473100000108",
}

GLYPH_CODES = [
    "TAU", "CRT", "ARI", "LIB", "SER", "AQR", "PSC", "CET", "TAU2",
    "ORI", "AUR", "PER", "CAM", "GEM", "CAN", "LEO", "VIR", "BOO",
    "COR", "SGP", "SCO", "SAG", "CAP", "AQL", "CYG", "PEG", "AND",
    "TRI", "LAC", "CEP", "CAS", "DRA", "UMJ", "UMN", "LYR", "DEL",
    "EQU", "CEN", "HYD",
]


# -----------------------------------------------------------------------------
# Vector helpers & TXO mesh builder
# -----------------------------------------------------------------------------
def v_sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def v_cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def v_dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def v_norm(a):
    length = math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])
    if length < 1e-8:
        return (0.0, 1.0, 0.0)
    return (a[0] / length, a[1] / length, a[2] / length)


def fmt(val: float) -> str:
    if abs(val) < 1e-5:
        return "0"
    return f"{val:.5f}".rstrip("0").rstrip(".")


class TxoBuilder:
    def __init__(self, mesh_name: str, materials: list[str]):
        self.mesh_name = mesh_name
        self.materials = materials
        self.verts: list[tuple[float, float, float]] = []
        self.uvs: list[tuple[float, float]] = []
        self.normals: list[tuple[float, float, float]] = []
        self.faces: list[tuple[int, list[int]]] = []
        self.face_verts: list[tuple[int, int, int]] = []
        self.colliders: list[tuple[str, list[tuple[float, float, float]], tuple[float, float, float], str]] = []

    def add_vert(self, p):
        idx = len(self.verts)
        self.verts.append((p[0], p[1], p[2]))
        return idx

    def add_uv(self, uv):
        idx = len(self.uvs)
        self.uvs.append((uv[0], uv[1]))
        return idx

    def add_normal(self, n):
        n = v_norm(n)
        idx = len(self.normals)
        self.normals.append(n)
        return idx

    def add_tri(self, mat_idx: int, p0, p1, p2, uv0, uv1, uv2, desired_normal=None):
        geo_n = v_cross(v_sub(p1, p0), v_sub(p2, p0))
        if desired_normal is None:
            n = v_norm(geo_n)
        else:
            n = v_norm(desired_normal)
            if v_dot(geo_n, n) < 0.0:
                p1, p2 = p2, p1
                uv1, uv2 = uv2, uv1
        v0, v1, v2 = self.add_vert(p0), self.add_vert(p1), self.add_vert(p2)
        t0, t1, t2 = self.add_uv(uv0), self.add_uv(uv1), self.add_uv(uv2)
        ni = self.add_normal(n)
        fvi = []
        for vi, ti in ((v0, t0), (v1, t1), (v2, t2)):
            fvi.append(len(self.face_verts))
            self.face_verts.append((vi, ti, ni))
        self.faces.append((mat_idx, fvi))

    def add_quad(self, mat_idx: int, p0, p1, p2, p3, uv0, uv1, uv2, uv3, desired_normal=None):
        if desired_normal is None:
            desired_normal = v_cross(v_sub(p1, p0), v_sub(p2, p0))
        self.add_tri(mat_idx, p0, p1, p2, uv0, uv1, uv2, desired_normal)
        self.add_tri(mat_idx, p0, p2, p3, uv0, uv2, uv3, desired_normal)

    def add_smooth_quad(self, mat_idx, p0, p1, p2, p3, uv0, uv1, uv2, uv3, n0, n1, n2, n3):
        geo_n = v_cross(v_sub(p1, p0), v_sub(p2, p0))
        avg_n = (n0[0] + n1[0] + n2[0] + n3[0], n0[1] + n1[1] + n2[1] + n3[1], n0[2] + n1[2] + n2[2] + n3[2])
        if v_dot(geo_n, avg_n) < 0.0:
            pts = (p0, p3, p2, p1)
            uvs = (uv0, uv3, uv2, uv1)
            ns = (n0, n3, n2, n1)
        else:
            pts = (p0, p1, p2, p3)
            uvs = (uv0, uv1, uv2, uv3)
            ns = (n0, n1, n2, n3)
        vi = [self.add_vert(p) for p in pts]
        ti = [self.add_uv(u) for u in uvs]
        ni = [self.add_normal(n) for n in ns]
        for a, b, c in ((0, 1, 2), (0, 2, 3)):
            fvi = []
            for k in (a, b, c):
                fvi.append(len(self.face_verts))
                self.face_verts.append((vi[k], ti[k], ni[k]))
            self.faces.append((mat_idx, fvi))

    def add_box(self, mat_idx: int, cx, cy, cz, hx, hy, hz, uv_scale=1.0):
        # Axis-aligned box centered at (cx, cy, cz)
        x0, x1 = cx - hx, cx + hx
        y0, y1 = cy - hy, cy + hy
        z0, z1 = cz - hz, cz + hz
        u_x, u_y, u_z = hx * 2.0 * uv_scale, hy * 2.0 * uv_scale, hz * 2.0 * uv_scale
        # +Z front
        self.add_quad(mat_idx, (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1),
                      (0, 0), (u_x, 0), (u_x, u_y), (0, u_y), (0, 0, 1))
        # -Z back
        self.add_quad(mat_idx, (x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0),
                      (0, 0), (u_x, 0), (u_x, u_y), (0, u_y), (0, 0, -1))
        # +X right
        self.add_quad(mat_idx, (x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1),
                      (0, 0), (u_z, 0), (u_z, u_y), (0, u_y), (1, 0, 0))
        # -X left
        self.add_quad(mat_idx, (x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0),
                      (0, 0), (u_z, 0), (u_z, u_y), (0, u_y), (-1, 0, 0))
        # +Y top
        self.add_quad(mat_idx, (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0),
                      (0, 0), (u_x, 0), (u_x, u_z), (0, u_z), (0, 1, 0))
        # -Y bottom
        self.add_quad(mat_idx, (x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1),
                      (0, 0), (u_x, 0), (u_x, u_z), (0, u_z), (0, -1, 0))

    def add_box_collider(self, name: str, center, half_extents, angle_z_rad=0.0, angle_x_rad=0.0, phys_mat="material/metal"):
        cz, sz = math.cos(angle_z_rad), math.sin(angle_z_rad)
        cx, sx = math.cos(angle_x_rad), math.sin(angle_x_rad)
        # Rotate X then Z
        def rot(v):
            y = v[1] * cx - v[2] * sx
            z = v[1] * sx + v[2] * cx
            x = v[0]
            return (x * cz - y * sz, x * sz + y * cz, z)
        frame = [rot((1, 0, 0)), rot((0, 1, 0)), rot((0, 0, 1)), center]
        self.colliders.append((name, frame, half_extents, phys_mat))

    def write(self, path: Path):
        lines = [
            '$object "" {',
            " #version 1.0",
            ' #tag MergeMeshes "1"',
            ' #tag Coords "XZY"',
            ' #tag Scale "1.000000"',
            " $materials {",
        ]
        for mat in self.materials:
            lines.append(f'  $material "{mat}" {{')
            lines.append("   #UVset 0")
            lines.append("  }")
        lines.append(" }")

        if self.colliders:
            lines.append(" $colliders {")
            for name, frame, he, phys_mat in self.colliders:
                lines.append(f'  $box "{name}" {{')
                lines.append("   $frame {")
                for row in frame:
                    lines.append(f"     {fmt(row[0])} {fmt(row[1])} {fmt(row[2])}")
                lines.append("   }")
                lines.append("   #weight 0")
                lines.append(f'   #material "{phys_mat}"')
                lines.append('   #layers ""')
                lines.append(f"   #corner {fmt(he[0])} {fmt(he[1])} {fmt(he[2])}")
                lines.append("  }")
            lines.append(" }")

        lines.extend([
            " $lod 0 {",
            "  #lodFactor 0.5",
            f'  $mesh "{self.mesh_name}" {{',
            "   #texCoords 1",
            "   $faces {",
        ])
        for mat_idx, fvi in self.faces:
            idx_str = " ".join(str(i) for i in fvi)
            lines.append(f"     {mat_idx} {len(fvi)} {idx_str}")
        lines.append("   }")
        lines.append("   $faceVerts {")
        for vi, ti, ni in self.face_verts:
            lines.append(f"     {vi} {ni} {ti}")
        lines.append("   }")
        lines.append("   $verts {")
        for x, y, z in self.verts:
            lines.append(f"     {fmt(x)} {fmt(y)} {fmt(z)} 0")
        lines.append("   }")
        lines.append("   $texCoords {")
        for u, v in self.uvs:
            lines.append(f"     {fmt(u)} {fmt(v)}")
        lines.append("   }")
        lines.append("   $normals {")
        for nx, ny, nz in self.normals:
            lines.append(f"     {fmt(nx)} {fmt(ny)} {fmt(nz)}")
        lines.extend([
            "   }",
            "  }",
            " }",
            "}",
        ])
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")


# -----------------------------------------------------------------------------
# Meta file helpers
# -----------------------------------------------------------------------------
def write_xob_meta(path: Path, guid: str, rel_xob: str, mat_assigns: list[tuple[str, str]], collider_names: list[str], phys_gamemat: str):
    lines = [
        "MetaFileClass {",
        f' Name "{{{guid}}}{rel_xob}"',
        " Configurations {",
        "  TXOResourceClass PC {",
        "   MaterialAssigns {",
    ]
    for idx, (src_mat, emat_ref) in enumerate(mat_assigns):
        sub_id = f"{guid[:14]}{0xA0 + idx:02X}"
        lines.extend([
            f'    MaterialAssignClass "{{{sub_id}}}" {{',
            f'     SourceMaterial "{src_mat}"',
            f'     AssignedMaterial "{emat_ref}"',
            "    }",
        ])
    lines.extend([
        "   }",
        "   MeshParams {",
        f"    MeshParam {Path(rel_xob).stem} {{",
        "    }",
        "   }",
    ])
    if collider_names:
        lines.append("   GeometryParams {")
        for cname in collider_names:
            lines.extend([
                f"    GeometryParam {cname} {{",
                '     LayerPreset "Building"',
                "     SurfaceProperties {",
                f'      "{phys_gamemat}"',
                "     }",
                "     Mass 0",
                "     Margin 0",
                "    }",
            ])
        lines.append("   }")
    b = guid[:14]
    lines.extend([
        f'   Common TXOCommonClass "{{{b}B1}}" : "{{0877E7C4BB2B2C9A}}Configs/System/ResourceTypes/PC/MeshObjectCommon.conf" {{',
        "   }",
        "  }",
        "  TXOResourceClass XBOX_ONE : PC {",
        f'   Common TXOCommonClass "{{{b}B2}}" : "{{9D5B6207F7628CE2}}Configs/System/ResourceTypes/XBOX_ONE/MeshObjectCommon.conf" {{',
        "   }",
        "  }",
        "  TXOResourceClass XBOX_SERIES : PC {",
        f'   Common TXOCommonClass "{{{b}B3}}" : "{{DD9F02115C764647}}Configs/System/ResourceTypes/XBOX_SERIES/MeshObjectCommon.conf" {{',
        "   }",
        "  }",
        "  TXOResourceClass PS4 : PC {",
        f'   Common TXOCommonClass "{{{b}B4}}" : "{{53EC476BC921D99A}}Configs/System/ResourceTypes/PS4/MeshObjectCommon.conf" {{',
        "   }",
        "  }",
        "  TXOResourceClass PS5 : PC {",
        f'   Common TXOCommonClass "{{{b}B5}}" : "{{F62AA8E7B8EA9D26}}Configs/System/ResourceTypes/PS5/MeshObjectCommon.conf" {{',
        "   }",
        "  }",
        "  TXOResourceClass HEADLESS : PC {",
        f'   Common TXOCommonClass "{{{b}B6}}" : "{{3A5B3356978039E8}}Configs/System/ResourceTypes/HEADLESS/MeshObjectCommon.conf" {{',
        "   }",
        "  }",
        "  TXOResourceClass Xbox : PC {",
        "  }",
        " }",
        "}",
    ])
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_edds_meta(path: Path, guid: str, rel_edds: str):
    content = f"""MetaFileClass {{
 Name "{{{guid}}}{rel_edds}"
 Configurations {{
  PNGResourceClass PC : "{{DC555BD399D92412}}Configs/System/ResourceTypes/PC/TextureUnspecified.conf" {{
   FormatCompress Best
   ColorSpace ToSRGB
  }}
  PNGResourceClass XBOX_ONE : "{{8F13AE697AE60784}}Configs/System/ResourceTypes/XBOX_ONE/TextureUnspecified.conf" {{
   FormatCompress Best
   ColorSpace ToSRGB
  }}
  PNGResourceClass XBOX_SERIES : "{{D28E01700D90F52C}}Configs/System/ResourceTypes/XBOX_SERIES/TextureUnspecified.conf" {{
   FormatCompress Best
   ColorSpace ToSRGB
  }}
  PNGResourceClass PS4 : "{{C6CD3D8752652D2A}}Configs/System/ResourceTypes/PS4/TextureUnspecified.conf" {{
   FormatCompress Best
   ColorSpace ToSRGB
  }}
  PNGResourceClass PS5 : "{{6248F71B9D7C1E93}}Configs/System/ResourceTypes/PS5/TextureUnspecified.conf" {{
   FormatCompress Best
   ColorSpace ToSRGB
  }}
  PNGResourceClass HEADLESS : "{{699C82A6807668A7}}Configs/System/ResourceTypes/HEADLESS/TextureUnspecified.conf" {{
   FormatCompress Best
   ColorSpace ToSRGB
  }}
  PNGResourceClass Xbox : PC {{
  }}
 }}
}}
"""
    path.write_text(content, encoding="utf-8")


def write_simple_meta(path: Path, guid: str, rel_path: str, res_class: str):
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
    path.write_text(content, encoding="utf-8")


def write_wav_meta(path: Path, guid: str, rel_wav: str):
    content = f"""MetaFileClass {{
 Name "{{{guid}}}{rel_wav}"
 Configurations {{
  WAVResourceClass PC : "{{F72B05D02F3F135E}}Configs/System/ResourceTypes/PC/Sound.conf" {{
  }}
  WAVResourceClass XBOX_ONE : "{{A0776163143143AC}}Configs/System/ResourceTypes/XBOX_ONE/Sound.conf" {{
  }}
  WAVResourceClass XBOX_SERIES : "{{382981CA1FC1C8DB}}Configs/System/ResourceTypes/XBOX_SERIES/Sound.conf" {{
  }}
  WAVResourceClass PS4 : "{{89EB939911B4C093}}Configs/System/ResourceTypes/PS4/Sound.conf" {{
  }}
  WAVResourceClass PS5 : "{{A584A3B556D4A981}}Configs/System/ResourceTypes/PS5/Sound.conf" {{
  }}
  WAVResourceClass HEADLESS : "{{D63592CA950AF3A8}}Configs/System/ResourceTypes/HEADLESS/Sound.conf" {{
  }}
 }}
}}
"""
    path.write_text(content, encoding="utf-8")


# -----------------------------------------------------------------------------
# Mesh generators
# -----------------------------------------------------------------------------
def sweep_profile_ring(builder: TxoBuilder, mat_idx: int, profile, segments: int, cy: float, u_repeats: float, smooth_radial=False):
    """Sweep a closed 2D profile [(r, z), ...] around the Z axis centered at (0, cy, 0)."""
    n_prof = len(profile)
    # Precompute perimeter arc length for V coordinate
    perim = [0.0]
    for j in range(n_prof):
        r0, z0 = profile[j]
        r1, z1 = profile[(j + 1) % n_prof]
        perim.append(perim[-1] + math.hypot(r1 - r0, z1 - z0))
    total_perim = max(perim[-1], 1e-6)

    for i in range(segments):
        a0 = 2.0 * math.pi * i / segments
        a1 = 2.0 * math.pi * (i + 1) / segments
        c0, s0 = math.cos(a0), math.sin(a0)
        c1, s1 = math.cos(a1), math.sin(a1)
        u0 = u_repeats * i / segments
        u1 = u_repeats * (i + 1) / segments
        for j in range(n_prof):
            r0, z0 = profile[j]
            r1, z1 = profile[(j + 1) % n_prof]
            v0 = perim[j] / total_perim
            v1 = perim[j + 1] / total_perim
            p00 = (r0 * c0, cy + r0 * s0, z0)
            p10 = (r0 * c1, cy + r0 * s1, z0)
            p11 = (r1 * c1, cy + r1 * s1, z1)
            p01 = (r1 * c0, cy + r1 * s0, z1)

            # Outward edge normal in (r, z) plane assuming CCW winding of profile
            dr = r1 - r0
            dz = z1 - z0
            nr, nz = dz, -dr
            if smooth_radial:
                n0 = (nr * c0, nr * s0, nz)
                n1 = (nr * c1, nr * s1, nz)
                builder.add_smooth_quad(mat_idx, p00, p10, p11, p01, (u0, v0), (u1, v0), (u1, v1), (u0, v1), n0, n1, n1, n0)
            else:
                am = 0.5 * (a0 + a1)
                des_n = (nr * math.cos(am), nr * math.sin(am), nz)
                builder.add_quad(mat_idx, p00, p10, p11, p01, (u0, v0), (u1, v0), (u1, v1), (u0, v1), des_n)


def build_outer_ring():
    b = TxoBuilder("SG_OuterRing", ["SG_Naquadah_Dark", "SG_Pedestal_Stone"])
    # Beveled trapezoidal SG-1 outer ring cross-section (r, z), CCW order for outward normals
    profile = [
        (INNER_R, -0.22),
        (2.74, -0.28),
        (3.21, -0.28),
        (OUTER_R, -0.17),
        (OUTER_R, 0.17),
        (3.21, 0.28),
        (2.74, 0.28),
        (INNER_R, 0.22),
    ]
    sweep_profile_ring(b, 0, profile, 78, GATE_CENTER_Y, 12.0, smooth_radial=False)

    # Raised inner & outer trim ribs for iconic SG-1 layered bezel silhouette
    for r_in, r_out, z_off in ((3.04, 3.16, 0.28), (3.04, 3.16, -0.28)):
        z_a = z_off
        z_b = z_off + (0.045 if z_off > 0 else -0.045)
        rib = [(r_in, z_a), (r_out, z_a), (r_out, z_b), (r_in, z_b)] if z_off > 0 else [(r_out, z_a), (r_in, z_a), (r_in, z_b), (r_out, z_b)]
        sweep_profile_ring(b, 0, rib, 78, GATE_CENTER_Y, 12.0, smooth_radial=False)

    # Sculpted Ancient stone pedestal cradle (bottom sits at Y=0.0, embeds bottom arc of ring)
    b.add_box(1, 0.0, 0.21, 0.0, 2.35, 0.21, 1.05, uv_scale=0.35)
    # Upper cradle plinth cradling ring sides (leaves central walk path clear!)
    b.add_box(1, -2.10, 0.56, 0.0, 0.58, 0.24, 0.80, uv_scale=0.4)
    b.add_box(1, 2.10, 0.56, 0.0, 0.58, 0.24, 0.80, uv_scale=0.4)
    # Subtle side wing buttresses
    b.add_box(1, -2.75, 0.34, 0.0, 0.42, 0.34, 0.68, uv_scale=0.4)
    b.add_box(1, 2.75, 0.34, 0.0, 0.42, 0.34, 0.68, uv_scale=0.4)

    # Low front & back sloped walk-on threshold ramps (Y: 0 -> 0.42 over Z: 1.05 -> 2.15)
    for sign in (1.0, -1.0):
        z_in = sign * 1.05
        z_out = sign * 2.15
        w = 2.25
        p0 = (-w, 0.42, z_in)
        p1 = (w, 0.42, z_in)
        p2 = (w, 0.0, z_out)
        p3 = (-w, 0.0, z_out)
        b.add_quad(1, p0, p1, p2, p3, (0, 0), (1.8, 0), (1.8, 0.6), (0, 0.6), (0, 0.9, sign * 0.4))
        # Side triangles for closed ramp
        for sx in (-1.0, 1.0):
            x = sx * w
            b.add_tri(1, (x, 0.0, z_in), (x, 0.42, z_in), (x, 0.0, z_out), (0, 0), (0, 0.4), (0.6, 0), (sx, 0, 0))

    # 12 perimeter box colliders around ring (leaving R < 2.48m completely open!)
    coll_names = []
    for k in range(12):
        ang = 2.0 * math.pi * k / 12.0
        r_mid = 3.00
        cx = r_mid * math.cos(ang)
        cy = GATE_CENTER_Y + r_mid * math.sin(ang)
        cname = f"UBX_Ring_{k:02d}"
        b.add_box_collider(cname, (cx, cy, 0.0), (0.36, 0.86, 0.30), angle_z_rad=ang)
        coll_names.append(cname)

    # Pedestal base collider (low flat platform at Y=0..0.42 so players step cleanly onto the gate)
    b.add_box_collider("UBX_Pedestal", (0.0, 0.21, 0.0), (2.35, 0.21, 1.05))
    coll_names.append("UBX_Pedestal")

    out_txo = ASSET_DIR / "SG_OuterRing.txo"
    b.write(out_txo)
    write_xob_meta(
        ASSET_DIR / "SG_OuterRing.xob.meta",
        GUIDS["SG_OuterRing.xob"],
        "Assets/Props/Stargate/SG_OuterRing.xob",
        [
            ("SG_Naquadah_Dark", f'{{{GUIDS["SG_Naquadah_Dark.emat"]}}}Assets/Props/Stargate/Data/SG_Naquadah_Dark.emat'),
            ("SG_Pedestal_Stone", f'{{{GUIDS["SG_Pedestal_Stone.emat"]}}}Assets/Props/Stargate/Data/SG_Pedestal_Stone.emat'),
        ],
        coll_names,
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_outer_ring_sgc():
    """SG-1 outer ring without outdoor stone pedestal, for seating in the SGC concrete pit & steel ramp."""
    b = TxoBuilder("SG_OuterRing_SGC", ["SG_Naquadah_Dark"])
    profile = [
        (INNER_R, -0.22),
        (2.74, -0.28),
        (3.21, -0.28),
        (OUTER_R, -0.17),
        (OUTER_R, 0.17),
        (3.21, 0.28),
        (2.74, 0.28),
        (INNER_R, 0.22),
    ]
    sweep_profile_ring(b, 0, profile, 78, GATE_CENTER_Y, 12.0, smooth_radial=False)

    for r_in, r_out, z_off in ((3.04, 3.16, 0.28), (3.04, 3.16, -0.28)):
        z_a = z_off
        z_b = z_off + (0.045 if z_off > 0 else -0.045)
        rib = [(r_in, z_a), (r_out, z_a), (r_out, z_b), (r_in, z_b)] if z_off > 0 else [(r_out, z_a), (r_in, z_a), (r_in, z_b), (r_out, z_b)]
        sweep_profile_ring(b, 0, rib, 78, GATE_CENTER_Y, 12.0, smooth_radial=False)

    coll_names = []
    for k in range(12):
        ang = 2.0 * math.pi * k / 12.0
        r_mid = 3.00
        cx = r_mid * math.cos(ang)
        cy = GATE_CENTER_Y + r_mid * math.sin(ang)
        cname = f"UBX_Ring_{k:02d}"
        b.add_box_collider(cname, (cx, cy, 0.0), (0.36, 0.86, 0.30), angle_z_rad=ang)
        coll_names.append(cname)

    b.write(ASSET_DIR / "SG_OuterRing_SGC.txo")
    write_xob_meta(
        ASSET_DIR / "SG_OuterRing_SGC.xob.meta",
        GUIDS["SG_OuterRing_SGC.xob"],
        "Assets/Props/Stargate/SG_OuterRing_SGC.xob",
        [
            ("SG_Naquadah_Dark", f'{{{GUIDS["SG_Naquadah_Dark.emat"]}}}Assets/Props/Stargate/Data/SG_Naquadah_Dark.emat'),
        ],
        coll_names,
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_glyph_ring():
    b = TxoBuilder("SG_GlyphRing", ["SG_GlyphRing"])
    segs = NUM_GLYPHS * 2  # 78 segments
    r_in = GLYPH_INNER_R
    r_out = GLYPH_OUTER_R
    z_f = GLYPH_HALF_THICK
    z_b = -GLYPH_HALF_THICK
    r_bev_in = r_in + 0.06
    r_bev_out = r_out - 0.04

    for i in range(segs):
        a0 = 2.0 * math.pi * i / segs
        a1 = 2.0 * math.pi * (i + 1) / segs
        # Offset U so glyph 0 sits cleanly at top (12 o'clock, angle = pi/2)
        u0 = i / segs
        u1 = (i + 1) / segs
        c0, s0 = math.cos(a0), math.sin(a0)
        c1, s1 = math.cos(a1), math.sin(a1)

        # Front glyph face (bright legible face facing +Z)
        b.add_quad(
            0,
            (r_bev_in * c0, r_bev_in * s0, z_f),
            (r_bev_in * c1, r_bev_in * s1, z_f),
            (r_bev_out * c1, r_bev_out * s1, z_f - 0.02),
            (r_bev_out * c0, r_bev_out * s0, z_f - 0.02),
            (u0, 0.05), (u1, 0.05), (u1, 0.95), (u0, 0.95),
            (0.0, 0.0, 1.0),
        )
        # Back glyph face (facing -Z)
        b.add_quad(
            0,
            (r_bev_in * c1, r_bev_in * s1, z_b),
            (r_bev_in * c0, r_bev_in * s0, z_b),
            (r_bev_out * c0, r_bev_out * s0, z_b + 0.02),
            (r_bev_out * c1, r_bev_out * s1, z_b + 0.02),
            (u1, 0.05), (u0, 0.05), (u0, 0.95), (u1, 0.95),
            (0.0, 0.0, -1.0),
        )
        # Inner aperture cylinder wall
        b.add_quad(
            0,
            (r_in * c0, r_in * s0, z_b + 0.04),
            (r_in * c1, r_in * s1, z_b + 0.04),
            (r_in * c1, r_in * s1, z_f - 0.04),
            (r_in * c0, r_in * s0, z_f - 0.04),
            (u0, 0.0), (u1, 0.0), (u1, 0.04), (u0, 0.04),
            (-(c0 + c1) * 0.5, -(s0 + s1) * 0.5, 0.0),
        )
        # Inner front/back bevels
        b.add_quad(
            0,
            (r_in * c0, r_in * s0, z_f - 0.04),
            (r_in * c1, r_in * s1, z_f - 0.04),
            (r_bev_in * c1, r_bev_in * s1, z_f),
            (r_bev_in * c0, r_bev_in * s0, z_f),
            (u0, 0.0), (u1, 0.0), (u1, 0.05), (u0, 0.05),
            (-(c0 + c1) * 0.3, -(s0 + s1) * 0.3, 0.8),
        )
        b.add_quad(
            0,
            (r_bev_in * c0, r_bev_in * s0, z_b),
            (r_bev_in * c1, r_bev_in * s1, z_b),
            (r_in * c1, r_in * s1, z_b + 0.04),
            (r_in * c0, r_in * s0, z_b + 0.04),
            (u0, 0.0), (u1, 0.0), (u1, 0.05), (u0, 0.05),
            (-(c0 + c1) * 0.3, -(s0 + s1) * 0.3, -0.8),
        )

    b.write(ASSET_DIR / "SG_GlyphRing.txo")
    write_xob_meta(
        ASSET_DIR / "SG_GlyphRing.xob.meta",
        GUIDS["SG_GlyphRing.xob"],
        "Assets/Props/Stargate/SG_GlyphRing.xob",
        [("SG_GlyphRing", f'{{{GUIDS["SG_GlyphRing.emat"]}}}Assets/Props/Stargate/Data/SG_GlyphRing.emat')],
        [],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_chevron():
    """Authentic curved SG-1 Milky Way chevron with clamping armor jaws & faceted recessed crystal jewel.

    Local origin sits at slot radius 3.02 m above gate center, pointing -Y inward toward gate center (0, -3.02, 0).
    """
    b = TxoBuilder("SG_Chevron", ["SG_Chevron_Frame", "SG_Chevron_Glow"])
    slot_r = 3.02

    def arc_pt(deg_from_top: float, radius: float) -> tuple[float, float]:
        rad = math.radians(deg_from_top)
        return (radius * math.sin(rad), -slot_r + radius * math.cos(rad))

    def ensure_ccw(pts: list[tuple[float, float]]) -> list[tuple[float, float]]:
        area = 0.0
        n = len(pts)
        for i in range(n):
            x0, y0 = pts[i]
            x1, y1 = pts[(i + 1) % n]
            area += x0 * y1 - x1 * y0
        return pts if area >= 0.0 else list(reversed(pts))

    def add_extruded_poly(mat_idx: int, pts_2d: list[tuple[float, float]], z_front: float, z_back: float, uv_scale: float = 1.4):
        pts_2d = ensure_ccw(pts_2d)
        cx = sum(p[0] for p in pts_2d) / len(pts_2d)
        cy = sum(p[1] for p in pts_2d) / len(pts_2d)
        n = len(pts_2d)
        for i in range(n):
            x0, y0 = pts_2d[i]
            x1, y1 = pts_2d[(i + 1) % n]
            b.add_tri(
                mat_idx,
                (cx, cy, z_front), (x0, y0, z_front), (x1, y1, z_front),
                (cx * uv_scale + 0.5, cy * uv_scale + 0.5),
                (x0 * uv_scale + 0.5, y0 * uv_scale + 0.5),
                (x1 * uv_scale + 0.5, y1 * uv_scale + 0.5),
                (0.0, 0.0, 1.0),
            )
            b.add_tri(
                mat_idx,
                (cx, cy, z_back), (x1, y1, z_back), (x0, y0, z_back),
                (cx * uv_scale + 0.5, cy * uv_scale + 0.5),
                (x1 * uv_scale + 0.5, y1 * uv_scale + 0.5),
                (x0 * uv_scale + 0.5, y0 * uv_scale + 0.5),
                (0.0, 0.0, -1.0),
            )
            dx, dy = x1 - x0, y1 - y0
            out_n = v_norm((dy, -dx, 0.0))
            b.add_quad(
                mat_idx,
                (x0, y0, z_front), (x1, y1, z_front), (x1, y1, z_back), (x0, y0, z_back),
                (0.0, 0.0), (1.0, 0.0), (1.0, 0.5), (0.0, 0.5),
                out_n,
            )

    def add_facet_gem(mat_idx: int, outer_pts: list[tuple[float, float]], z_base: float, apex_xy: tuple[float, float], z_apex: float, sign_z: float):
        """Build a crisp faceted arrowhead crystal gem rising from z_base to z_apex."""
        outer_pts = ensure_ccw(outer_pts)
        ax, ay = apex_xy
        n = len(outer_pts)
        for i in range(n):
            x0, y0 = outer_pts[i]
            x1, y1 = outer_pts[(i + 1) % n]
            if sign_z > 0:
                p0, p1, p2 = (ax, ay, z_apex), (x0, y0, z_base), (x1, y1, z_base)
            else:
                p0, p1, p2 = (ax, ay, z_apex), (x1, y1, z_base), (x0, y0, z_base)
            b.add_tri(
                mat_idx, p0, p1, p2,
                (0.5, 0.5), (0.2 + 0.6 * (i / n), 0.1), (0.2 + 0.6 * (((i + 1) % n) / n), 0.9),
                v_cross(v_sub(p1, p0), v_sub(p2, p0)),
            )

    # Layer 1: Curved outer wrap-around armor clamping jaws following ring curvature (R=3.42m, +-10.5 deg)
    outer_jaws = [
        arc_pt(-10.5, 3.30),
        arc_pt(-7.0, 3.43),
        arc_pt(-3.0, 3.47),
        arc_pt(0.0, 3.48),
        arc_pt(3.0, 3.47),
        arc_pt(7.0, 3.43),
        arc_pt(10.5, 3.30),
        arc_pt(9.0, 3.04),
        arc_pt(4.6, 2.86),
        arc_pt(1.9, 2.71),
        (0.0, -0.40),
        arc_pt(-1.9, 2.71),
        arc_pt(-4.6, 2.86),
        arc_pt(-9.0, 3.04),
    ]
    add_extruded_poly(0, outer_jaws, 0.325, -0.325, uv_scale=1.1)

    # Layer 2: Stepped sculpted side wing cheeks & raised inner latch collar (front & back)
    left_cheek = [
        arc_pt(-9.4, 3.28),
        arc_pt(-4.8, 3.40),
        arc_pt(-3.0, 3.26),
        arc_pt(-2.0, 2.94),
        arc_pt(-4.6, 2.90),
        arc_pt(-8.2, 3.08),
    ]
    right_cheek = [(-x, y) for x, y in reversed(left_cheek)]
    inner_latch_collar = [
        arc_pt(-4.5, 3.35),
        arc_pt(0.0, 3.40),
        arc_pt(4.5, 3.35),
        arc_pt(3.3, 2.96),
        arc_pt(1.3, 2.73),
        (0.0, -0.36),
        arc_pt(-1.3, 2.73),
        arc_pt(-3.3, 2.96),
    ]
    for sz in (1.0, -1.0):
        z0, z1 = sz * 0.325, sz * 0.352
        if sz < 0:
            z0, z1 = z1, z0
        add_extruded_poly(0, left_cheek, z1, z0, uv_scale=1.4)
        add_extruded_poly(0, right_cheek, z1, z0, uv_scale=1.4)
        zc0, zc1 = sz * 0.325, sz * 0.345
        if sz < 0:
            zc0, zc1 = zc1, zc0
        add_extruded_poly(0, inner_latch_collar, zc1, zc0, uv_scale=1.5)

    # Layer 3: Recessed faceted amber-red arrowhead crystal jewel + twin flanking wing light slits
    gem_outer = [
        (-0.185, 0.245),
        (0.0, 0.195),
        (0.185, 0.245),
        (0.125, -0.025),
        (0.055, -0.245),
        (0.0, -0.315),
        (-0.055, -0.245),
        (-0.125, -0.025),
    ]
    for sz in (1.0, -1.0):
        zb = sz * 0.346
        za = sz * 0.368
        add_facet_gem(1, gem_outer, zb, (0.0, 0.01), za, sz)

        # Flanking slim recessed crystal slits along angled side wing shoulders
        for sx in (-1.0, 1.0):
            s0 = (sx * 0.23, 0.13, sz * 0.354)
            s1 = (sx * 0.39, 0.20, sz * 0.354)
            s2 = (sx * 0.37, 0.245, sz * 0.354)
            s3 = (sx * 0.21, 0.175, sz * 0.354)
            b.add_quad(1, s0, s1, s2, s3, (0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0), (0.0, 0.0, sz))

    # Top curved locking cap clamp connecting front & back jaws smoothly over the ring rim
    for k in range(6):
        d0 = -9.5 + (19.0 * k / 6.0)
        d1 = -9.5 + (19.0 * (k + 1) / 6.0)
        p00 = arc_pt(d0, 3.43)
        p10 = arc_pt(d1, 3.43)
        p11 = arc_pt(d1, 3.49)
        p01 = arc_pt(d0, 3.49)
        n = arc_pt(0.5 * (d0 + d1), 1.0)
        # Normal radially outward relative to (0, -slot_r)
        rn = v_norm((n[0], n[1] + slot_r, 0.0))
        b.add_quad(0, (p00[0], p00[1], 0.24), (p10[0], p10[1], 0.24), (p10[0], p10[1], -0.24), (p00[0], p00[1], -0.24),
                   (k / 6.0, 0.0), ((k + 1) / 6.0, 0.0), ((k + 1) / 6.0, 1.0), (k / 6.0, 1.0), rn)
        b.add_quad(0, (p01[0], p01[1], 0.16), (p11[0], p11[1], 0.16), (p11[0], p11[1], -0.16), (p01[0], p01[1], -0.16),
                   (k / 6.0, 0.0), ((k + 1) / 6.0, 0.0), ((k + 1) / 6.0, 1.0), (k / 6.0, 1.0), rn)

    b.write(ASSET_DIR / "SG_Chevron.txo")
    write_xob_meta(
        ASSET_DIR / "SG_Chevron.xob.meta",
        GUIDS["SG_Chevron.xob"],
        "Assets/Props/Stargate/SG_Chevron.xob",
        [
            ("SG_Chevron_Frame", f'{{{GUIDS["SG_Chevron_Frame.emat"]}}}Assets/Props/Stargate/Data/SG_Chevron_Frame.emat'),
            ("SG_Chevron_Glow", f'{{{GUIDS["SG_Chevron_Glow.emat"]}}}Assets/Props/Stargate/Data/SG_Chevron_Glow.emat'),
        ],
        [],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_event_horizon_layer(mesh_name: str, mat_name: str, emat_guid: str, xob_guid: str, phase: float, segs: int = 64, rings: int = 16):
    b = TxoBuilder(mesh_name, [mat_name])
    radius = 2.42
    for ir in range(rings):
        r0 = radius * ir / rings
        r1 = radius * (ir + 1) / rings
        z0 = 0.04 * math.sin(ir * 0.72 + phase)
        z1 = 0.04 * math.sin((ir + 1) * 0.72 + phase)
        for ia in range(segs):
            a0 = 2.0 * math.pi * ia / segs
            a1 = 2.0 * math.pi * (ia + 1) / segs
            c0, s0 = math.cos(a0), math.sin(a0)
            c1, s1 = math.cos(a1), math.sin(a1)
            p00 = (r0 * c0, r0 * s0, z0)
            p10 = (r1 * c0, r1 * s0, z1)
            p11 = (r1 * c1, r1 * s1, z1)
            p01 = (r0 * c1, r0 * s1, z0)
            uv00 = (0.5 + 0.49 * (r0 / radius) * c0, 0.5 + 0.49 * (r0 / radius) * s0)
            uv10 = (0.5 + 0.49 * (r1 / radius) * c0, 0.5 + 0.49 * (r1 / radius) * s0)
            uv11 = (0.5 + 0.49 * (r1 / radius) * c1, 0.5 + 0.49 * (r1 / radius) * s1)
            uv01 = (0.5 + 0.49 * (r0 / radius) * c1, 0.5 + 0.49 * (r0 / radius) * s1)
            b.add_quad(0, p00, p10, p11, p01, uv00, uv10, uv11, uv01, (0, 0, 1))

    b.write(ASSET_DIR / f"{mesh_name}.txo")
    write_xob_meta(
        ASSET_DIR / f"{mesh_name}.xob.meta",
        xob_guid,
        f"Assets/Props/Stargate/{mesh_name}.xob",
        [(mat_name, f"{{{emat_guid}}}Assets/Props/Stargate/Data/{mat_name}.emat")],
        [],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_event_horizon():
    build_event_horizon_layer("SG_EventHorizon", "SG_EventHorizon", GUIDS["SG_EventHorizon.emat"], GUIDS["SG_EventHorizon.xob"], 0.0)


def build_event_horizon2():
    build_event_horizon_layer("SG_EventHorizon2", "SG_EventHorizon2", GUIDS["SG_EventHorizon2.emat"], GUIDS["SG_EventHorizon2.xob"], 1.57)


def build_kawoosh():
    b = TxoBuilder("SG_Kawoosh", ["SG_Kawoosh"])
    segs = 64
    slices = 24
    length = 5.8
    for iz in range(slices):
        t0 = iz / slices
        t1 = (iz + 1) / slices
        z0 = t0 * length
        z1 = t1 * length

        def rad_at(t):
            if t < 0.16:
                return 1.65 + (t / 0.16) * 0.65
            return 2.30 * (math.sin((1.0 - (t - 0.16) / 0.84) * math.pi * 0.5) ** 0.68) + 0.05

        r0 = rad_at(t0)
        r1 = rad_at(t1)
        for ia in range(segs):
            a0 = 2.0 * math.pi * ia / segs
            a1 = 2.0 * math.pi * (ia + 1) / segs
            twist0 = t0 * 0.85
            twist1 = t1 * 0.85
            ripple00 = 1.0 + 0.038 * math.sin(a0 * 5.0 + twist0 * 6.0) + 0.022 * math.cos(a0 * 9.0 - twist0 * 4.0)
            ripple01 = 1.0 + 0.038 * math.sin(a1 * 5.0 + twist0 * 6.0) + 0.022 * math.cos(a1 * 9.0 - twist0 * 4.0)
            ripple10 = 1.0 + 0.038 * math.sin(a0 * 5.0 + twist1 * 6.0) + 0.022 * math.cos(a0 * 9.0 - twist1 * 4.0)
            ripple11 = 1.0 + 0.038 * math.sin(a1 * 5.0 + twist1 * 6.0) + 0.022 * math.cos(a1 * 9.0 - twist1 * 4.0)
            p00 = (r0 * ripple00 * math.cos(a0), r0 * ripple00 * math.sin(a0), z0)
            p01 = (r0 * ripple01 * math.cos(a1), r0 * ripple01 * math.sin(a1), z0)
            p11 = (r1 * ripple11 * math.cos(a1), r1 * ripple11 * math.sin(a1), z1)
            p10 = (r1 * ripple10 * math.cos(a0), r1 * ripple10 * math.sin(a0), z1)
            u0, u1 = ia / segs, (ia + 1) / segs
            n00 = (math.cos(a0), math.sin(a0), 0.35)
            n01 = (math.cos(a1), math.sin(a1), 0.35)
            b.add_smooth_quad(0, p00, p01, p11, p10, (u0, t0), (u1, t0), (u1, t1), (u0, t1), n00, n01, n01, n00)

    b.write(ASSET_DIR / "SG_Kawoosh.txo")
    write_xob_meta(
        ASSET_DIR / "SG_Kawoosh.xob.meta",
        GUIDS["SG_Kawoosh.xob"],
        "Assets/Props/Stargate/SG_Kawoosh.xob",
        [("SG_Kawoosh", f'{{{GUIDS["SG_Kawoosh.emat"]}}}Assets/Props/Stargate/Data/SG_Kawoosh.emat')],
        [],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_kawoosh_core():
    b = TxoBuilder("SG_KawooshCore", ["SG_KawooshCore"])
    segs = 32
    slices = 16
    length = 5.2
    for iz in range(slices):
        t0 = iz / slices
        t1 = (iz + 1) / slices
        z0 = t0 * length
        z1 = t1 * length

        def rad_at(t):
            if t < 0.20:
                return 0.65 + (t / 0.20) * 0.60
            return 1.25 * (math.sin((1.0 - (t - 0.20) / 0.80) * math.pi * 0.5) ** 0.70) + 0.04

        r0 = rad_at(t0)
        r1 = rad_at(t1)
        for ia in range(segs):
            a0 = 2.0 * math.pi * ia / segs
            a1 = 2.0 * math.pi * (ia + 1) / segs
            p00 = (r0 * math.cos(a0), r0 * math.sin(a0), z0)
            p01 = (r0 * math.cos(a1), r0 * math.sin(a1), z0)
            p11 = (r1 * math.cos(a1), r1 * math.sin(a1), z1)
            p10 = (r1 * math.cos(a0), r1 * math.sin(a0), z1)
            u0, u1 = ia / segs, (ia + 1) / segs
            am = 0.5 * (a0 + a1)
            b.add_quad(0, p00, p01, p11, p10, (u0, t0), (u1, t0), (u1, t1), (u0, t1),
                       (math.cos(am), math.sin(am), 0.2))

    b.write(ASSET_DIR / "SG_KawooshCore.txo")
    write_xob_meta(
        ASSET_DIR / "SG_KawooshCore.xob.meta",
        GUIDS["SG_KawooshCore.xob"],
        "Assets/Props/Stargate/SG_KawooshCore.xob",
        [("SG_KawooshCore", f'{{{GUIDS["SG_KawooshCore.emat"]}}}Assets/Props/Stargate/Data/SG_KawooshCore.emat')],
        [],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_sgc_facility():
    """Enclosed Cheyenne Mountain Level 28 Stargate Command Gateroom + Ramp + Control Room + Stairs."""
    b = TxoBuilder("SG_SGC_Facility", ["SG_SGC_Concrete", "SG_SGC_Metal", "SG_SGC_Glass"])
    colls: list[str] = []

    def add_solid_box(name: str, mat_idx: int, x0: float, x1: float, y0: float, y1: float, z0: float, z1: float, uv_scale: float = 0.25, collide: bool = True, phys_mat: str = "material/concrete"):
        cx, cy, cz = 0.5 * (x0 + x1), 0.5 * (y0 + y1), 0.5 * (z0 + z1)
        hx, hy, hz = 0.5 * (x1 - x0), 0.5 * (y1 - y0), 0.5 * (z1 - z0)
        b.add_box(mat_idx, cx, cy, cz, hx, hy, hz, uv_scale=uv_scale)
        if collide:
            b.add_box_collider(name, (cx, cy, cz), (hx, hy, hz), phys_mat=phys_mat)
            colls.append(name)

    def add_sloped_slab(name: str, mat_idx: int, x0: float, x1: float, z0: float, y0: float, z1: float, y1: float, thick: float, uv_scale: float = 0.35, phys_mat: str = "material/metal"):
        """Builds a watertight sloped slab from (z0, y0) to (z1, y1) with matching rotated box collider."""
        dx = x1 - x0
        dz = z1 - z0
        dy = y1 - y0
        length = math.hypot(dz, dy)
        # Normal pointing roughly upward (+Y)
        ny = dz / length
        nz = -dy / length
        if ny < 0:
            ny, nz = -ny, -nz
        # Top quad
        b.add_quad(
            mat_idx,
            (x0, y0, z0), (x1, y0, z0), (x1, y1, z1), (x0, y1, z1),
            (0, 0), (dx * uv_scale, 0), (dx * uv_scale, length * uv_scale), (0, length * uv_scale),
            (0, ny, nz),
        )
        # Bottom quad
        b.add_quad(
            mat_idx,
            (x0, y0 - thick, z0), (x0, y1 - thick, z1), (x1, y1 - thick, z1), (x1, y0 - thick, z0),
            (0, 0), (0, length * uv_scale), (dx * uv_scale, length * uv_scale), (dx * uv_scale, 0),
            (0, -ny, -nz),
        )
        # Side faces
        b.add_quad(mat_idx, (x0, y0 - thick, z0), (x0, y0, z0), (x0, y1, z1), (x0, y1 - thick, z1),
                   (0, 0), (0, 0.3), (length * uv_scale, 0.3), (length * uv_scale, 0), (-1, 0, 0))
        b.add_quad(mat_idx, (x1, y0, z0), (x1, y0 - thick, z0), (x1, y1 - thick, z1), (x1, y1, z1),
                   (0, 0.3), (0, 0), (length * uv_scale, 0), (length * uv_scale, 0.3), (1, 0, 0))
        # End caps
        b.add_quad(mat_idx, (x0, y0 - thick, z0), (x1, y0 - thick, z0), (x1, y0, z0), (x0, y0, z0),
                   (0, 0), (dx * uv_scale, 0), (dx * uv_scale, 0.3), (0, 0.3), (0, 0, -1 if dz > 0 else 1))
        b.add_quad(mat_idx, (x1, y1 - thick, z1), (x0, y1 - thick, z1), (x0, y1, z1), (x1, y1, z1),
                   (0, 0), (dx * uv_scale, 0), (dx * uv_scale, 0.3), (0, 0.3), (0, 0, 1 if dz > 0 else -1))

        # Exact rotated box collider matching top deck surface
        cx = 0.5 * (x0 + x1)
        cy = 0.5 * (y0 + y1) - 0.5 * thick * ny
        cz = 0.5 * (z0 + z1) - 0.5 * thick * nz
        # rot_x((0,0,1)) = (0, -sin(ax), cos(ax)); match direction along increasing Z
        s_dz = dz if dz >= 0 else -dz
        s_dy = dy if dz >= 0 else -dy
        ax = -math.atan2(s_dy, s_dz)
        b.add_box_collider(name, (cx, cy, cz), (0.5 * dx, 0.5 * thick, 0.5 * length), angle_x_rad=ax, phys_mat=phys_mat)
        colls.append(name)

    # Outer light-tight concrete shell (30.2m W x 45.2m L x 12.8m H)
    # Thick floor slab eliminates any terrain bleed-through across the whole bunker footprint
    add_solid_box("UBX_Floor", 0, -15.1, 15.1, -0.8, 0.0, -15.6, 29.6, uv_scale=0.18)

    # Ceilings: Gateroom silo (Y=12.2..12.8) + Assembly/Briefing Wing (Y=4.6..5.2) + step bulkhead
    add_solid_box("UBX_CeilGate", 0, -15.1, 15.1, 12.2, 12.8, -15.6, 17.1, uv_scale=0.18)
    add_solid_box("UBX_CeilWing", 0, -15.1, 15.1, 4.6, 5.2, 16.5, 29.6, uv_scale=0.18)
    add_solid_box("UBX_BulkheadSouth", 0, -15.1, 15.1, 4.6, 12.2, 16.5, 17.1, uv_scale=0.22)

    # Outer perimeter walls
    add_solid_box("UBX_WallBack", 0, -15.1, 15.1, 0.0, 12.2, -15.6, -15.0, uv_scale=0.22)
    add_solid_box("UBX_WallFront", 0, -15.1, 15.1, 0.0, 5.2, 29.0, 29.6, uv_scale=0.22)
    add_solid_box("UBX_WallLeftGate", 0, -15.1, -14.5, 0.0, 12.2, -15.0, 17.0, uv_scale=0.22)
    add_solid_box("UBX_WallRightGate", 0, 14.5, 15.1, 0.0, 12.2, -15.0, 17.0, uv_scale=0.22)
    add_solid_box("UBX_WallLeftWing", 0, -15.1, -14.5, 0.0, 5.2, 17.0, 29.0, uv_scale=0.22)
    add_solid_box("UBX_WallRightWing", 0, 14.5, 15.1, 0.0, 5.2, 17.0, 29.0, uv_scale=0.22)

    # Concrete structural wall pilasters & flanking blast buttresses framing the Stargate silo
    for sx in (-1.0, 1.0):
        side = "R" if sx > 0 else "L"
        px0, px1 = (13.6, 14.5) if sx > 0 else (-14.5, -13.6)
        add_solid_box(f"UBX_PilA_{side}", 0, px0, px1, 0.0, 12.2, -11.1, -9.9, uv_scale=0.25)
        add_solid_box(f"UBX_PilB_{side}", 0, px0, px1, 0.0, 12.2, -5.1, -3.9, uv_scale=0.25)
        add_solid_box(f"UBX_PilC_{side}", 0, px0, px1, 0.0, 12.2, 0.9, 2.1, uv_scale=0.25)
        # Rear flanking stepped blast piers framing the Stargate recess at Z=-9.2
        gx0, gx1 = (4.4, 9.2) if sx > 0 else (-9.2, -4.4)
        add_solid_box(f"UBX_GatePier_{side}", 0, gx0, gx1, 0.0, 9.8, -15.0, -12.0, uv_scale=0.22)
        # Overhead steel ventilation / cable ducts along silo sidewalls (visual detail)
        dx0, dx1 = (13.6, 14.45) if sx > 0 else (-14.45, -13.6)
        add_solid_box(f"UBX_Duct_{side}", 1, dx0, dx1, 8.4, 9.0, -14.8, 16.4, uv_scale=0.35, collide=False)

    # Coffered Gateroom ceiling steel I-beams
    for bz in (-12.0, -6.0, 0.0, 6.0, 12.0):
        add_solid_box(f"UBX_BeamG_{int(bz + 100)}", 1, -14.5, 14.5, 11.4, 12.2, bz - 0.30, bz + 0.30, uv_scale=0.35, collide=False)

    # Recessed Stargate concrete pit collar behind/under gate at Z=-9.2 (top sits below aperture at Y=0.72)
    add_solid_box("UBX_PitRear", 0, -4.6, 4.6, 0.0, 0.72, -12.0, -9.6, uv_scale=0.3)
    add_solid_box("UBX_PitLeft", 0, -4.6, -2.25, 0.0, 0.72, -9.6, -8.2, uv_scale=0.3)
    add_solid_box("UBX_PitRight", 0, 2.25, 4.6, 0.0, 0.72, -9.6, -8.2, uv_scale=0.3)

    # Walkable Steel Embarkation Ramp: rises cleanly from (Z=-1.2, Y=0.02) to (Z=-9.0, Y=0.72)
    add_sloped_slab("UBX_Ramp", 1, -2.2, 2.2, -1.2, 0.02, -9.0, 0.72, 0.30, uv_scale=0.4, phys_mat="material/metal")
    # Flat steel deck threshold directly at the gate plane (Z=-9.6..-8.95, Y=0.72)
    add_solid_box("UBX_RampDeck", 1, -2.25, 2.25, 0.0, 0.72, -9.6, -8.95, uv_scale=0.4, phys_mat="material/metal")
    # Low side guide curbs along ramp
    for sx in (-1.0, 1.0):
        cx0 = -2.38 if sx < 0 else 2.20
        cx1 = -2.20 if sx < 0 else 2.38
        add_sloped_slab(f"UBX_RampCurb_{'R' if sx > 0 else 'L'}", 1, cx0, cx1, -1.2, 0.16, -9.0, 0.86, 0.20, uv_scale=0.5, phys_mat="material/metal")

    # Control Room mezzanine floor (Y=3.6m): spans X=-9.8..+9.8, Z=+8.5..+16.5; West stair landing X=-14.5..-9.8, Z=+9.2..+16.5
    add_solid_box("UBX_CtrlFloorMain", 0, -9.8, 10.2, 3.3, 3.6, 8.5, 16.5, uv_scale=0.22)
    add_solid_box("UBX_CtrlFloorLanding", 0, -14.5, -9.8, 3.3, 3.6, 9.2, 16.5, uv_scale=0.22)
    add_solid_box("UBX_CtrlRoof", 0, -14.5, 10.2, 8.0, 8.4, 8.5, 16.5, uv_scale=0.22)
    # East corridor low ceiling under bulkhead (Z=+8.5..+16.5, Y=3.3..3.6) for bunker tunnel feel
    add_solid_box("UBX_EastCorrCeilN", 0, 10.2, 14.5, 3.3, 3.6, 8.5, 16.5, uv_scale=0.22)

    # Control Room front wall overlooking Gateroom (Z=8.5..8.85) with 13m panoramic observation glass window
    add_solid_box("UBX_CtrlKneeWall", 0, -9.8, 10.2, 3.6, 4.55, 8.5, 8.85, uv_scale=0.25)
    add_solid_box("UBX_CtrlWallL", 0, -9.8, -6.5, 4.55, 8.0, 8.5, 8.85, uv_scale=0.25)
    add_solid_box("UBX_CtrlWallR", 0, 6.5, 10.2, 4.55, 8.0, 8.5, 8.85, uv_scale=0.25)
    add_solid_box("UBX_CtrlLintel", 0, -6.5, 6.5, 6.95, 8.0, 8.5, 8.85, uv_scale=0.25)
    # Control Room east/west enclosure walls (closing off mezzanine from hallways visually while staying open at West stair landing)
    add_solid_box("UBX_CtrlEastWall", 0, 9.8, 10.2, 3.6, 8.0, 8.85, 16.5, uv_scale=0.25)
    # Steel window mullions
    for mx in (-6.45, -2.15, 2.15, 6.45):
        add_solid_box(f"UBX_Mullion_{int(mx + 20)}", 1, mx - 0.08, mx + 0.08, 4.55, 6.95, 8.58, 8.77, uv_scale=0.5, collide=False)
    # Translucent armored observation glass pane
    add_solid_box("UBX_CtrlGlass", 2, -6.45, 6.45, 4.55, 6.95, 8.66, 8.70, uv_scale=0.2, collide=True, phys_mat="material/metal")

    # Walkable steel/concrete staircase on West Gateroom wall (X=-14.3..-10.4, Z=1.8 Y=0.02 -> Z=9.2 Y=3.6)
    add_sloped_slab("UBX_Stairs", 1, -14.3, -10.4, 1.8, 0.02, 9.2, 3.60, 0.28, uv_scale=0.35, phys_mat="material/metal")
    for s in range(14):
        st = s / 14.0
        sy = 0.02 + st * 3.58
        sz = 1.8 + st * 7.4
        b.add_box(0, -12.35, sy - 0.12, sz + 0.24, 1.92, 0.12, 0.24, uv_scale=0.3)
    # Inner steel safety rail along staircase
    add_sloped_slab("UBX_StairRail", 1, -10.52, -10.36, 1.8, 0.98, 9.2, 4.56, 0.08, uv_scale=0.6, phys_mat="material/metal")

    # === MILITARY HALLWAYS & BLAST CORRIDORS (GROUND FLOOR, Y=0.0..3.3/4.6) ===
    # 1. Center Blast Passage (X=-3.4..+3.4, Z=+8.5..+17.0): troops march directly from Assembly Hall to Embarkation Ramp!
    add_solid_box("UBX_BlastWallL", 0, -4.0, -3.4, 0.0, 3.3, 8.5, 17.0, uv_scale=0.25)
    add_solid_box("UBX_BlastWallR", 0, 3.4, 4.0, 0.0, 3.3, 8.5, 17.0, uv_scale=0.25)
    # Heavy steel blast-door frames at both ends of Center Blast Passage (non-colliding trim framing wide 6.8m passage)
    for bz_trim, tag in ((8.55, "N"), (16.75, "S")):
        add_solid_box(f"UBX_BDJambL_{tag}", 1, -3.4, -3.05, 0.0, 3.3, bz_trim - 0.22, bz_trim + 0.22, uv_scale=0.5, collide=False)
        add_solid_box(f"UBX_BDJambR_{tag}", 1, 3.05, 3.4, 0.0, 3.3, bz_trim - 0.22, bz_trim + 0.22, uv_scale=0.5, collide=False)
        add_solid_box(f"UBX_BDLintel_{tag}", 1, -3.4, 3.4, 2.95, 3.3, bz_trim - 0.26, bz_trim + 0.26, uv_scale=0.5, collide=False)

    # 2. East Security Corridor partition wall (X=+9.6..+10.2) separating East Hallway (X=+10.2..+14.5) from Control-Bay & Assembly Wing
    # Open archway at Z=+8.5 into Gateroom; two wide 3.4m archways into Assembly Wing at Z=+19.0..+22.4 and Z=+25.0..+28.2
    add_solid_box("UBX_EastPartA", 0, 9.6, 10.2, 0.0, 3.3, 8.5, 19.0, uv_scale=0.24)
    add_solid_box("UBX_EastPartB", 0, 9.6, 10.2, 0.0, 4.6, 22.4, 25.0, uv_scale=0.24)
    add_solid_box("UBX_EastPartC", 0, 9.6, 10.2, 0.0, 4.6, 28.2, 29.0, uv_scale=0.24)
    # Lintels above East Wing archways
    add_solid_box("UBX_EastLint1", 0, 9.6, 10.2, 3.1, 4.6, 19.0, 22.4, uv_scale=0.24)
    add_solid_box("UBX_EastLint2", 0, 9.6, 10.2, 3.1, 4.6, 25.0, 28.2, uv_scale=0.24)
    # Steel framing at Gateroom East corridor entrance
    add_solid_box("UBX_EastGateFrameL", 1, 10.2, 10.45, 0.0, 3.3, 8.4, 8.85, uv_scale=0.5, collide=False)
    add_solid_box("UBX_EastGateFrameR", 1, 14.25, 14.5, 0.0, 3.3, 8.4, 8.85, uv_scale=0.5, collide=False)
    add_solid_box("UBX_EastGateLint", 1, 10.2, 14.5, 2.95, 3.3, 8.4, 8.85, uv_scale=0.5, collide=False)

    # 3. West Security Corridor partition wall (X=-10.2..-9.6) separating West Hallway (X=-14.5..-10.2)
    # Archway under Control Room vestibule at Z=+11.2..+14.4; two wide 3.4m archways into Assembly Wing at Z=+19.0..+22.4 & Z=+25.0..+28.2
    add_solid_box("UBX_WestPartN", 0, -10.2, -9.6, 0.0, 3.3, 8.5, 11.2, uv_scale=0.24)
    add_solid_box("UBX_WestLintN", 0, -10.2, -9.6, 2.8, 3.3, 11.2, 14.4, uv_scale=0.24)
    add_solid_box("UBX_WestPartA", 0, -10.2, -9.6, 0.0, 3.3, 14.4, 19.0, uv_scale=0.24)
    add_solid_box("UBX_WestPartB", 0, -10.2, -9.6, 0.0, 4.6, 22.4, 25.0, uv_scale=0.24)
    add_solid_box("UBX_WestPartC", 0, -10.2, -9.6, 0.0, 4.6, 28.2, 29.0, uv_scale=0.24)
    add_solid_box("UBX_WestLint1", 0, -10.2, -9.6, 3.1, 4.6, 19.0, 22.4, uv_scale=0.24)
    add_solid_box("UBX_WestLint2", 0, -10.2, -9.6, 3.1, 4.6, 25.0, 28.2, uv_scale=0.24)

    # Overhead steel ceiling conduit beams along East/West hallways and Assembly Hall (non-colliding visual detail)
    for bz_w in (19.0, 23.5, 27.5):
        add_solid_box(f"UBX_BeamW_{int(bz_w)}", 1, -14.5, 14.5, 4.15, 4.6, bz_w - 0.22, bz_w + 0.22, uv_scale=0.35, collide=False)
    for sx_c in (-1.0, 1.0):
        px = sx_c * 12.35
        add_solid_box(f"UBX_PipeCorr_{'R' if sx_c > 0 else 'L'}", 1, px - 0.14, px + 0.14, 3.05, 3.28, 10.5, 28.5, uv_scale=0.5, collide=False)
    add_solid_box("UBX_PipeBlastL", 1, -3.28, -3.02, 2.72, 2.94, 8.8, 16.5, uv_scale=0.5, collide=False)
    add_solid_box("UBX_PipeBlastR", 1, 3.02, 3.28, 2.72, 2.94, 8.8, 16.5, uv_scale=0.5, collide=False)

    # Under-Control-Room bay front lintel & steel framing (closes visually above East/West utility alcoves, keeps Center Passage open)
    add_solid_box("UBX_UnderCtrlBayL", 0, -9.6, -4.0, 0.0, 3.3, 8.5, 8.85, uv_scale=0.25)
    add_solid_box("UBX_UnderCtrlBayR", 0, 4.0, 9.6, 0.0, 3.3, 8.5, 8.85, uv_scale=0.25)
    add_solid_box("UBX_UnderCtrlRearL", 0, -9.6, -4.0, 0.0, 3.3, 16.5, 17.0, uv_scale=0.25)
    add_solid_box("UBX_UnderCtrlRearR", 0, 4.0, 9.6, 0.0, 3.3, 16.5, 17.0, uv_scale=0.25)

    # Assembly Hall structural corner pilasters framing the Armory & Briefing zones
    for px_a in (-9.6, -4.0, 4.0, 9.6):
        add_solid_box(f"UBX_AsmColS_{int(px_a + 20)}", 1, px_a - 0.20, px_a + 0.20, 0.0, 4.6, 28.65, 29.0, uv_scale=0.4, collide=False)

    # Decorative Gateroom blast door recess behind left & right walls
    add_solid_box("UBX_BlastDoorFrame", 1, 14.25, 14.5, 0.0, 3.4, -0.8, 2.2, uv_scale=0.4, collide=False)

    b.write(ASSET_DIR / "SG_SGC_Facility.txo")
    write_xob_meta(
        ASSET_DIR / "SG_SGC_Facility.xob.meta",
        GUIDS["SG_SGC_Facility.xob"],
        "Assets/Props/Stargate/SG_SGC_Facility.xob",
        [
            ("SG_SGC_Concrete", f'{{{GUIDS["SG_SGC_Concrete.emat"]}}}Assets/Props/Stargate/Data/SG_SGC_Concrete.emat'),
            ("SG_SGC_Metal", f'{{{GUIDS["SG_SGC_Metal.emat"]}}}Assets/Props/Stargate/Data/SG_SGC_Metal.emat'),
            ("SG_SGC_Glass", f'{{{GUIDS["SG_SGC_Glass.emat"]}}}Assets/Props/Stargate/Data/SG_SGC_Glass.emat'),
        ],
        colls,
        "{1A05231C3FD1627A}Common/Materials/Game/concrete.gamemat",
    )


def build_sgc_console():
    """USAF SGC Dialing Computer Console desk with dual glowing telemetry screens."""
    b = TxoBuilder("SG_SGC_Console", ["SG_SGC_Metal", "SG_SGC_Console"])
    # Desk pedestal base & cabinet body
    b.add_box(0, 0.0, 0.42, 0.0, 0.92, 0.42, 0.46, uv_scale=0.5)
    # Angled keyboard shelf facing +Z (operator stands at +Z)
    b.add_box(0, 0.0, 0.88, 0.14, 0.96, 0.05, 0.36, uv_scale=0.6)
    # Upper dual-monitor tactical hood
    b.add_box(0, 0.0, 1.15, -0.22, 0.90, 0.27, 0.24, uv_scale=0.5)
    # Front emissive CRT telemetry display panel facing +Z
    b.add_quad(
        1,
        (-0.84, 0.93, 0.025), (0.84, 0.93, 0.025), (0.84, 1.38, 0.025), (-0.84, 1.38, 0.025),
        (0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0),
        (0.0, 0.0, 1.0),
    )
    b.add_box_collider("UBX_Console", (0.0, 0.70, 0.0), (0.94, 0.70, 0.46), phys_mat="material/metal")
    b.write(ASSET_DIR / "SG_SGC_Console.txo")
    write_xob_meta(
        ASSET_DIR / "SG_SGC_Console.xob.meta",
        GUIDS["SG_SGC_Console.xob"],
        "Assets/Props/Stargate/SG_SGC_Console.xob",
        [
            ("SG_SGC_Metal", f'{{{GUIDS["SG_SGC_Metal.emat"]}}}Assets/Props/Stargate/Data/SG_SGC_Metal.emat'),
            ("SG_SGC_Console", f'{{{GUIDS["SG_SGC_Console.emat"]}}}Assets/Props/Stargate/Data/SG_SGC_Console.emat'),
        ],
        ["UBX_Console"],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


def build_dhd():
    b = TxoBuilder("SG_DHD", ["SG_Pedestal_Stone", "SG_DHD_Console"])
    segs = 24
    # Tilted circular DHD console disc (tilted 26° toward -Z, i.e., facing operator at -Z)
    tilt = math.radians(26.0)
    ct, st = math.cos(tilt), math.sin(tilt)
    center = (0.0, 1.04, 0.0)
    r_disc = 0.50
    disc_thick = 0.11

    def to_console(lx, ly, lz):
        # Local Y is normal to tilted face (pointing up and slightly toward -Z)
        ry = ly * ct + lz * st
        rz = -ly * st + lz * ct
        return (center[0] + lx, center[1] + ry, center[2] + rz)

    # Tapered stone pedestal column from Y=0.0 up to an angled cradle matching the tilted console underside
    rings = [
        (0.0, 0.54),
        (0.14, 0.54),
        (0.22, 0.36),
        (0.76, 0.29),
        (0.86, 0.36),
    ]
    for k in range(len(rings) - 1):
        y0, r0 = rings[k]
        y1, r1 = rings[k + 1]
        for i in range(segs):
            a0 = 2.0 * math.pi * i / segs
            a1 = 2.0 * math.pi * (i + 1) / segs
            c0, s0 = math.cos(a0), math.sin(a0)
            c1, s1 = math.cos(a1), math.sin(a1)
            p00 = (r0 * c0, y0, r0 * s0)
            p10 = (r0 * c1, y0, r0 * s1)
            p11 = (r1 * c1, y1, r1 * s1)
            p01 = (r1 * c0, y1, r1 * s0)
            u0, u1 = i / segs * 2.0, (i + 1) / segs * 2.0
            b.add_quad(0, p00, p01, p11, p10, (u0, y0), (u0, y1), (u1, y1), (u1, y0),
                       ((c0 + c1) * 0.5, 0.0, (s0 + s1) * 0.5))

    # Angled upper stone collar bridging cleanly from Y=0.86 (r=0.36) into the tilted console underside (no gap)
    y_neck, r_neck = rings[-1]
    r_cradle = 0.44
    for i in range(segs):
        a0 = 2.0 * math.pi * i / segs
        a1 = 2.0 * math.pi * (i + 1) / segs
        c0, s0 = math.cos(a0), math.sin(a0)
        c1, s1 = math.cos(a1), math.sin(a1)
        p00 = (r_neck * c0, y_neck, r_neck * s0)
        p10 = (r_neck * c1, y_neck, r_neck * s1)
        p01 = to_console(r_cradle * c0, 0.015, r_cradle * s0)
        p11 = to_console(r_cradle * c1, 0.015, r_cradle * s1)
        u0, u1 = i / segs * 2.0, (i + 1) / segs * 2.0
        b.add_quad(0, p00, p01, p11, p10, (u0, y_neck), (u0, 1.05), (u1, 1.05), (u1, y_neck),
                   ((c0 + c1) * 0.5, -0.15, (s0 + s1) * 0.5))

    top_n = (0.0, ct, -st)
    bot_n = (0.0, -ct, st)
    for i in range(segs):
        a0 = 2.0 * math.pi * i / segs
        a1 = 2.0 * math.pi * (i + 1) / segs
        c0, s0 = math.cos(a0), math.sin(a0)
        c1, s1 = math.cos(a1), math.sin(a1)
        # Console top glyph disc (mat 1)
        p_c = to_console(0.0, disc_thick, 0.0)
        p0 = to_console(r_disc * c0, disc_thick, r_disc * s0)
        p1 = to_console(r_disc * c1, disc_thick, r_disc * s1)
        uv0 = (0.5 + 0.49 * c0, 0.5 + 0.49 * s0)
        uv1 = (0.5 + 0.49 * c1, 0.5 + 0.49 * s1)
        b.add_tri(1, p_c, p0, p1, (0.5, 0.5), uv0, uv1, top_n)
        # Rim bevel (mat 0)
        pb0 = to_console(r_disc * 1.04 * c0, 0.0, r_disc * 1.04 * s0)
        pb1 = to_console(r_disc * 1.04 * c1, 0.0, r_disc * 1.04 * s1)
        b.add_quad(0, pb0, p0, p1, pb1, (0, 0), (0, 0.2), (0.2, 0.2), (0.2, 0),
                   ((c0 + c1) * 0.5, 0.2, (s0 + s1) * 0.5))
        # Underside
        p_cb = to_console(0.0, 0.0, 0.0)
        b.add_tri(0, p_cb, pb1, pb0, (0.5, 0.5), (0.6, 0.5), (0.4, 0.5), bot_n)

    b.add_box_collider("UBX_DHD", (0.0, 0.60, 0.0), (0.46, 0.60, 0.46), phys_mat="material/stone")
    b.write(ASSET_DIR / "SG_DHD.txo")
    write_xob_meta(
        ASSET_DIR / "SG_DHD.xob.meta",
        GUIDS["SG_DHD.xob"],
        "Assets/Props/Stargate/SG_DHD.xob",
        [
            ("SG_Pedestal_Stone", f'{{{GUIDS["SG_Pedestal_Stone.emat"]}}}Assets/Props/Stargate/Data/SG_Pedestal_Stone.emat'),
            ("SG_DHD_Console", f'{{{GUIDS["SG_DHD_Console.emat"]}}}Assets/Props/Stargate/Data/SG_DHD_Console.emat'),
        ],
        ["UBX_DHD"],
        "{1A05231C3FD1627A}Common/Materials/Game/concrete.gamemat",
    )


def build_dhd_dome():
    b = TxoBuilder("SG_DHD_Dome", ["SG_DHD_Dome"])
    segs = 20
    rings = 8
    radius = 0.145
    for ir in range(rings):
        p0 = (math.pi * 0.5) * ir / rings
        p1 = (math.pi * 0.5) * (ir + 1) / rings
        y0, r0 = radius * math.sin(p0), radius * math.cos(p0)
        y1, r1 = radius * math.sin(p1), radius * math.cos(p1)
        for ia in range(segs):
            a0 = 2.0 * math.pi * ia / segs
            a1 = 2.0 * math.pi * (ia + 1) / segs
            c0, s0 = math.cos(a0), math.sin(a0)
            c1, s1 = math.cos(a1), math.sin(a1)
            q00 = (r0 * c0, y0, r0 * s0)
            q10 = (r0 * c1, y0, r0 * s1)
            q11 = (r1 * c1, y1, r1 * s1)
            q01 = (r1 * c0, y1, r1 * s0)
            b.add_smooth_quad(
                0, q00, q01, q11, q10,
                (ia / segs, ir / rings), (ia / segs, (ir + 1) / rings),
                ((ia + 1) / segs, (ir + 1) / rings), ((ia + 1) / segs, ir / rings),
                q00, q01, q11, q10,
            )

    b.write(ASSET_DIR / "SG_DHD_Dome.txo")
    write_xob_meta(
        ASSET_DIR / "SG_DHD_Dome.xob.meta",
        GUIDS["SG_DHD_Dome.xob"],
        "Assets/Props/Stargate/SG_DHD_Dome.xob",
        [("SG_DHD_Dome", f'{{{GUIDS["SG_DHD_Dome.emat"]}}}Assets/Props/Stargate/Data/SG_DHD_Dome.emat')],
        [],
        "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat",
    )


# -----------------------------------------------------------------------------
# Procedural texture generators
# -----------------------------------------------------------------------------
def gen_naquadah_texture():
    rng = random.Random(101)
    size = 1024
    img = Image.new("RGB", (size, size), (42, 46, 52))
    px = img.load()
    for y in range(size):
        sy = math.sin(y * 0.055)
        for x in range(size):
            n = int((rng.random() - 0.5) * 18 + 6 * math.sin(x * 0.045) + 5 * sy)
            # Subtle brushed horizontal metallic wear
            brush = int(4 * math.sin(y * 0.9 + x * 0.02))
            r = max(18, min(86, 42 + n + brush))
            g = max(20, min(90, 45 + n + brush))
            b = max(24, min(98, 52 + n + brush))
            px[x, y] = (r, g, b)
    draw = ImageDraw.Draw(img)
    # Recessed SG-1 Ancient bevel panel seams & weathered grime lines
    for i in range(0, size, 128):
        draw.line([(i, 0), (i, size)], fill=(20, 22, 26), width=5)
        draw.line([(i + 5, 0), (i + 5, size)], fill=(70, 75, 84), width=2)
    for j in range(0, size, 256):
        draw.line([(0, j), (size, j)], fill=(20, 22, 26), width=5)
        draw.line([(0, j + 5), (size, j + 5)], fill=(70, 75, 84), width=2)
    for bx in range(64, size, 128):
        for by in range(128, size, 256):
            draw.rectangle([bx - 24, by - 44, bx + 24, by + 44], outline=(24, 27, 32), width=3)
            draw.rectangle([bx - 11, by - 18, bx + 11, by + 18], fill=(30, 33, 39), outline=(60, 65, 74), width=1)
            # Subtle Ancient corner rivets
            for rx in (bx - 36, bx + 36):
                for ry in (by - 62, by + 62):
                    draw.ellipse([rx - 4, ry - 4, rx + 4, ry + 4], fill=(64, 68, 76), outline=(22, 24, 28))
    img = img.filter(ImageFilter.SMOOTH)
    out = DATA_DIR / "SG_Naquadah_BCR.png"
    img.save(out)
    write_edds_meta(DATA_DIR / "SG_Naquadah_BCR.edds.meta", GUIDS["SG_Naquadah_BCR.edds"], "Assets/Props/Stargate/Data/SG_Naquadah_BCR.edds")


def gen_pedestal_texture():
    rng = random.Random(202)
    size = 512
    img = Image.new("RGB", (size, size), (62, 60, 56))
    px = img.load()
    for y in range(size):
        for x in range(size):
            n = int((rng.random() - 0.5) * 26 + 8 * math.sin(x * 0.04 + y * 0.03))
            px[x, y] = (max(28, min(115, 62 + n)), max(26, min(110, 60 + n)), max(24, min(105, 56 + n)))
    draw = ImageDraw.Draw(img)
    for y in range(0, size, 128):
        draw.line([(0, y), (size, y)], fill=(38, 36, 34), width=4)
        offset = 64 if (y // 128) % 2 else 0
        for x in range(offset, size, 128):
            draw.line([(x, y), (x, y + 128)], fill=(38, 36, 34), width=4)
    img = img.filter(ImageFilter.SMOOTH)
    img.save(DATA_DIR / "SG_Pedestal_BCR.png")
    write_edds_meta(DATA_DIR / "SG_Pedestal_BCR.edds.meta", GUIDS["SG_Pedestal_BCR.edds"], "Assets/Props/Stargate/Data/SG_Pedestal_BCR.edds")


def draw_stargate_glyph(draw: ImageDraw.ImageDraw, idx: int, cx: float, cy: float, r: float, color):
    """Draw a crisp iconic constellation glyph inside radius r."""
    if idx == 0:
        # Iconic Earth Point of Origin (At): pyramid + circle above apex
        draw.line([(cx - r * 0.65, cy + r * 0.52), (cx, cy - r * 0.25), (cx + r * 0.65, cy + r * 0.52)], fill=color, width=5)
        draw.line([(cx - r * 0.72, cy + r * 0.52), (cx + r * 0.72, cy + r * 0.52)], fill=color, width=4)
        draw.ellipse([cx - r * 0.20, cy - r * 0.72, cx + r * 0.20, cy - r * 0.32], outline=color, width=4)
        return
    rng = random.Random(700 + idx * 31)
    n_pts = 4 + (idx % 3)
    pts = []
    for k in range(n_pts):
        ang = rng.uniform(0, 2.0 * math.pi)
        rad = rng.uniform(r * 0.25, r * 0.78)
        pts.append((cx + rad * math.cos(ang), cy + rad * math.sin(ang)))
    for k in range(n_pts - 1):
        draw.line([pts[k], pts[k + 1]], fill=color, width=4)
    if idx % 2 == 0 and n_pts >= 3:
        draw.line([pts[-1], pts[0]], fill=color, width=3)
    for px, py in pts:
        draw.ellipse([px - 4, py - 4, px + 4, py + 4], fill=color)


def gen_glyph_strip_texture():
    w, h = 4096, 256
    img = Image.new("RGB", (w, h), (38, 41, 46))
    draw = ImageDraw.Draw(img)
    cell_w = w / NUM_GLYPHS
    for idx in range(NUM_GLYPHS):
        x0 = idx * cell_w
        x1 = (idx + 1) * cell_w
        cx = 0.5 * (x0 + x1)
        # Brushed pewter plate with strong dark groove bevels
        shade = 52 if idx % 2 == 0 else 44
        draw.rectangle([x0 + 4, 16, x1 - 4, h - 16], fill=(shade, shade + 2, shade + 6))
        draw.line([(x0, 0), (x0, h)], fill=(12, 13, 16), width=6)
        draw.line([(x0 + 6, 0), (x0 + 6, h)], fill=(96, 102, 112), width=2)
        draw.rectangle([x0, 0, x1, 16], fill=(28, 30, 35))
        draw.rectangle([x0, h - 16, x1, h], fill=(28, 30, 35))
        # High-contrast carved bright silver constellation glyph with deep shadow undercut
        draw_stargate_glyph(draw, idx, cx + 3, h * 0.5 + 3, 44, (10, 11, 14))
        draw_stargate_glyph(draw, idx, cx, h * 0.5, 44, (226, 232, 240))
    img.save(DATA_DIR / "SG_GlyphStrip_BCR.png")
    write_edds_meta(DATA_DIR / "SG_GlyphStrip_BCR.edds.meta", GUIDS["SG_GlyphStrip_BCR.edds"], "Assets/Props/Stargate/Data/SG_GlyphStrip_BCR.edds")


def _build_horizon_png(out_name: str, edds_key: str, phase: float, freq_mul: float, alpha_peak: int):
    size = 1024
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    px = img.load()
    half = size * 0.5
    for y in range(size):
        dy = (y - half) / half
        for x in range(size):
            dx = (x - half) / half
            r = math.hypot(dx, dy)
            if r > 1.0:
                px[x, y] = (0, 0, 0, 0)
                continue
            ang = math.atan2(dy, dx)
            # Layered SG-1 concentric ripples + swirling liquid mercury/water caustics
            ripple = 0.5 + 0.5 * math.sin((r * 28.0 * freq_mul) + phase + math.sin(ang * 5.0 + phase * 0.5) * 1.1)
            caustic = 0.5 + 0.5 * math.cos(dx * 15.0 * freq_mul + math.sin(dy * 13.0 + phase) * 1.5) * math.sin(dy * 14.0 * freq_mul - math.cos(dx * 12.0 - phase) * 1.4)
            swirl = 0.5 + 0.5 * math.sin(r * 16.0 - ang * 4.0 + phase)
            crest = (max(0.0, ripple * caustic)) ** 1.35
            rim = max(0.0, (r - 0.80) / 0.20) * (1.0 - max(0.0, (r - 0.94) / 0.06))
            core = max(0.0, 1.0 - r * 0.65) ** 1.2
            v = max(0.0, min(1.45, 0.28 * ripple + 0.34 * caustic + 0.20 * swirl + 0.42 * crest + 0.32 * core + 0.38 * rim))
            alpha = 1.0 if r < 0.92 else max(0.0, (1.0 - r) / 0.08)
            rr = int(max(0, min(255, 8 + 185 * max(0.0, v - 0.58))))
            gg = int(max(0, min(255, 76 + 179 * min(1.0, v * 0.92))))
            bb = int(max(0, min(255, 165 + 90 * min(1.0, v))))
            aa = int(max(0, min(255, alpha * alpha_peak)))
            px[x, y] = (rr, gg, bb, aa)
    img.save(DATA_DIR / out_name)
    write_edds_meta(DATA_DIR / f"{Path(out_name).stem}.edds.meta", GUIDS[edds_key], f"Assets/Props/Stargate/Data/{edds_key}")


def gen_event_horizon_texture():
    _build_horizon_png("SG_EventHorizon_EM.png", "SG_EventHorizon_EM.edds", 0.0, 1.0, 248)
    _build_horizon_png("SG_EventHorizon2_EM.png", "SG_EventHorizon2_EM.edds", 2.1, 1.35, 196)


def gen_kawoosh_texture():
    size = 1024
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    px = img.load()
    for y in range(size):
        t = y / (size - 1)
        env = (math.sin(max(0.0, min(1.0, t)) * math.pi)) ** 0.48
        for x in range(size):
            u = x / size
            ang = u * 2.0 * math.pi
            streak = 0.5 + 0.5 * math.sin(ang * 16.0 + t * 22.0) * math.cos(ang * 8.0 - t * 28.0)
            foam = 0.5 + 0.5 * math.sin(t * 52.0 + math.sin(ang * 11.0) * 2.4)
            tip_glow = max(0.0, (t - 0.55) / 0.45) ** 1.4 * 0.45
            v = max(0.0, min(1.0, 0.35 + 0.38 * streak + 0.32 * foam + tip_glow))
            rr = int(min(255, 95 + 160 * v))
            gg = int(min(255, 185 + 70 * v))
            bb = 255
            aa = int(min(255, 248 * env * (0.48 + 0.52 * v)))
            px[x, y] = (rr, gg, bb, aa)
    img.save(DATA_DIR / "SG_Kawoosh_EM.png")
    write_edds_meta(DATA_DIR / "SG_Kawoosh_EM.edds.meta", GUIDS["SG_Kawoosh_EM.edds"], "Assets/Props/Stargate/Data/SG_Kawoosh_EM.edds")


def gen_sgc_textures():
    """Generates reinforced concrete, industrial grating metal, SGC dialing console CRT, and wormhole transit tunnel."""
    # 1. SGC reinforced bunker concrete (1024x1024)
    rng = random.Random(303)
    size = 1024
    c_img = Image.new("RGB", (size, size), (84, 86, 88))
    cpx = c_img.load()
    for y in range(size):
        sy = math.sin(y * 0.035)
        for x in range(size):
            n = int((rng.random() - 0.5) * 18 + 6 * math.sin(x * 0.025) + 5 * sy)
            v = max(48, min(124, 84 + n))
            cpx[x, y] = (v, v + 1, v + 2)
    cd = ImageDraw.Draw(c_img)
    for i in range(0, size, 256):
        cd.line([(i, 0), (i, size)], fill=(54, 56, 58), width=5)
        cd.line([(0, i), (size, i)], fill=(54, 56, 58), width=5)
        cd.line([(i + 5, 0), (i + 5, size)], fill=(104, 106, 108), width=2)
    # Tie-rod form holes on cast concrete panels
    for bx in range(64, size, 128):
        for by in range(64, size, 128):
            cd.ellipse([bx - 5, by - 5, bx + 5, by + 5], fill=(42, 44, 46))
    c_img = c_img.filter(ImageFilter.SMOOTH)
    c_img.save(DATA_DIR / "SG_SGC_Concrete_BCR.png")
    write_edds_meta(DATA_DIR / "SG_SGC_Concrete_BCR.edds.meta", GUIDS["SG_SGC_Concrete_BCR.edds"], "Assets/Props/Stargate/Data/SG_SGC_Concrete_BCR.edds")

    # 2. SGC industrial ramp diamond-plate steel (512x512, clean tiling without border hazard stripes)
    size = 512
    m_img = Image.new("RGB", (size, size), (46, 50, 56))
    md = ImageDraw.Draw(m_img)
    for y in range(0, size, 32):
        for x in range(0, size, 32):
            off = 16 if (y // 32) % 2 else 0
            cx, cy = x + off, y + 16
            md.line([(cx - 7, cy - 3), (cx + 7, cy + 3)], fill=(68, 74, 82), width=3)
            md.line([(cx - 7, cy + 3), (cx + 7, cy - 3)], fill=(28, 31, 36), width=2)
    # Subtle welded plate grid seams
    for i in range(0, size, 256):
        md.line([(i, 0), (i, size)], fill=(30, 33, 38), width=4)
        md.line([(0, i), (size, i)], fill=(30, 33, 38), width=4)
        md.line([(i + 4, 0), (i + 4, size)], fill=(74, 80, 88), width=1)
        md.line([(0, i + 4), (size, i + 4)], fill=(74, 80, 88), width=1)
    m_img.save(DATA_DIR / "SG_SGC_Metal_BCR.png")
    write_edds_meta(DATA_DIR / "SG_SGC_Metal_BCR.edds.meta", GUIDS["SG_SGC_Metal_BCR.edds"], "Assets/Props/Stargate/Data/SG_SGC_Metal_BCR.edds")

    # 3. SGC Dialing Computer CRT Dual-Screen Telemetry (1024x512)
    scr = Image.new("RGB", (1024, 512), (8, 14, 22))
    sd = ImageDraw.Draw(scr)
    try:
        f_lg = ImageFont.truetype("arialbd.ttf", 28)
        f_sm = ImageFont.truetype("arialbd.ttf", 18)
    except OSError:
        f_lg = f_sm = ImageFont.load_default()
    # Left monitor: Stargate ring diagram + locked chevrons
    sd.rectangle([18, 18, 500, 494], fill=(6, 18, 30), outline=(42, 152, 210), width=4)
    sd.text((38, 34), "SGC DIALING COMPUTER", fill=(120, 220, 255), font=f_lg)
    sd.ellipse([118, 118, 398, 398], outline=(68, 180, 255), width=16)
    sd.ellipse([142, 142, 374, 374], outline=(24, 96, 165), width=6)
    for k in range(9):
        ang = math.radians(k * 40.0 - 90.0)
        cx = 258 + 140 * math.cos(ang)
        cy = 258 + 140 * math.sin(ang)
        col = (255, 148, 32) if k in (0, 1, 2, 3, 6, 7, 8) else (48, 72, 92)
        sd.polygon([(cx, cy - 10), (cx + 10, cy + 10), (cx - 10, cy + 10)], fill=col)
    sd.text((156, 434), "GATE STATUS: READY", fill=(88, 255, 142), font=f_sm)
    # Right monitor: chevron lock bars & telemetry
    sd.rectangle([524, 18, 1006, 494], fill=(6, 18, 30), outline=(42, 152, 210), width=4)
    sd.text((548, 34), "CHEVRON TELEMETRY", fill=(120, 220, 255), font=f_lg)
    for c in range(7):
        ry = 98 + c * 52
        sd.rectangle([552, ry, 976, ry + 36], fill=(14, 34, 52), outline=(48, 130, 180), width=2)
        sd.rectangle([558, ry + 6, 860, ry + 30], fill=(242, 148, 32) if c < 6 else (88, 220, 255))
        sd.text((874, ry + 8), "LOCKED", fill=(255, 220, 140), font=f_sm)
    scr.save(DATA_DIR / "SG_SGC_Console_BCR.png")
    write_edds_meta(DATA_DIR / "SG_SGC_Console_BCR.edds.meta", GUIDS["SG_SGC_Console_BCR.edds"], "Assets/Props/Stargate/Data/SG_SGC_Console_BCR.edds")

    # 4. SG-1 Full-Screen Wormhole Tunnel Transit Texture (1024x1024 RGB)
    UI_TEX_DIR.mkdir(parents=True, exist_ok=True)
    size = 1024
    tun = Image.new("RGB", (size, size), (0, 6, 26))
    tpx = tun.load()
    half = size * 0.5
    rng_t = random.Random(1997)
    # Precompute streaking starlight rays
    stars = [(rng_t.uniform(0, 2.0 * math.pi), rng_t.uniform(0.15, 0.95), rng_t.uniform(0.5, 1.0)) for _ in range(180)]
    for y in range(size):
        dy = (y - half) / half
        for x in range(size):
            dx = (x - half) / half
            r = math.hypot(dx, dy)
            ang = math.atan2(dy, dx)
            # Perspective radial vortex tunnel rings
            depth = 1.0 / max(r, 0.04)
            ring = 0.5 + 0.5 * math.sin(depth * 2.1 + math.sin(ang * 6.0) * 0.6)
            spiral = 0.5 + 0.5 * math.sin(ang * 10.0 + depth * 1.4)
            streaks = 0.5 + 0.5 * math.cos(ang * 32.0 + math.sin(depth * 0.5) * 1.8)
            core = max(0.0, 1.0 - r * 1.45) ** 2.2
            edge = max(0.0, min(1.0, 1.25 - r * 0.65))
            energy = (0.35 * ring + 0.30 * spiral + 0.25 * streaks * r) * edge + 1.15 * core
            rr = int(max(0, min(255, 12 + 235 * max(0.0, core + 0.25 * max(0.0, energy - 0.55)))))
            gg = int(max(0, min(255, 48 + 207 * min(1.0, energy * 0.92))))
            bb = int(max(0, min(255, 130 + 125 * min(1.0, energy * 1.15))))
            tpx[x, y] = (rr, gg, bb)
    td = ImageDraw.Draw(tun)
    for ang, dist, bri in stars:
        r0 = dist * half * 0.55
        r1 = r0 + (32.0 + 72.0 * dist)
        col = (int(120 + 135 * bri), int(200 + 55 * bri), 255)
        td.line([(half + r0 * math.cos(ang), half + r0 * math.sin(ang)), (half + r1 * math.cos(ang), half + r1 * math.sin(ang))], fill=col, width=2)
    tun.save(UI_TEX_DIR / "SG_WormholeTunnel_UI.png")
    write_edds_meta(UI_TEX_DIR / "SG_WormholeTunnel_UI.edds.meta", GUIDS["SG_WormholeTunnel_UI.edds"], "UI/Textures/Stargate/SG_WormholeTunnel_UI.edds")


def gen_dhd_console_texture():
    size = 512
    img = Image.new("RGB", (size, size), (50, 50, 54))
    draw = ImageDraw.Draw(img)
    cx = cy = size // 2
    draw.ellipse([10, 10, size - 10, size - 10], fill=(42, 42, 46), outline=(108, 100, 86), width=8)
    draw.ellipse([80, 80, size - 80, size - 80], outline=(86, 80, 70), width=5)
    draw.ellipse([160, 160, size - 160, size - 160], outline=(86, 80, 70), width=5)
    # Outer ring: 20 trapezoidal glyph keys
    for i in range(20):
        a = 2.0 * math.pi * i / 20.0
        kx = cx + 195 * math.cos(a)
        ky = cy + 195 * math.sin(a)
        draw.ellipse([kx - 20, ky - 20, kx + 20, ky + 20], fill=(66, 63, 58), outline=(126, 114, 92), width=2)
        draw_stargate_glyph(draw, i, kx, ky, 12, (224, 194, 138))
    # Inner ring: 19 glyph keys
    for i in range(19):
        a = 2.0 * math.pi * i / 19.0 + 0.1
        kx = cx + 122 * math.cos(a)
        ky = cy + 122 * math.sin(a)
        draw.ellipse([kx - 16, ky - 16, kx + 16, ky + 16], fill=(62, 60, 56), outline=(118, 106, 86), width=2)
        draw_stargate_glyph(draw, 20 + i, kx, ky, 9, (220, 188, 132))
    # Center socket ring for translucent dome
    draw.ellipse([cx - 64, cy - 64, cx + 64, cy + 64], fill=(95, 28, 14), outline=(165, 92, 42), width=6)
    img.save(DATA_DIR / "SG_DHD_Console_BCR.png")
    write_edds_meta(DATA_DIR / "SG_DHD_Console_BCR.edds.meta", GUIDS["SG_DHD_Console_BCR.edds"], "Assets/Props/Stargate/Data/SG_DHD_Console_BCR.edds")


# -----------------------------------------------------------------------------
# Materials (.emat)
# -----------------------------------------------------------------------------
def write_emat(filename: str, body: str):
    path = DATA_DIR / filename
    path.write_text(body.strip() + "\n", encoding="utf-8")
    write_simple_meta(
        DATA_DIR / f"{filename}.meta",
        GUIDS[filename],
        f"Assets/Props/Stargate/Data/{filename}",
        "EMATResourceClass",
    )


def gen_materials():
    write_emat("SG_Naquadah_Dark.emat", f"""MatPBRBasic {{
 Color 0.58 0.60 0.64 1
 MetalnessScale 0.36
 RoughnessScale 0.58
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_Naquadah_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_Naquadah_BCR.edds"
}}""")
    write_emat("SG_Pedestal_Stone.emat", f"""MatPBRBasic {{
 Color 0.88 0.86 0.82 1
 MetalnessScale 0.05
 RoughnessScale 0.78
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_Pedestal_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_Pedestal_BCR.edds"
}}""")
    write_emat("SG_GlyphRing.emat", f"""MatPBRBasic {{
 Color 0.88 0.90 0.94 1
 MetalnessScale 0.45
 RoughnessScale 0.46
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_GlyphStrip_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_GlyphStrip_BCR.edds"
}}""")
    write_emat("SG_Chevron_Frame.emat", f"""MatPBRBasic {{
 Color 0.52 0.54 0.58 1
 MetalnessScale 0.42
 RoughnessScale 0.52
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_Naquadah_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_Naquadah_BCR.edds"
}}""")
    write_emat("SG_Chevron_Glow.emat", """MatPBRBasic {
 Color 0.04 0.015 0.008 1
 Emissive 1.0 0.22 0.015 1
 EmissiveLV 2.8
 EmissiveAbsoluteLV 0
 MetalnessScale 0.08
 RoughnessScale 0.14
}""")
    write_emat("SG_EventHorizon.emat", f"""MatPBRBasic {{
 Color 0.04 0.34 0.92 1
 Emissive 0.08 0.54 1.0 1
 EmissiveLV 1.15
 EmissiveAbsoluteLV 0
 Cull none
 Sort translucent
 CastShadow 0
 ReceiveShadow 0
 AlphaMul 0.98
 BlendMode AlphaBlend
 EmissiveMap "{{{GUIDS["SG_EventHorizon_EM.edds"]}}}Assets/Props/Stargate/Data/SG_EventHorizon_EM.edds"
 OpacityMap "{{{GUIDS["SG_EventHorizon_EM.edds"]}}}Assets/Props/Stargate/Data/SG_EventHorizon_EM.edds"
}}""")
    write_emat("SG_EventHorizon2.emat", f"""MatPBRBasic {{
 Color 0.08 0.48 1.0 1
 Emissive 0.22 0.72 1.0 1
 EmissiveLV 0.95
 EmissiveAbsoluteLV 0
 Cull none
 Sort translucent
 CastShadow 0
 ReceiveShadow 0
 AlphaMul 0.85
 BlendMode AlphaBlend
 EmissiveMap "{{{GUIDS["SG_EventHorizon2_EM.edds"]}}}Assets/Props/Stargate/Data/SG_EventHorizon2_EM.edds"
 OpacityMap "{{{GUIDS["SG_EventHorizon2_EM.edds"]}}}Assets/Props/Stargate/Data/SG_EventHorizon2_EM.edds"
}}""")
    write_emat("SG_Kawoosh.emat", f"""MatPBRBasic {{
 Color 0.35 0.78 1.0 1
 Emissive 0.45 0.88 1.0 1
 EmissiveLV 1.65
 EmissiveAbsoluteLV 0
 Cull none
 Sort translucent
 CastShadow 0
 ReceiveShadow 0
 AlphaMul 0.96
 BlendMode AlphaBlend
 EmissiveMap "{{{GUIDS["SG_Kawoosh_EM.edds"]}}}Assets/Props/Stargate/Data/SG_Kawoosh_EM.edds"
 OpacityMap "{{{GUIDS["SG_Kawoosh_EM.edds"]}}}Assets/Props/Stargate/Data/SG_Kawoosh_EM.edds"
}}""")
    write_emat("SG_KawooshCore.emat", f"""MatPBRBasic {{
 Color 0.72 0.94 1.0 1
 Emissive 0.82 0.96 1.0 1
 EmissiveLV 2.3
 EmissiveAbsoluteLV 0
 Cull none
 Sort translucent
 CastShadow 0
 ReceiveShadow 0
 AlphaMul 0.92
 BlendMode AlphaBlend
 EmissiveMap "{{{GUIDS["SG_Kawoosh_EM.edds"]}}}Assets/Props/Stargate/Data/SG_Kawoosh_EM.edds"
 OpacityMap "{{{GUIDS["SG_Kawoosh_EM.edds"]}}}Assets/Props/Stargate/Data/SG_Kawoosh_EM.edds"
}}""")
    write_emat("SG_SGC_Concrete.emat", f"""MatPBRBasic {{
 Color 0.86 0.87 0.88 1
 MetalnessScale 0.02
 RoughnessScale 0.84
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_SGC_Concrete_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_SGC_Concrete_BCR.edds"
}}""")
    write_emat("SG_SGC_Metal.emat", f"""MatPBRBasic {{
 Color 0.76 0.78 0.82 1
 MetalnessScale 0.52
 RoughnessScale 0.48
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_SGC_Metal_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_SGC_Metal_BCR.edds"
}}""")
    write_emat("SG_SGC_Glass.emat", """MatPBRBasic {
 Color 0.42 0.62 0.68 1
 MetalnessScale 0.1
 RoughnessScale 0.08
 Cull none
 Sort translucent
 CastShadow 0
 ReceiveShadow 0
 AlphaMul 0.22
 BlendMode AlphaBlend
}""")
    write_emat("SG_SGC_Console.emat", f"""MatPBRBasic {{
 Color 0.95 0.98 1.0 1
 Emissive 0.78 0.90 1.0 1
 EmissiveLV 1.4
 EmissiveAbsoluteLV 0
 EmissiveMap "{{{GUIDS["SG_SGC_Console_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_SGC_Console_BCR.edds"
 BCRMap "{{{GUIDS["SG_SGC_Console_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_SGC_Console_BCR.edds"
}}""")
    write_emat("SG_DHD_Console.emat", f"""MatPBRBasic {{
 Color 0.95 0.92 0.86 1
 MetalnessScale 0.35
 RoughnessScale 0.50
 DielectricReflectance 0.04
 BCRMap "{{{GUIDS["SG_DHD_Console_BCR.edds"]}}}Assets/Props/Stargate/Data/SG_DHD_Console_BCR.edds"
}}""")
    write_emat("SG_DHD_Dome.emat", """MatPBRBasic {
 Color 0.95 0.22 0.05 1
 Emissive 1.0 0.24 0.04 1
 EmissiveLV 3.6
 EmissiveAbsoluteLV 0
 MetalnessScale 0.05
 RoughnessScale 0.14
}""")


# -----------------------------------------------------------------------------
# Synthesized SFX (.wav + GC_SG_Stargate.acp)
# -----------------------------------------------------------------------------
def save_wav(filename: str, samples: list[float], sr: int = 44100):
    out_path = SAMPLE_DIR / filename
    out_path.parent.mkdir(parents=True, exist_ok=True)
    peak = max((abs(s) for s in samples), default=1.0)
    scale = 0.85 / max(peak, 1e-6)
    with wave.open(str(out_path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        frames = bytearray()
        for s in samples:
            val = int(max(-32767, min(32767, s * scale * 32767.0)))
            frames.extend(struct.pack("<h", val))
        wf.writeframes(bytes(frames))
    write_wav_meta(
        SAMPLE_DIR / f"{filename}.meta",
        GUIDS[filename],
        f"Sounds/Stargate/Samples/{filename}",
    )


def biquad_filter(samples: list[float], sr: int, mode: str, freq: float, q: float = 0.707) -> list[float]:
    """2-pole Robert Bristow-Johnson biquad filter (lowpass/bandpass/highpass)."""
    freq = max(20.0, min(sr * 0.45, freq))
    q = max(0.15, q)
    w0 = 2.0 * math.pi * freq / sr
    cw, sw = math.cos(w0), math.sin(w0)
    alpha = sw / (2.0 * q)
    a0 = 1.0 + alpha
    if mode == "lp":
        b0 = ((1.0 - cw) * 0.5) / a0
        b1 = (1.0 - cw) / a0
        b2 = ((1.0 - cw) * 0.5) / a0
    elif mode == "hp":
        b0 = ((1.0 + cw) * 0.5) / a0
        b1 = -(1.0 + cw) / a0
        b2 = ((1.0 + cw) * 0.5) / a0
    else:  # bandpass (constant 0 dB peak gain)
        b0 = alpha / a0
        b1 = 0.0
        b2 = -alpha / a0
    a1 = (-2.0 * cw) / a0
    a2 = (1.0 - alpha) / a0
    x1 = x2 = y1 = y2 = 0.0
    out = [0.0] * len(samples)
    for i, x0 in enumerate(samples):
        y0 = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        out[i] = y0
        x2, x1 = x1, x0
        y2, y1 = y1, y0
    return out


def make_seamless_loop(samples: list[float], xf_len: int) -> list[float]:
    """Equal-power circular crossfade tail into head for click-free looping."""
    n = len(samples)
    xf = min(xf_len, n // 4)
    out = samples[: n - xf]
    for i in range(xf):
        t = i / float(xf)
        fade_out = math.cos(t * math.pi * 0.5)
        fade_in = math.sin(t * math.pi * 0.5)
        out[i] = samples[n - xf + i] * fade_out + samples[i] * fade_in
    return out


def soft_saturate(samples: list[float], drive: float = 1.2) -> list[float]:
    return [math.tanh(s * drive) for s in samples]


def gen_sounds():
    sr = 44100
    rng = random.Random(1997)

    # Helper noise generators
    def white(n):
        return [rng.uniform(-1.0, 1.0) for _ in range(n)]

    def brown(n):
        acc = 0.0
        out = [0.0] * n
        for i in range(n):
            acc = max(-1.0, min(1.0, acc * 0.992 + rng.uniform(-0.08, 0.08)))
            out[i] = acc
        return out

    # 1. Ring spin: heavy geared stone/naquadah wheel rolling rumble (3.5s seamless loop)
    xf = int(sr * 0.35)
    n = int(sr * 3.5) + xf
    w1 = biquad_filter(brown(n), sr, "lp", 92.0, 0.9)
    w2 = biquad_filter(white(n), sr, "bp", 215.0, 2.2)
    w3 = biquad_filter(white(n), sr, "bp", 68.0, 1.6)
    spin = [0.0] * n
    for i in range(n):
        t = i / sr
        # Heavy rhythmic gear-track cog pulse (~10.5 Hz) with slow mechanical torque drift
        gear = 0.62 + 0.38 * (0.5 + 0.5 * math.sin(2.0 * math.pi * 10.5 * t + 0.25 * math.sin(2.0 * math.pi * 1.4 * t))) ** 1.6
        groan = 0.14 * math.sin(2.0 * math.pi * (142.0 + 3.0 * math.sin(2.0 * math.pi * 0.8 * t)) * t)
        groan += 0.09 * math.sin(2.0 * math.pi * 214.0 * t)
        clatter = 0.45 * w2[i] * (0.4 + 0.6 * (0.5 + 0.5 * math.sin(2.0 * math.pi * 21.0 * t)) ** 3.0)
        spin[i] = 1.65 * w1[i] * gear + 0.8 * w3[i] + clatter + groan
    spin = make_seamless_loop(soft_saturate(spin, 1.35), xf)
    save_wav("SG_RingSpin.wav", spin, sr)

    # 2. Chevron lock: iconic SG-1 pneumatic slide + heavy sub-bass KA-CHUNK + metallic clamp + warm crystal surge (1.15s)
    n = int(sr * 1.15)
    lock_n = biquad_filter(white(n), sr, "bp", 420.0, 2.0)
    clack_hi = biquad_filter(white(n), sr, "bp", 1280.0, 3.2)
    slide_n = biquad_filter(white(n), sr, "bp", 920.0, 1.8)
    lock = [0.0] * n
    phase = 0.0
    for i in range(n):
        t = i / sr
        # Stage A: pneumatic slide-in (0.00..0.11s)
        slide_env = math.sin(min(1.0, t / 0.10) * math.pi) if t < 0.10 else 0.0
        slide = 0.9 * slide_n[i] * slide_env
        # Stage B: heavy sub-bass mechanical lock impact at t=0.07s ("KA-")
        t1 = max(0.0, t - 0.07)
        if t >= 0.07:
            f_sub = 40.0 + 95.0 * math.exp(-t1 * 18.0)
            phase += 2.0 * math.pi * f_sub / sr
            thud = 1.15 * math.exp(-t1 * 10.5) * math.sin(phase)
            metal1 = math.exp(-t1 * 34.0) * (
                0.55 * math.sin(2.0 * math.pi * 412.0 * t1)
                + 0.35 * math.sin(2.0 * math.pi * 762.0 * t1)
                + 0.25 * math.sin(2.0 * math.pi * 1295.0 * t1)
            )
            crunch1 = 1.1 * lock_n[i] * math.exp(-t1 * 26.0)
        else:
            thud = metal1 = crunch1 = 0.0
        # Stage C: secondary clamping bolt slam at t=0.22s ("-CHUNK!")
        t2 = max(0.0, t - 0.22)
        if t >= 0.22:
            thud2 = 0.95 * math.exp(-t2 * 13.0) * math.sin(2.0 * math.pi * (46.0 + 70.0 * math.exp(-t2 * 22.0)) * t2)
            metal2 = math.exp(-t2 * 28.0) * (
                0.45 * math.sin(2.0 * math.pi * 348.0 * t2)
                + 0.38 * math.sin(2.0 * math.pi * 688.0 * t2)
            )
            snap2 = 1.45 * clack_hi[i] * math.exp(-t2 * 40.0)
        else:
            thud2 = metal2 = snap2 = 0.0
        # Stage D: subtle warm crystal ignition swell (NOT a shrill beep)
        t3 = max(0.0, t - 0.24)
        if t >= 0.24:
            sw_env = min(1.0, t3 / 0.14) * math.exp(-t3 * 3.8)
            glow = sw_env * (
                0.22 * math.sin(2.0 * math.pi * 220.0 * t3)
                + 0.14 * math.sin(2.0 * math.pi * 330.0 * t3)
            )
        else:
            glow = 0.0
        lock[i] = slide + thud + metal1 + crunch1 + thud2 + metal2 + snap2 + glow
    save_wav("SG_ChevronLock.wav", soft_saturate(lock, 1.45), sr)

    # 3. Kawoosh: pressure-drop inhale + massive chest-thump boom + 3 sweeping turbulent water/plasma roar layers (2.8s)
    n = int(sr * 2.8)
    raw = white(n)
    roar_lo = biquad_filter(raw, sr, "lp", 260.0, 0.85)
    roar_mid = biquad_filter(raw, sr, "bp", 680.0, 1.05)
    roar_hi = biquad_filter(raw, sr, "bp", 1850.0, 0.9)
    kaw = [0.0] * n
    ph_k = 0.0
    for i in range(n):
        t = i / sr
        # Brief vacuum inhale before boom (0..0.14s)
        if t < 0.14:
            inh = (t / 0.14) ** 2.0 * 0.45
            kaw[i] = inh * (roar_mid[i] * 0.9 + roar_hi[i] * 0.5)
            continue
        tb = t - 0.14
        # Massive sub-bass shockwave boom
        f_b = 26.0 + 112.0 * math.exp(-tb * 4.6)
        ph_k += 2.0 * math.pi * f_b / sr
        boom_env = min(1.0, tb / 0.045) * math.exp(-tb * 1.45)
        boom = 1.45 * boom_env * math.sin(ph_k)
        # Chaotic turbulent liquid-plasma surge + rolling splash AM
        turb = 0.68 + 0.32 * math.sin(2.0 * math.pi * 6.5 * tb + 1.8 * math.sin(2.0 * math.pi * 1.7 * tb))
        lo_env = min(1.0, tb / 0.08) * math.exp(-tb * 0.95)
        mid_env = min(1.0, tb / 0.14) * math.exp(-max(0.0, tb - 0.18) * 1.25)
        hi_env = min(1.0, tb / 0.06) * math.exp(-tb * 1.85)
        # Retraction liquid wash around 1.4s..2.6s
        wash = math.exp(-((tb - 1.55) / 0.48) ** 2.0) * (0.55 * roar_mid[i] + 0.35 * roar_lo[i])
        kaw[i] = boom + turb * (1.85 * lo_env * roar_lo[i] + 1.45 * mid_env * roar_mid[i] + 0.95 * hi_env * roar_hi[i]) + wash
    save_wav("SG_Kawoosh.wav", soft_saturate(kaw, 1.55), sr)

    # 4. Wormhole loop: deep cavern energy bed + silky LFO-swept rushing water shimmer (4.0s seamless loop)
    xf = int(sr * 0.5)
    n = int(sr * 4.0) + xf
    w_raw = white(n)
    b_low = biquad_filter(brown(n), sr, "lp", 115.0, 0.8)
    s_mid = biquad_filter(w_raw, sr, "bp", 310.0, 1.4)
    s_hi = biquad_filter(w_raw, sr, "bp", 820.0, 1.7)
    loop = [0.0] * n
    for i in range(n):
        t = i / sr
        swell1 = 0.65 + 0.35 * math.sin(2.0 * math.pi * 0.5 * t)
        swell2 = 0.58 + 0.42 * math.sin(2.0 * math.pi * 0.75 * t + 1.2)
        sub_bed = 0.28 * math.sin(2.0 * math.pi * 52.0 * t) + 0.14 * math.sin(2.0 * math.pi * 53.5 * t)
        loop[i] = 1.45 * b_low[i] + sub_bed + 0.85 * s_mid[i] * swell1 + 0.38 * s_hi[i] * swell2
    loop = make_seamless_loop(soft_saturate(loop, 1.15), xf)
    save_wav("SG_WormholeLoop.wav", loop, sr)

    # 5. Transit whoosh: liquid immersion splash + sweeping doppler air-to-water whoosh + sub bloom (1.05s)
    n = int(sr * 1.05)
    tr_raw = white(n)
    tr_lo = biquad_filter(tr_raw, sr, "lp", 280.0, 0.9)
    tr_hi = biquad_filter(tr_raw, sr, "bp", 1350.0, 1.1)
    tr = [0.0] * n
    ph_t = 0.0
    for i in range(n):
        t = i / sr
        env = math.sin(min(1.0, t / 1.05) * math.pi) ** 0.75
        freq = 360.0 * math.exp(-t * 2.2) + 48.0
        ph_t += 2.0 * math.pi * freq / sr
        splash = math.exp(-t * 5.0) * 1.1 * tr_hi[i]
        tr[i] = env * (0.48 * math.sin(ph_t) + 1.65 * tr_lo[i] + 0.75 * tr_hi[i] * (1.0 - t / 1.05)) + splash
    save_wav("SG_Transit.wav", soft_saturate(tr, 1.3), sr)

    # 6. Wormhole collapse/close: rapid descending power-drain + crisp wet vacuum implosion snap (1.35s)
    n = int(sr * 1.35)
    cl_n = biquad_filter(white(n), sr, "bp", 560.0, 1.2)
    cl_hi = biquad_filter(white(n), sr, "bp", 1700.0, 1.8)
    cl = [0.0] * n
    ph_c = 0.0
    for i in range(n):
        t = i / sr
        freq = 310.0 * math.exp(-t * 2.9) + 28.0
        ph_c += 2.0 * math.pi * freq / sr
        drain_env = math.exp(-t * 2.35)
        snap = math.exp(-((t - 0.14) / 0.06) ** 2.0) * (1.4 * cl_hi[i] + 0.9 * cl_n[i])
        cl[i] = drain_env * (0.65 * math.sin(ph_c) + 1.05 * cl_n[i]) + snap
    save_wav("SG_Close.wav", soft_saturate(cl, 1.35), sr)

    # 7. Dial fail / lock abort: heavy descending hydraulic groan + hollow disengagement clunk (0.95s)
    n = int(sr * 0.95)
    fl_n = biquad_filter(white(n), sr, "bp", 260.0, 1.6)
    fl = [0.0] * n
    ph_f = 0.0
    for i in range(n):
        t = i / sr
        f = 135.0 * math.exp(-t * 2.4) + 36.0
        ph_f += 2.0 * math.pi * f / sr
        groan = math.exp(-t * 2.6) * (0.62 * math.sin(ph_f) + 0.35 * math.sin(ph_f * 1.48))
        tc = max(0.0, t - 0.18)
        clunk = (1.0 if t >= 0.18 else 0.0) * math.exp(-tc * 18.0) * (0.7 * math.sin(2.0 * math.pi * 88.0 * tc) + 0.9 * fl_n[i])
        fl[i] = groan + 0.65 * fl_n[i] * math.exp(-t * 3.8) + clunk
    save_wav("SG_DialFail.wav", soft_saturate(fl, 1.4), sr)

    # 8. DHD key press: heavy carved-stone button depress thump + warm Ancient crystal chime (0.35s)
    n = int(sr * 0.35)
    btn_n = biquad_filter(white(n), sr, "bp", 380.0, 2.0)
    btn = [0.0] * n
    for i in range(n):
        t = i / sr
        stone_thump = math.exp(-t * 32.0) * (0.85 * math.sin(2.0 * math.pi * 115.0 * t) + 0.95 * btn_n[i])
        tc = max(0.0, t - 0.025)
        chime_env = (1.0 if t >= 0.025 else 0.0) * math.exp(-tc * 10.5)
        chime = chime_env * (0.38 * math.sin(2.0 * math.pi * 540.0 * tc) + 0.19 * math.sin(2.0 * math.pi * 810.0 * tc))
        btn[i] = stone_thump + chime
    save_wav("SG_DHDButton.wav", soft_saturate(btn, 1.2), sr)
    gen_acp()


def gen_acp():
    """Build Enfusion Audio Project using layered Arma Reforger base-game studio samples."""
    # Each event: (event_name, idx, amp_id, is_loop, fade_in_ms, fade_out_ms, banks)
    # Each bank: (bank_id, label, vol, pitch, pitch_var, samples)
    events = [
        ("SOUND_SG_RING_SPIN", 0, 30739, True, 150, 350, [
            (18000, "TurretRot", -1, -7, 0.2, [
                "{037511F07D836F22}Sounds/Vehicles/Wheeled/LAV25/Samples/Turret/Vehicles_LAV25_Turret_Rotation_LP.wav",
            ]),
            (18010, "RadarRot", -4, -5, 0.2, [
                "{6D7C892306163EFF}Sounds/Structures/Military/Radar/Samples/ApproachRadar_Rotation_LP.wav",
            ]),
        ]),
        ("SOUND_SG_CHEVRON_LOCK", 1, 30739, False, 0, 0, [
            (18001, "TurretStop", 1, -4, 0.35, [
                "{014A24FFBD03DA91}Sounds/Vehicles/Wheeled/LAV25/Samples/Turret/Vehicles_LAV25_Turret_Rotation_Stop_01.wav",
                "{98549D66A0E4EB01}Sounds/Vehicles/Wheeled/LAV25/Samples/Turret/Vehicles_LAV25_Turret_Rotation_Stop_02.wav",
                "{EF5EF5EE54460471}Sounds/Vehicles/Wheeled/LAV25/Samples/Turret/Vehicles_LAV25_Turret_Rotation_Stop_03.wav",
            ]),
            (18011, "HatchClunk", -2, -6, 0.4, [
                "{7F3C0C1197EA5FE5}Sounds/Structures/_ShaderData/Doors/Samples/Metalic/Hatch/Door_Metal_Hatch_Close_Finish_1.wav",
                "{E622B5888A0D6E75}Sounds/Structures/_ShaderData/Doors/Samples/Metalic/Hatch/Door_Metal_Hatch_Close_Finish_2.wav",
                "{9128DD007EAF8105}Sounds/Structures/_ShaderData/Doors/Samples/Metalic/Hatch/Door_Metal_Hatch_Close_Finish_3.wav",
            ]),
            (18021, "MetalSlam", -5, -8, 0.5, [
                "{C3473063B2CA0800}Sounds/Destruction/Multiphase/Samples/MetalHeavy/Destruction_Multiphase_MetalHeavy_Impact_01.wav",
                "{5A5989FAAF2D3990}Sounds/Destruction/Multiphase/Samples/MetalHeavy/Destruction_Multiphase_MetalHeavy_Impact_02.wav",
                "{2D53E1725B8FD6E0}Sounds/Destruction/Multiphase/Samples/MetalHeavy/Destruction_Multiphase_MetalHeavy_Impact_03.wav",
            ]),
        ]),
        ("SOUND_SG_KAWOOSH", 2, 30740, False, 0, 0, [
            (18002, "WaterBlast", 2, -3, 0.3, [
                "{EB64239A41C040F2}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Medium_Water_Close_01.wav",
                "{727A9A035C277162}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Medium_Water_Close_02.wav",
                "{0570F28BA8859E12}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Medium_Water_Close_03.wav",
            ]),
            (18012, "WaterSplash", 0, -2, 0.3, [
                "{C6B29ECE919D6CC0}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Medium_Water_SplashLayer_Close_01.wav",
                "{5FAC27578C7A5D50}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Medium_Water_SplashLayer_Close_02.wav",
                "{671893BF2A49094E}Sounds/Explosions/_SharedData/Debris/Debris_Generic_Medium_WaterSplash_01.wav",
                "{FE062A2637AE38DE}Sounds/Explosions/_SharedData/Debris/Debris_Generic_Medium_WaterSplash_02.wav",
            ]),
            (18022, "ThunderTail", -2, -5, 0.3, [
                "{3352A9509C12553F}Sounds/Environment/Ambients2D/Samples/Thunder/Environment_Thunder_1.wav",
                "{AA4C10C981F564AF}Sounds/Environment/Ambients2D/Samples/Thunder/Environment_Thunder_2.wav",
            ]),
        ]),
        ("SOUND_SG_WORMHOLE_LOOP", 3, 30739, True, 300, 600, [
            (18003, "UnderWaterBed", 0, -2, 0.15, [
                "{E6A430B79FFAA1AE}Sounds/Environment/Ambients2D/Samples/Bed/Environment_Bed_UnderWater_LP.wav",
            ]),
            (18013, "GeneratorHum", -7, -6, 0.15, [
                "{D402E33E348549A9}Sounds/Structures/BuildingParts/DieselGenerator_01/Samples/Structure_DieselGenerator_Hum_01.wav",
            ]),
        ]),
        ("SOUND_SG_TRANSIT", 4, 30739, False, 0, 0, [
            (18004, "SmallSplash", 1, -3, 0.3, [
                "{D5408A97DE807611}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Small_Water_SplashLayer_Close_01.wav",
            ]),
            (18014, "SmallWaterBody", -2, -6, 0.3, [
                "{2C94C0599A419264}Sounds/Explosions/_SharedData/Bodies/Explosion_Body_Small_Water_Close_01.wav",
            ]),
        ]),
        ("SOUND_SG_CLOSE", 5, 30739, False, 0, 0, [
            (18005, "GenPowerDown", 0, -4, 0.25, [
                "{D4F217170EFEBCBF}Sounds/Props/Military/Generators/Sampes/Props_GeneratorMilitary_TurnOff.wav",
            ]),
            (18015, "CloseSplash", -2, -3, 0.25, [
                "{421B064D78829E80}Sounds/Explosions/_SharedData/Debris/Debris_Generic_Small_WaterSplash_01.wav",
            ]),
        ]),
        ("SOUND_SG_DIAL_FAIL", 6, 30739, False, 0, 0, [
            (18006, "FloodPowerOff", 0, -3, 0.2, [
                "{0521E864EB383F8F}Sounds/Props/Military/Generators/Sampes/Props_GeneratorFloodlight_TurnOff.wav",
            ]),
            (18016, "RadioError", -1, -4, 0.2, [
                "{84B6A2D0C3490FF3}Sounds/Items/Equipment/Radios/Samples/Items_Radio_Switch_Error_1.wav",
            ]),
        ]),
        ("SOUND_SG_DHD_KEY", 7, 30739, False, 0, 0, [
            (18007, "HeavySwitch", 0, -2, 0.3, [
                "{61F6200D44709699}Sounds/Vehicles/Wheeled/BRDM2/Samples/Vehicles_BRDM2_LightsSwitch_On.wav",
            ]),
            (18017, "RadioBeep", -5, 0, 0.3, [
                "{BE2FF24090F3DC01}Sounds/VO/KS/Ingame/Samples/RadioBeep/Radio_BeepOn_01.wav",
            ]),
        ]),
    ]

    sounds_blocks = []
    mixer_links = []
    shader_blocks = []
    bank_blocks = []
    aux_links = []
    for ev_name, idx, amp_id, is_loop, fi_ms, fo_ms, banks in events:
        sid = 15000 + idx
        shid = 20000 + idx
        sounds_blocks.append(f"""  SoundClass {{
   id {sid}
   name "{ev_name}"
   version 5
   tl 0 {idx * 140}
   ins {{
    ConnectionsClass connections {{
     id 64
     links {{
      ConnectionClass connection {{
       id {shid}
       port 65
      }}
     }}
    }}
   }}
   outState 1035
   outStatePort 79879
  }}""")
        mixer_links.append(f"""      ConnectionClass connection {{
       id {sid}
       port 65
      }}""")
        aux_links.append(f"""      ConnectionClass connection {{
       id {sid}
       port 5
      }}""")
        bank_links = []
        for b_idx, (bid, b_label, vol, pitch, pvar, samples) in enumerate(banks):
            bank_links.append(f"""      ConnectionClass connection {{
       id {bid}
       port 65
      }}""")
            loop_props = ""
            if is_loop:
                loop_props = (
                    '   "Loop count" 255\n'
                    '   "Infinite loop" 1\n'
                    f'   "Termination Fade Out" {fo_ms}\n'
                    f'   "Fade in time" {fi_ms}\n'
                )
            sample_lines = []
            for s_i, s_path in enumerate(samples):
                idx_line = f"\n     Index {s_i}" if s_i > 0 else ""
                sample_lines.append(f"""    AudioBankSampleClass Sample {{
     Filename "{s_path}"{idx_line}
    }}""")
            bank_blocks.append(f"""  BankLocalClass {{
   id {bid}
   name "{ev_name} {b_label}"
   version 7
   tl {-460 - b_idx * 190} {idx * 140}
   Volume {vol}
   "Volume variance" 0.3
   Pitch {pitch}
   "Pitch variance" {pvar}
{loop_props}   Samples {{
{chr(10).join(sample_lines)}
   }}
  }}""")

        shader_blocks.append(f"""  ShaderClass {{
   id {shid}
   name "{ev_name} Shader"
   version 5
   tl -240 {idx * 140}
   ins {{
    ConnectionsClass connections {{
     id 0
     links {{
      ConnectionClass connection {{
       id 10268
       port 65
      }}
     }}
    }}
    ConnectionsClass connections {{
     id 1
     links {{
      ConnectionClass connection {{
       id {amp_id}
       port 65
      }}
     }}
    }}
    ConnectionsClass connections {{
     id 2
     links {{
      ConnectionClass connection {{
       id 11285
       port 65
      }}
     }}
    }}
    ConnectionsClass connections {{
     id 64
     links {{
{chr(10).join(bank_links)}
     }}
    }}
   }}
   pi {{
    7 0
   }}
  }}""")

    acp = f"""AudioClass {{
 signals {{
  SignalClass {{
   id 7181
   name "Signal Reverb"
   tl 278.571 -244.286
   res "{{76CBB40EF7F227B6}}Sounds/_SharedData/Signals/Reverb/Reverb_Base.sig"
   inputsport {{
    1 35 40 112 139
   }}
   outputsport {{
    34 39 105 106 107 110
   }}
   inputvalues {{
    40 0 0 15627 16000
   }}
   inputvaluesmin {{
    0 0 0 0 0
   }}
   inputvaluesmax {{
    100 1 1 16000 16000
   }}
   path "{{76CBB40EF7F227B6}}Sounds/_SharedData/Signals/Reverb/Reverb_Base.sig"
  }}
  SignalClass {{
   id 12301
   name "Signal Occlusion"
   tl -936.667 -129.333
   res "{{A45B14CDEA2D5DCD}}Sounds/_SharedData/Signals/Props/Props_Occlusion.sig"
   inputsport {{
    1 6 7 23 52 56
   }}
   outputsport {{
    5 37
   }}
   inputvalues {{
    0 0 0 0 1000 400
   }}
   inputvaluesmin {{
    0 0 0 0 0 0
   }}
   inputvaluesmax {{
    1 1 1 1 10000 10000
   }}
   path "{{A45B14CDEA2D5DCD}}Sounds/_SharedData/Signals/Props/Props_Occlusion.sig"
  }}
 }}
 sounds {{
{chr(10).join(sounds_blocks)}
 }}
 mixers {{
  MixerClass {{
   id 1035
   name "FinalMix"
   version 4
   tl 278.5 50.333
   res "{{B764D803219C775E}}Sounds/FinalMix.afm"
   ins {{
    ConnectionsClass connections {{
     id 79879
     links {{
{chr(10).join(mixer_links)}
     }}
    }}
    ConnectionsClass connections {{
     id 152583
     links {{
      ConnectionClass connection {{
       id 6173
       port 65
      }}
     }}
    }}
   }}
   pi {{
    49152 0
   }}
   path "{{B764D803219C775E}}Sounds/FinalMix.afm"
   inputs {{
    "WPN_Handling" "WPN_Shots" "WPN_Explosions" "WNP_BulletHits" "CHAR" "ENV_AMB_2D" "VEH_Animations" "Impacts" "Dialogue" "Music" "ENV_Doors" "VEH_Engine" "VEH_Tires" "VON" "SFX" "SFX_Reverb" "VON_Reverb" "Dialogue_Reverb" "Impacts_EXT" "ENV_AMB_3D" "WPN_SonicCracks" "CHAR_Gear" "PA" "SFX_Reverb_Exterior" "UI" "ENV_AMB_3D_Reverb_Exterior" "SFX_Direct" "SFX_Reverb_Small" "SFX_Reverb_Medium" "SFX_Reverb_Large" "WPN_Shots_Player"
   }}
  }}
 }}
 shaders {{
{chr(10).join(shader_blocks)}
 }}
 amplitudes {{
  AmplitudeClass : "{{0D21136AFB782262}}Sounds/_SharedData/Configs/Amplitude/_SharedData/Amplitude_-16LUFS_to_-15LUFS.conf" {{
   id 30739
   name "Amplitude_Stargate_Main"
   comment ""
   version 5
   tl -456.667 110.667
   parent "{{0D21136AFB782262}}Sounds/_SharedData/Configs/Amplitude/_SharedData/Amplitude_-16LUFS_to_-15LUFS.conf"
  }}
  AmplitudeClass : "{{197B780224F9CD10}}Sounds/_SharedData/Configs/Amplitude/_SharedData/Amplitude_-10LUFS_to_-8LUFS.conf" {{
   id 30740
   name "Amplitude_Stargate_Kawoosh"
   comment ""
   version 5
   tl -456.667 240.0
   parent "{{197B780224F9CD10}}Sounds/_SharedData/Configs/Amplitude/_SharedData/Amplitude_-10LUFS_to_-8LUFS.conf"
  }}
 }}
 frequency {{
  FrequencyClass : "{{0005FE42A6D80399}}Sounds/_SharedData/Configs/Frequency/_SharedData/Frequency_DynamicUpdate.conf" {{
   id 11285
   version 5
   tl -456.667 -1.333
   parent "{{0005FE42A6D80399}}Sounds/_SharedData/Configs/Frequency/_SharedData/Frequency_DynamicUpdate.conf"
   ins {{
    ConnectionsClass connections {{
     id 4
     links {{
      ConnectionClass connection {{
       id 12301
       port 37
      }}
     }}
    }}
   }}
   pi {{
    16 0
   }}
   pu {{
    16 0
   }}
  }}
 }}
 banks_local {{
{chr(10).join(bank_blocks)}
 }}
 spatialities {{
  SpatialityClass {{
   id 10268
   name "Spatiality"
   version 5
   tl -456.667 -65.333
   spatialFactor 1
  }}
 }}
 auxOuts {{
  AuxOutClass {{
   id 6173
   name "AuxOut INT"
   version 5
   tl 278.571 -61.666
   ins {{
    ConnectionsClass connections {{
     id 0
     links {{
{chr(10).join(aux_links)}
     }}
    }}
    ConnectionsClass connections {{
     id 1
     links {{
      ConnectionClass connection {{
       id 7181
       port 34
      }}
     }}
    }}
    ConnectionsClass connections {{
     id 2
     links {{
      ConnectionClass connection {{
       id 7181
       port 39
      }}
     }}
    }}
   }}
   pi {{
    7 0
   }}
   pu {{
    6 0
   }}
   OSPort 152583
  }}
 }}
 version 1
}}
"""
    SOUND_DIR.mkdir(parents=True, exist_ok=True)
    (SOUND_DIR / "GC_SG_Stargate.acp").write_text(acp, encoding="utf-8")
    write_simple_meta(
        SOUND_DIR / "GC_SG_Stargate.acp.meta",
        GUIDS["GC_SG_Stargate.acp"],
        "Sounds/Stargate/GC_SG_Stargate.acp",
        "AudioProjectResourceClass",
    )


# -----------------------------------------------------------------------------
# UI concept mockup (ui-workflow.md)
# -----------------------------------------------------------------------------
def gen_ui_concept():
    UI_REF_DIR.mkdir(parents=True, exist_ok=True)
    w, h = 1280, 720
    # Illustrative softened Arland-like slate background
    bg = Image.new("RGB", (w, h), (38, 46, 52))
    d = ImageDraw.Draw(bg)
    d.rectangle([0, 0, w, 340], fill=(74, 88, 98))
    d.ellipse([480, 120, 800, 440], outline=(105, 118, 128), width=26)
    bg = bg.filter(ImageFilter.GaussianBlur(10))

    overlay = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    od = ImageDraw.Draw(overlay)
    try:
        f_title = ImageFont.truetype("arialbd.ttf", 22)
        f_cat = ImageFont.truetype("arialbd.ttf", 12)
        f_row = ImageFont.truetype("arialbd.ttf", 15)
        f_sub = ImageFont.truetype("arial.ttf", 12)
        f_key = ImageFont.truetype("arialbd.ttf", 12)
    except OSError:
        f_title = f_cat = f_row = f_sub = f_key = ImageFont.load_default()

    px0, py0, px1, py1 = 150, 96, 1130, 624
    # Charcoal translucent panel
    od.rectangle([px0, py0, px1, py1], fill=(16, 18, 22, 232), outline=(66, 70, 78, 255), width=1)
    # Header bar
    od.line([(px0, py0 + 52), (px1, py0 + 52)], fill=(54, 58, 66, 255), width=1)
    od.text((px0 + 24, py0 + 14), "STARGATE  /  SGC ALPHA", fill=(242, 244, 248, 255), font=f_title)
    od.text((px1 - 120, py0 + 19), "READY", fill=(176, 182, 192, 255), font=f_cat)

    # Sidebar divider
    sx = px0 + 278
    od.line([(sx, py0 + 52), (sx, py1 - 56)], fill=(54, 58, 66, 255), width=1)
    od.text((px0 + 24, py0 + 70), "KNOWN GATES", fill=(140, 146, 156, 255), font=f_cat)

    gates = [
        ("P3X-888 ABYDOS", "26-06-14-31-11-29", "READY", True),
        ("P2X-416 CHULAK", "18-02-30-12-25-33", "READY", False),
    ]
    gy = py0 + 98
    for name, addr, st, sel in gates:
        if sel:
            od.rectangle([px0 + 14, gy, sx - 14, gy + 54], fill=(214, 178, 42, 48))
            od.rectangle([px0 + 14, gy, px0 + 18, gy + 54], fill=(235, 196, 48, 255))
        else:
            od.rectangle([px0 + 14, gy, sx - 14, gy + 54], fill=(255, 255, 255, 0))
        od.text((px0 + 28, gy + 10), name, fill=(245, 247, 250, 255), font=f_row)
        od.text((px0 + 28, gy + 31), f"{addr}   {st}", fill=(166, 172, 182, 255), font=f_sub)
        gy += 62

    # Right panel: 7-chevron readout strip
    rx = sx + 26
    od.text((rx, py0 + 70), "ADDRESS", fill=(140, 146, 156, 255), font=f_cat)
    selected_glyphs = [26, 6, 14, 31, 11, 29, 0]
    for ci in range(7):
        bx0 = rx + ci * 92
        by0 = py0 + 96
        bx1 = bx0 + 82
        by1 = by0 + 46
        is_origin = ci == 6
        fill_c = (214, 178, 42, 42) if not is_origin else (38, 42, 50, 230)
        edge_c = (235, 196, 48, 255) if not is_origin else (96, 102, 112, 255)
        od.rectangle([bx0, by0, bx1, by1], fill=fill_c, outline=edge_c, width=1)
        g_idx = selected_glyphs[ci]
        od.text((bx0 + 10, by0 + 7), f"CH {ci + 1}" if not is_origin else "ORIG", fill=(160, 166, 176, 255), font=f_sub)
        od.text((bx0 + 10, by0 + 23), f"{g_idx:02d} {GLYPH_CODES[g_idx]}", fill=(246, 248, 250, 255), font=f_key)

    # 39-glyph manual dial pad (6 rows x 7 cols)
    od.text((rx, py0 + 160), "GLYPHS", fill=(140, 146, 156, 255), font=f_cat)
    sel_set = {26, 6, 14, 31, 11, 29}
    gx0, gy0 = rx, py0 + 184
    kw, kh, gap = 86, 42, 6
    for gi in range(39):
        col = gi % 7
        row = gi // 7
        x0 = gx0 + col * (kw + gap)
        y0 = gy0 + row * (kh + gap)
        active = gi in sel_set
        od.rectangle(
            [x0, y0, x0 + kw, y0 + kh],
            fill=(214, 178, 42, 54) if active else (34, 37, 44, 210),
            outline=(235, 196, 48, 255) if active else (72, 76, 84, 255),
            width=1,
        )
        od.text((x0 + 12, y0 + 14), f"{gi:02d} {GLYPH_CODES[gi]}", fill=(245, 247, 250, 255), font=f_key)

    # Bottom action bar
    by = py1 - 56
    od.line([(px0, by), (px1, by)], fill=(54, 58, 66, 255), width=1)
    actions = [
        ("DIAL", px1 - 124, True),
        ("SHUT DOWN", px1 - 252, False),
        ("CLEAR", px0 + 24, False),
        ("BACK", px0 + 122, False),
        ("CLOSE", px0 + 220, False),
    ]
    for label, ax0, primary in actions:
        aw = 112 if primary else (118 if label == "SHUT DOWN" else 88)
        od.rectangle(
            [ax0, by + 11, ax0 + aw, by + 45],
            fill=(214, 178, 42, 72) if primary else (38, 42, 48, 220),
            outline=(235, 196, 48, 255) if primary else (88, 94, 104, 255),
            width=1,
        )
        od.text((ax0 + 16, by + 20), label, fill=(248, 250, 252, 255), font=f_key)

    comp = Image.alpha_composite(bg.convert("RGBA"), overlay)
    comp.convert("RGB").save(UI_REF_DIR / "concept_v1.png")
    (UI_REF_DIR / "README.md").write_text(
        "# Stargate Dial Menu — Concept v1\n\n"
        "- Active image: `concept_v1.png` (illustrative blurred background; not game evidence).\n"
        "- Style: monochrome translucent charcoal surface, white/gray hierarchy, yellow reserved strictly for selected/active state.\n"
        "- Zero explanatory prose: labels only (`KNOWN GATES`, `ADDRESS`, `GLYPHS`, `DIAL`, `SHUT DOWN`, `CLEAR`, `BACK`, `CLOSE`).\n",
        encoding="utf-8",
    )


def main():
    ASSET_DIR.mkdir(parents=True, exist_ok=True)
    DATA_DIR.mkdir(parents=True, exist_ok=True)
    SAMPLE_DIR.mkdir(parents=True, exist_ok=True)

    print("Generating textures...")
    gen_naquadah_texture()
    gen_pedestal_texture()
    gen_glyph_strip_texture()
    gen_event_horizon_texture()
    gen_kawoosh_texture()
    gen_dhd_console_texture()
    gen_sgc_textures()

    print("Generating materials...")
    gen_materials()

    print("Generating TXO meshes...")
    build_outer_ring()
    build_outer_ring_sgc()
    build_glyph_ring()
    build_chevron()
    build_event_horizon()
    build_event_horizon2()
    build_kawoosh()
    build_kawoosh_core()
    build_dhd()
    build_dhd_dome()
    build_sgc_facility()
    build_sgc_console()

    print("Generating audio samples & ACP...")
    gen_sounds()

    print("Generating UI concept mockup...")
    gen_ui_concept()
    print("Done.")


if __name__ == "__main__":
    main()
