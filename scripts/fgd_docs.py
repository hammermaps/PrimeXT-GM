#!/usr/bin/env python3
"""Writes a documentation page for every FGD entity that has none written by hand.

Pages made here carry MARKER and are rewritten on every run, all others are never
touched. Run after changing game_dir/primext.fgd:  python3 scripts/fgd_docs.py
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
FGD = ROOT / "game_dir" / "primext.fgd"
PAGES = ROOT / "documentation" / "docs" / "eng" / "entities"
MARKER = "<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->"
TOKEN = re.compile(r'//[^\n]*|"([^"]*)"|([@=:\[\]()+,])|([^\s@=:\[\]()+,"]+)')


def tokenize(text):
    for match in TOKEN.finditer(text):
        string, punct, word = match.groups()
        if string is not None:
            yield ("s", string)
        elif punct:
            yield ("p", punct)
        elif word:
            yield ("w", word)


class Parser:
    def __init__(self, text):
        self.tokens = list(tokenize(text))
        self.pos = 0

    def peek(self):
        return self.tokens[self.pos] if self.pos < len(self.tokens) else (None, None)

    def take(self):
        token = self.peek()
        self.pos += 1
        return token

    def accept(self, punct):
        if self.peek() == ("p", punct):
            self.pos += 1
            return True
        return False

    def expect(self, punct):
        if not self.accept(punct):
            raise ValueError(f"'{punct}' expected, got {self.peek()[1]!r}, token {self.pos}")

    def text(self):
        """A string or a word, strings may be joined with +."""
        kind, value = self.peek()
        if kind not in ("s", "w"):
            return ""
        self.take()
        while kind == "s" and self.accept("+"):
            value += self.take()[1]
        return value

    def fields(self):
        """The values separated by colons."""
        values = []
        while self.accept(":"):
            values.append(self.text())
        return values

    def classes(self):
        while self.pos < len(self.tokens):
            if not self.accept("@"):
                self.take()
                continue
            kind = self.take()[1]
            if not kind.endswith("Class"):
                continue
            bases = []
            while not self.accept("="):
                word = self.take()[1]
                if self.accept("("):
                    args = []
                    while not self.accept(")"):
                        value = self.take()[1]
                        if value != ",":
                            args.append(value)
                    if word == "base":
                        bases += args
            name = self.take()[1]
            fields = self.fields()
            yield {"kind": kind, "name": name, "bases": bases,
                   "description": fields[0] if fields else "", "keys": self.body()}

    def body(self):
        keys = []
        self.expect("[")
        while not self.accept("]"):
            key = {"name": self.take()[1], "choices": []}
            self.expect("(")
            key["type"] = self.take()[1]
            self.expect(")")
            if self.peek()[0] == "w" and self.peek()[1] in ("readonly", "report"):
                self.take()
            fields = self.fields()
            key["label"], key["default"], key["help"] = (fields + ["", "", ""])[:3]
            if self.accept("="):
                self.expect("[")
                while not self.accept("]"):
                    value = self.text()
                    key["choices"].append((value, self.fields()))
            keys.append(key)
        return keys


def escape(text):
    for char, entity in (("&", "&amp;"), ("<", "&lt;"), (">", "&gt;"), ("{", "&#123;"), ("}", "&#125;"), ("|", "&#124;")):
        text = text.replace(char, entity)
    return text.replace("\\n", " ").replace("\n", " ").strip()


def key_sections(entity):
    lines = []
    keys = [k for k in entity["keys"] if k["type"].lower() != "flags"]
    flags = [c for k in entity["keys"] if k["type"].lower() == "flags" for c in k["choices"]]
    if keys:
        lines += ["## Keys", "", "| Key | Type | Meaning | Default |", "| --- | --- | --- | --- |"]
        for key in keys:
            meaning = escape(key["label"])
            if key["help"]:
                meaning += ". " + escape(key["help"])
            if key["choices"]:
                meaning += ": " + ", ".join(
                    f"{escape(value)} = {escape(fields[0] if fields else '')}" for value, fields in key["choices"])
            lines.append(f"| `{key['name']}` | {escape(key['type'])} | {meaning} | {escape(key['default'])} |")
        lines.append("")
    if flags:
        lines += ["## Spawnflags", "", "| Flag | Meaning |", "| --- | --- |"]
        lines += [f"| {escape(value)} | {escape(fields[0] if fields else '')} |" for value, fields in flags]
        lines.append("")
    return lines


def main():
    classes = list(Parser(FGD.read_text(encoding="latin-1")).classes())
    bases = {c["name"]: c for c in classes if c["kind"] == "BaseClass"}
    entities = [c for c in classes if c["kind"] != "BaseClass"]

    def all_bases(entity, found):
        for name in entity["bases"]:
            if name in bases and name not in found:
                found.append(name)
                all_bases(bases[name], found)
        return found

    def generated(path):
        return not path.exists() or MARKER in path.read_text(encoding="utf-8")

    written = 0
    wanted = set()
    for entity in entities:
        path = PAGES / f"{entity['name']}.md"
        wanted.add(path.name)
        if not generated(path):
            continue
        kind = "brush entity" if entity["kind"] == "SolidClass" else "point entity"
        lines = [MARKER, "", f"# {entity['name']}", ""]
        if entity["description"]:
            lines += [escape(entity["description"]) + f" (a {kind}).", ""]
        else:
            lines += [f"A {kind}.", ""]
        lines += key_sections(entity)
        common = all_bases(entity, [])
        if common:
            links = ", ".join(f"[{name}](common_keys.md#{name.lower()})" for name in common)
            lines += ["## Common keys", "", f"It also has the keys of {links}.", ""]
        path.write_text("\n".join(lines), encoding="utf-8")
        written += 1

    path = PAGES / "common_keys.md"
    wanted.add(path.name)
    if generated(path):
        lines = [MARKER, "", "# Common keys", "", "Keys that many entities share, by the FGD base class.", ""]
        for name, base in sorted(bases.items(), key=lambda item: item[0].lower()):
            sections = key_sections(base)
            lines += [f"## {name}", ""]
            lines += [line.replace("## ", "### ") if line.startswith("## ") else line for line in sections]
            if base["bases"]:
                lines += ["Includes " + ", ".join(f"[{b}](#{b.lower()})" for b in base["bases"]) + ".", ""]
        path.write_text("\n".join(lines), encoding="utf-8")

    # pages of entities that left the FGD
    for path in PAGES.glob("*.md"):
        if path.name not in wanted and MARKER in path.read_text(encoding="utf-8"):
            path.unlink()

    print(f"{len(entities)} entities, {written} pages generated, {len(entities) - written} written by hand")
    return 0


if __name__ == "__main__":
    sys.exit(main())
