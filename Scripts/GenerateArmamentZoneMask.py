"""Create an isolated RGB zone-mask candidate from an Atelier UV0 source and explicit recipe.

No Unreal/Blender import, no asset writes. Use Blender's bundled Python + NumPy.
See docs/Design/Armement/ARMEMENT_PRODUCTION01_SPECIFICATION.md §5.4.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import zlib

import numpy as np


CHANNELS = {"R": 0, "G": 1, "B": 2}
AXES = {"X": 0, "Y": 1, "Z": 2}
SCHEMA = "GrimrockArmamentUV0.v1"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def exact_keys(obj, required, optional=()):
    if not isinstance(obj, dict) or not set(required) <= obj.keys() or obj.keys() - set(required) - set(optional):
        raise ValueError(f"Champs attendus : {required} ; facultatifs : {optional}")


def integer(value, low, high, name):
    if type(value) is not int or not low <= value <= high:
        raise ValueError(f"{name} doit être un entier entre {low} et {high}")
    return value


def finite(value, name):
    if type(value) not in (float, int) or not math.isfinite(value):
        raise ValueError(f"{name} doit être un nombre fini")
    return float(value)


def load_inputs(source, recipe):
    exact_keys(source, ("schema", "mesh", "position_space", "uv_origin", "build_scale", "triangles"))
    if source["schema"] != SCHEMA or source["uv_origin"] != "top_left":
        raise ValueError("Format source UV0 non reconnu")
    if not isinstance(source["mesh"], str) or not source["mesh"]:
        raise ValueError("Mesh source absent")
    exact_keys(recipe, ("mesh", "slot", "resolution", "padding", "rules"), ("remainder",))
    if recipe["mesh"] != source["mesh"]:
        raise ValueError("La recette ne correspond pas au mesh de la source")
    if not isinstance(recipe["slot"], str) or not recipe["slot"]:
        raise ValueError("Choisir explicitement le slot source")
    resolution = integer(recipe["resolution"], 16, 4096, "resolution")
    if resolution & (resolution - 1):
        raise ValueError("La résolution doit être une puissance de deux")
    padding = integer(recipe["padding"], 0, min(64, resolution // 4), "padding")
    remainder = recipe.get("remainder")
    if remainder is not None and remainder not in CHANNELS:
        raise ValueError("remainder doit désigner R, G ou B")
    if not isinstance(recipe["rules"], list) or not recipe["rules"]:
        raise ValueError("Au moins une règle explicite est requise")
    if not isinstance(source["triangles"], list) or not source["triangles"]:
        raise ValueError("Aucun triangle source")
    scale = np.asarray(source["build_scale"], dtype=float)
    if scale.shape != (3,) or not np.isfinite(scale).all() or np.any(scale == 0):
        raise ValueError("BuildScale3D non valide")
    # Source positions are kept before build scaling; make this explicit in the recipe docs.
    triangles, seen = [], set()
    for t in source["triangles"]:
        exact_keys(t, ("id", "slot", "xyz", "uv"))
        identifier = integer(t["id"], 0, 2**31 - 1, "id")
        if identifier in seen:
            raise ValueError("Identifiant de triangle dupliqué")
        seen.add(identifier)
        if t["slot"] != recipe["slot"]:
            continue
        xyz, uv = np.asarray(t["xyz"], dtype=float), np.asarray(t["uv"], dtype=float)
        if xyz.shape != (3, 3) or uv.shape != (3, 2) or not np.isfinite(xyz).all() or not np.isfinite(uv).all():
            raise ValueError(f"Triangle {identifier} invalide")
        triangles.append((identifier, xyz, uv))
    if not triangles:
        raise ValueError("Slot source sans triangle")
    selected = {t[0] for t in triangles}
    rules = []
    for i, rule in enumerate(recipe["rules"]):
        exact_keys(rule, ("channel",), ("triangles", "axis", "range_cm", "feather_cm"))
        channel = rule["channel"]
        if channel not in CHANNELS or channel == remainder:
            raise ValueError(f"Canal invalide ou réservé au reste : règle {i}")
        ids = rule.get("triangles")
        if ids is not None:
            if not isinstance(ids, list) or not ids or any(type(x) is not int for x in ids):
                raise ValueError(f"Liste de triangles invalide : règle {i}")
            ids = set(ids)
            if not ids <= selected:
                raise ValueError(f"Triangle absent du slot sélectionné : règle {i}")
        axis = rule.get("axis")
        if axis is None:
            if "range_cm" in rule or "feather_cm" in rule or ids is None:
                raise ValueError(f"Règle {i} : préciser des triangles ou une bande axiale")
            rules.append((CHANNELS[channel], ids, None, 0., 0., 0.))
        else:
            if axis not in AXES or not isinstance(rule.get("range_cm"), list) or len(rule["range_cm"]) != 2:
                raise ValueError(f"Bande axiale invalide : règle {i}")
            lo, hi = (finite(v, "range_cm") for v in rule["range_cm"])
            fade = finite(rule.get("feather_cm", 0), "feather_cm")
            if hi <= lo or fade < 0 or 2 * fade > hi - lo:
                raise ValueError(f"Bornes/transition invalides : règle {i}")
            rules.append((CHANNELS[channel], ids, AXES[axis], lo, hi, fade))
    return triangles, rules, resolution, padding, remainder


def smoothstep(x):
    x = np.clip(x, 0., 1.)
    return x * x * (3. - 2. * x)


def zone_weights(identifier, positions, rules, remainder, rule_hits):
    weights = np.zeros((len(positions), 3), dtype=float)
    for i, (channel, ids, axis, lo, hi, fade) in enumerate(rules):
        if ids is not None and identifier not in ids:
            continue
        if axis is None:
            value = np.ones(len(positions))
        else:
            p = positions[:, axis]
            if fade:
                value = smoothstep((p - lo) / fade) * smoothstep((hi - p) / fade)
            else:
                value = ((p >= lo) & (p <= hi)).astype(float)
        rule_hits[i] += int(np.count_nonzero(value > 0))
        weights[:, channel] = np.maximum(weights[:, channel], value)
    total = weights.sum(axis=1)
    conflicts = int(np.count_nonzero(total > 1. + 1e-8))
    if remainder is not None:
        weights[:, CHANNELS[remainder]] = np.clip(1. - total, 0., 1.)
    return np.rint(weights * 255.).astype(np.uint8), conflicts


def rasterize(source, recipe):
    triangles, rules, r, padding, remainder = load_inputs(source, recipe)
    mask = np.zeros((r, r, 3), dtype=np.uint8)
    # Do not substitute a wrapped/guessed UV or skip degenerate triangles silently.
    covered = np.zeros((r, r), dtype=bool)
    outside = degenerate = degenerate_xyz = overlap = conflicts = rule_conflicts = max_diff = missed = 0
    rule_hits = [0] * len(rules)
    for identifier, xyz, uv in triangles:
        if np.any(uv < -1e-5) or np.any(uv > 1.00001):
            outside += 1
            continue
        if np.linalg.norm(np.cross(xyz[1] - xyz[0], xyz[2] - xyz[0])) ** 2 <= 1e-16:
            degenerate_xyz += 1
            continue
        a, b, c = uv
        v, q = b - a, c - a
        determinant = v[0] * q[1] - v[1] * q[0]
        if abs(determinant) <= 2e-12:
            degenerate += 1
            continue
        # Pixel centres, V=0 at the top of the generated PNG.
        u = np.clip(uv, 0., 1.) * r - .5
        lo = np.maximum(np.ceil(u.min(axis=0)).astype(int), 0)
        hi = np.minimum(np.floor(u.max(axis=0)).astype(int), r - 1)
        if np.any(lo > hi):
            missed += 1
            continue
        ix, iy = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1))
        x, y = (ix + .5) / r - a[0], (iy + .5) / r - a[1]
        s, t = (x * q[1] - y * q[0]) / determinant, (v[0] * y - v[1] * x) / determinant
        ok = (s >= -1e-8) & (t >= -1e-8) & (s + t <= 1. + 1e-8)
        ix, iy, s, t = ix[ok], iy[ok], s[ok], t[ok]
        if not len(ix):
            missed += 1
            continue
        pos = xyz[0] + s[:, None] * (xyz[1] - xyz[0]) + t[:, None] * (xyz[2] - xyz[0])
        values, new_conflicts = zone_weights(identifier, pos, rules, remainder, rule_hits)
        rule_conflicts += new_conflicts
        prev = covered[iy, ix]
        if np.any(prev):
            # Preserve first writer, compare every subsequent hit against it.
            diff = np.abs(mask[iy[prev], ix[prev]].astype(np.int16) - values[prev].astype(np.int16)).max(axis=1)
            overlap += int(prev.sum())
            conflicts += int((diff > 1).sum())
            max_diff = max(max_diff, int(diff.max()))
        mask[iy[~prev], ix[~prev]] = values[~prev]
        covered[iy, ix] = True
    counts = {
        "triangles_slot": len(triangles), "resolution": r,
        "triangles_uv_outside": outside, "triangles_uv_degenerate": degenerate,
        "triangles_xyz_degenerate": degenerate_xyz, "triangles_without_texel_center": missed,
        "covered_texels": int(covered.sum()), "overlap_hits": overlap,
        "conflicting_overlap_hits_gt1": conflicts, "max_overlap_difference_8bit": max_diff,
        "conflicting_rule_hits": rule_conflicts, "rule_positive_hits": rule_hits,
        "covered_nonzero_rgb": [int(np.count_nonzero(mask[:, :, i][covered])) for i in range(3)],
        "padding_texels": 0,
    }
    errors = []
    for count, label in [(outside, "UV hors [0,1]"), (degenerate, "UV dégénérés"), (degenerate_xyz, "Géométrie dégénérée"),
                         (conflicts, "Poids conflictuels en recouvrement UV"), (rule_conflicts, "Poids RGB cumulés > 1")]:
        if count:
            errors.append(f"{label} : {count}")
    if not covered.any():
        errors.append("Aucun texel couvert")
    for i, count in enumerate(rule_hits):
        if not count:
            errors.append(f"Règle sans texel positif : {i}")
    counts["errors"] = errors
    if errors:
        return None, counts
    filled = covered.copy()
    # Deterministic one-step propagation into uncovered gutters; never change covered texels.
    for _ in range(padding):
        old, dest = filled.copy(), filled.copy()
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)):
            yy, xx = slice(max(0, dy), min(r, r + dy)), slice(max(0, dx), min(r, r + dx))
            sy, sx = slice(max(0, -dy), min(r, r - dy)), slice(max(0, -dx), min(r, r - dx))
            take = old[sy, sx] & ~dest[yy, xx]
            mask[yy, xx][take] = mask[sy, sx][take]
            dest[yy, xx][take] = True
        filled = dest
    counts["padding_texels"] = int(filled.sum() - covered.sum())
    return mask, counts


def png_bytes(a):
    height, width, _ = a.shape
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + row.tobytes() for row in a), 9)) + chunk(b"IEND", b""))


def generate(source_path, recipe_path, out, allowed_root):
    # Inputs are read-only. Output must be a new directory under Saved/DevTemp.
    allowed_root = allowed_root.resolve()
    out = out.resolve()
    if not out.is_relative_to(allowed_root) or out == allowed_root:
        raise ValueError("Sortie refusée hors de Saved/DevTemp")
    s, p = source_path.read_bytes(), recipe_path.read_bytes()
    source, recipe = json.loads(s), json.loads(p)
    mask, report = rasterize(source, recipe)
    report.update(schema="GrimrockArmamentMaskReport.v1", mesh=source["mesh"], slot=recipe["slot"],
                  source_sha256=digest(s), recipe_sha256=digest(p), source_position_space=source["position_space"],
                  build_scale=source["build_scale"], uv_origin=source["uv_origin"],
                  scope="Candidat UV0 RGB, chevauchements échantillonnés aux centres des texels uniquement; pas de preuve des mips ni du rendu.")
    data = png_bytes(mask) if mask is not None else None
    if data is not None:
        report["png_sha256"] = digest(data)
    out.mkdir(parents=True, exist_ok=False)
    if data is not None:
        with (out / "ProgressionMask_Candidate.png").open("xb") as f:
            f.write(data)
    with (out / "mask_report.json").open("x", encoding="utf-8") as f:
        json.dump(report, f, indent=2, ensure_ascii=False)
        f.write("\n")
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--recipe", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent / "Saved" / "DevTemp"
    try:
        report = generate(args.source, args.recipe, args.out, root)
    except (OSError, ValueError, TypeError, OverflowError) as exc:
        parser.exit(2, f"Refus : {exc}\n")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 2 if report["errors"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
