#!/usr/bin/env python3
"""Validate the architecture model and render a deterministic offline explorer."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "tools/architecture"
DOCS = ROOT / "docs/architecture"
STATUSES = {"implemented", "planned", "exploratory"}
KINDS = {"depends", "owns", "lifetime", "calls", "data", "builds", "verifies", "deploys"}
VENDOR_SHA256 = "01f8eb13651e2ab576d59b3757006707a916e460828707de37a34b40b7a0ff06"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate(model, root=ROOT):
    require(model["schemaVersion"] == 1, "Unsupported model schema")
    require(re.fullmatch(r"[0-9a-f]{40}", model["snapshot"]), "Invalid snapshot SHA")
    require(model["repository"] == "https://github.com/pdm-pcb/CylinderBank", "Unexpected repository")
    nodes = {n["id"]: n for n in model["nodes"]}
    require(len(nodes) == len(model["nodes"]), "Duplicate node ID")
    require(model["root"] in nodes, "Unknown root")
    require(nodes[model["root"]]["parent"] is None, "Root has parent")
    for id_, n in nodes.items():
        require(re.fullmatch(r"[a-z][a-z0-9-]*", id_), f"Invalid node ID: {id_}")
        require(n["status"] in STATUSES and n["kind"] in {"project", "subsystem", "scope", "component"},
                f"Invalid node classification: {id_}")
        require(bool(n["name"] and n["summary"]), f"Missing description: {id_}")
        parent = n["parent"]
        seen = {id_}
        while parent is not None:
            require(parent in nodes and parent not in seen, f"Invalid parent chain: {id_}")
            seen.add(parent)
            parent = nodes[parent]["parent"]
        require(model["root"] in seen, f"Disconnected node: {id_}")
        if n["status"] == "implemented":
            require(bool(n["sources"]), f"Implemented node lacks evidence: {id_}")
        for path in n["sources"] + n["tests"] + n["adrs"]:
            require(not Path(path).is_absolute() and (root / path).resolve().is_relative_to(root.resolve()),
                    f"Non-repository source: {path}")
            require((root / path).exists(), f"Missing source: {id_}: {path}")
    seen = set()
    for edge in model["edges"]:
        a, b, kind = edge["source"], edge["target"], edge["kind"]
        require(a in nodes and b in nodes and a != b, f"Invalid edge: {a} -> {b}")
        key = (a, b, kind)
        require(key not in seen, f"Duplicate edge: {key}")
        seen.add(key)
        require(kind in KINDS and edge["status"] in STATUSES and edge["label"],
                f"Invalid edge classification: {key}")
        if edge["status"] == "implemented":
            require(all(nodes[i]["status"] == "implemented" for i in (a, b)),
                    f"Implemented edge references nonimplemented component: {key}")
    view_ids = set()
    for view in model["views"]:
        require(view["id"] not in view_ids, f"Duplicate view: {view['id']}")
        view_ids.add(view["id"])
        require(view["nodes"] and len(set(view["nodes"])) == len(view["nodes"]) and
                set(view["nodes"]) <= nodes.keys(), f"Invalid view nodes: {view['id']}")
        require(set(view["kinds"]) <= KINDS, f"Invalid view kinds: {view['id']}")
    require("architecture" in view_ids, "Missing default architecture view")
    roadmap = (root / "docs/ROADMAP.md").read_text(encoding="utf-8")
    section = re.search(r"^### M2 — .*?\n(.*?)(?=^### |\Z)", roadmap, re.M | re.S)
    require(section is not None, "Unable to locate M2 roadmap")
    expected = [(title, mark.lower() == "x") for mark, title in
                re.findall(r"^- \[([ xX])\] (.+)$", section.group(1), re.M)]
    actual = [(o["title"], o["done"]) for o in model["objectives"]]
    require(expected == actual, "M2 roadmap differs from model objectives; update model.json")
    ids = {o["id"] for o in model["objectives"]}
    require(len(ids) == len(actual), "Duplicate objective ID")
    for o in model["objectives"]:
        require(o["nodes"] and set(o["nodes"]) <= nodes.keys(), f"Invalid objective nodes: {o['id']}")
        for id_ in o["nodes"]:
            require(o["id"] in nodes[id_]["milestones"], f"Missing reciprocal milestone: {id_} / {o['id']}")
        if o["done"]:
            require(all(nodes[id_]["status"] == "implemented" for id_ in o["nodes"]),
                    f"Completed objective references unfinished nodes: {o['id']}")
    for id_, n in nodes.items():
        for milestone in n["milestones"]:
            if milestone in ids:
                require(any(o["id"] == milestone and id_ in o["nodes"] for o in model["objectives"]),
                        f"Missing reciprocal objective: {id_} / {milestone}")


def render(model):
    vendor = (TOOLS / "vendor/cytoscape/cytoscape.min.js").read_bytes()
    require(hashlib.sha256(vendor).hexdigest() == VENDOR_SHA256, "Vendored Cytoscape checksum mismatch")
    # Make JSON safe inside an HTML script data block, including a literal closing tag.
    # Directory paths use GitHub tree links; file paths use blob links.
    directories = sorted({path for n in model["nodes"] for path in n["sources"] + n["tests"] + n["adrs"]
                          if (ROOT / path).is_dir()})
    payload = json.dumps({**model, "directories": directories}, ensure_ascii=False, separators=(",", ":"))
    for char in ("<", ">", "&", "\u2028", "\u2029"):
        payload = payload.replace(char, "\\u%04x" % ord(char))
    parts = {
        "@@MODEL@@": payload,
        "@@CYTOSCAPE@@": vendor.decode("utf-8"),
        "@@CSS@@": (TOOLS / "explorer.css").read_text(encoding="utf-8"),
        "@@JS@@": (TOOLS / "explorer.js").read_text(encoding="utf-8"),
    }
    template = (TOOLS / "template.html").read_text(encoding="utf-8")
    for marker in parts:
        require(template.count(marker) == 1, f"Template marker must occur once: {marker}")
    return re.sub("|".join(map(re.escape, parts)), lambda m: parts[m.group()], template).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Fail if generated HTML is stale")
    args = parser.parse_args()
    try:
        model = json.loads((DOCS / "model.json").read_text(encoding="utf-8"))
        validate(model)
        result = render(model)
        dest = DOCS / "explorer.html"
        if args.check:
            require(dest.is_file() and dest.read_bytes() == result,
                    "Explorer is stale; run python3 tools/architecture/generate.py")
            print("Architecture explorer is current.")
        else:
            dest.write_bytes(result)
            print(f"Generated {dest.relative_to(ROOT)} ({len(model['nodes'])} nodes, {len(model['edges'])} edges)")
    except (OSError, KeyError, TypeError, ValueError) as ex:
        print(f"Architecture explorer: {ex}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
