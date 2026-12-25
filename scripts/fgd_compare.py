#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compares the entities and keys of two FGD files, and of primext.fgd with the server code.

  scripts/fgd_compare.py                     primext.fgd with the FGD of halflife-featureful
  scripts/fgd_compare.py --code              entities in primext.fgd without code and the reverse
  scripts/fgd_compare.py --entity func_door  only this entity, "*" at the end is a wildcard
"""
import argparse
import fnmatch
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OURS = ROOT / "game_dir/primext.fgd"
THEIRS = ROOT / "external/featureful-release/game/halflife_featureful.fgd"
# strings first, a "//" or a bracket inside them has no meaning
TOKEN = re.compile(r'"[^"\n]*"?|//[^\n]*|@\w+|[\[\]():=,+]|[^\s\[\]():=,+"]+')


def read_fgd(path):
    """Returns {entity: {key: number of choices or flags}} of all classes that can be placed, with inherited keys."""
    tokens = [t for t in TOKEN.findall(path.read_text(encoding="latin-1")) if not t.startswith("//")]
    classes, order = {}, []
    i = 0
    while i < len(tokens):
        kind = tokens[i].lower()
        i += 1
        if not kind.startswith("@") or not kind.endswith("class"):
            continue
        bases = []
        while i < len(tokens) and tokens[i] != "=":
            if tokens[i].lower() == "base" and tokens[i + 1] == "(":
                i += 2
                while tokens[i] != ")":
                    if tokens[i] != ",":
                        bases.append(tokens[i].lower())
                    i += 1
            i += 1
        name = tokens[i + 1].lower()
        i += 2
        while i < len(tokens) and tokens[i] != "[":
            i += 1
        i += 1
        keys, depth, key = {}, 1, None
        while i < len(tokens) and depth:
            token = tokens[i]
            if token == "[":
                depth += 1
            elif token == "]":
                depth -= 1
            elif depth == 1 and tokens[i + 1:i + 2] == ["("] and tokens[i + 3:i + 4] == [")"]:
                key = token.lower()
                keys[key] = 0
                i += 3
            elif depth == 2 and key and tokens[i + 1:i + 2] == [":"] and tokens[i - 1] != ":":
                keys[key] += 1
                i += 1
            i += 1
        classes[name] = (kind, bases, keys)
        order.append(name)

    def collect(name, seen=()):
        result = {}
        if name in classes and name not in seen:
            for base in classes[name][1]:
                result.update(collect(base, seen + (name,)))
            result.update(classes[name][2])
        return result

    return {name: collect(name) for name in order if classes[name][0] != "@baseclass"}


def read_code():
    names = set()
    for path in (ROOT / "server").rglob("*.cpp"):
        text = re.sub(r"//[^\n]*|/\*.*?\*/", "", path.read_text(encoding="latin-1"), flags=re.S)
        names.update(m.lower() for m in re.findall(r"LINK_ENTITY_TO_CLASS\s*\(\s*(\w+)", text))
    return names


def print_list(title, names):
    print(f"\n{title}: {len(names)}")
    for name in sorted(names):
        print(f"  {name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ours", type=Path, default=OURS)
    parser.add_argument("--theirs", type=Path, default=THEIRS)
    parser.add_argument("--entity", default="*", help="name or pattern")
    parser.add_argument("--code", action="store_true", help="compare --ours with the server code")
    args = parser.parse_args()
    for path in [args.ours] if args.code else [args.ours, args.theirs]:
        if not path.is_file():
            sys.exit(f"{path} is missing" + (", run scripts/fetch_featureful_assets.sh" if path == THEIRS else ""))

    def wanted(names):
        return {n for n in names if fnmatch.fnmatchcase(n, args.entity.lower())}

    ours = read_fgd(args.ours)
    if args.code:
        code = read_code()
        print_list("in the FGD, but not in the code", wanted(set(ours) - code))
        print_list("in the code, but not in the FGD", wanted(code - set(ours)))
        return

    theirs = read_fgd(args.theirs)
    print_list(f"only in {args.theirs.name}", wanted(set(theirs) - set(ours)))
    print_list(f"only in {args.ours.name}", wanted(set(ours) - set(theirs)))
    print("\nsame entity, other keys (+ only there, ~ more choices or flags there):")
    count = 0
    for name in sorted(wanted(set(ours) & set(theirs))):
        new = [f"+{k}" for k in theirs[name] if k not in ours[name]]
        new += [f"~{k}" for k, n in theirs[name].items() if n > ours[name].get(k, n)]
        if new:
            count += 1
            print(f"  {name}: {' '.join(new)}")
    print(f"{count} entities")


if __name__ == "__main__":
    main()
