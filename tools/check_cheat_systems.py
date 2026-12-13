"""Verify the public cheat registry against its C consumers without a game installation."""
from __future__ import annotations

import csv
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PANEL = ROOT / "features/cheat_panel"
TYPE_SET = set("ExtSwitch ExtRate ExtPercent ExtPower ExtNoValue ExtYears ExtCash ExtDays ExtMinutes ExtDegrees ExtCount ExtTempo".split())


def load(name):
    return (PANEL / name).read_text(encoding="utf-8")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def check():
    actions = {}
    categories = re.findall(r'^    .U"([^"]+)", U"([^"]+)"', load("catalog.inc"), re.M)
    require(len(categories) == len(set(categories)) == 23, "expected 23 unique systems")
    consumers = ("extended.inc", "services.c", "expansion_catalog.inc")
    for filename in consumers:
        require('#include "systems.inc"' in load(filename), f"{filename} no longer uses the shared registry")
    implementation = load("services.c")
    last = 0
    for n, raw in enumerate(load("systems.inc").splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith(("/*", "*")):
            continue
        kind, _, body = raw.partition("(")
        require(raw.endswith(")") and kind in ("SYSTEM", "OPTION"), f"syntax at {n}")
        fields = next(csv.reader([body[:-1]], skipinitialspace=True, strict=True))
        code = int(fields[0])
        en, zh = fields[-2:]
        require(en.strip() and zh.strip() and en.isascii() and not zh.isascii(), f"translation at {n}")
        require(len(en) <= 34 and len(zh) <= 16, f"label too long at {n}")
        if kind == "SYSTEM":
            _, dispatch, flags, count, _, _ = fields
            require(code not in actions, f"duplicate ID {code}")
            require("int32_t " + dispatch + "(" in implementation, f"missing dispatch {code}")
            require(1 <= int(count) <= 8, f"bitset/draft overflow {code}")
            actions[code] = dict(dispatch=dispatch, flags=flags, count=int(count), en=en, zh=zh, options=[])
            last = code
        else:
            _, index, category, control, once, _, _ = fields
            require(code == last and code in actions, f"unbound field at {n}")
            opts = actions[code]["options"]
            require(int(index)==len(opts), f"field order at {n}")
            require(0 <= int(category) < len(categories), f"category at {n}")
            require(control in TYPE_SET and once in ("0", "CatalogOnce"), f"bad input at {n}")
            require(once=="CatalogOnce" or "ExtRestorable" in actions[code]["flags"], f"missing cancel at {n}")
            opts.append((int(category), control, once, en, zh))
    expected = set(range(58, 152))
    require(set(actions) == expected, f"scope differs at {sorted(expected ^ set(actions))}")
    for code, action in actions.items():
        require(action["count"] == len(action["options"]), f"wrong count {code}")
    grouped = set()
    groups = re.findall(r'(\d+),\s*(Group\w+),\s*\{(.*)\}', load("grouped_ui.inc"))
    require(len(groups) > 0, "no groups parsed")
    for size, style, items in groups:
        members = re.findall(r'\{(\d+),\s*(\d+)\}', items)
        require(1 <= len(members) == int(size) <= 5, f"bad group {items}")
        for pair in members:
            require(pair not in grouped, f"duplicate group field {pair}")
            grouped.add(pair)
            code, idx = map(int, pair)
            if code < 58:
                continue
            option = actions[code]["options"][idx]
            require(option[2] == "0", f"one-shot in persistent group {pair}")
            require(option[1] == ("ExtSwitch" if style=="GroupChecks" else "ExtPercent" if code==134 else "ExtRate"), f"wrong editor {pair}")
    return categories, actions, len(groups)


if __name__ == "__main__":
    categories, actions, groups = check()
    counts=Counter(opt[2] for a in actions.values() for opt in a["options"])
    print(f"PASS {len(categories)} categories, {len(actions)} actions, {sum(counts.values())} new fields, {counts['CatalogOnce']} one-shot fields, {groups} groups including legacy")
