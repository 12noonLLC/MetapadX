#!/usr/bin/env python3
"""Regenerate english-template.lng, the file translators start from, from strings.c.

A language plugin (.lng) is a text file of lines "ID<tab>text". Each line replaces the
built-in string with that ID (see LoadLng and GetString in strings.c). The template
lists every string a plugin may replace, in English, so it must follow the string
table. After changing a string that users see, run:

    devtools/lng-template.py            # rewrite english-template.lng
    devtools/lng-template.py --check    # only verify (exit 1 if out of date)

Left out: the strings a plugin cannot replace (NONLOCALIZED_BASE to NONLOCALIZED_END in
resource.h: setting names, the About box), empty entries, and a menu item's shortcut
(the text after its tab), which always comes from the built-in string.

A backtick in a plugin's text is skipped when the plugin is read. The template puts one
where a text begins or ends with a space, so that the space is kept and can be seen.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "strings.c"
OUT = ROOT / "english-template.lng"

COMMENT_ID = re.compile(r"^/\*[^0-9\n]*?(\d+)\s+\S+.*?\*/")
TOKEN = re.compile(r'"((?:[^"\\\n]|\\.)*)"|([A-Za-z_]\w*)')


def defines(path, pattern):
    """The #define lines of a header whose name matches pattern, as {name: rest of line}."""
    found = {}
    for line in path.read_text(encoding="latin-1").splitlines():
        # The value ends at a // comment, but not at a // inside a string ("https://...").
        m = re.match(r'#define\s+(%s)\s+((?:"(?:[^"\\]|\\.)*"|[^"/]|/(?!/))*)' % pattern, line)
        if m and m.group(1) not in found:  # the first definition: the Unicode build's
            found[m.group(1)] = m.group(2)
    return found


MACROS = defines(ROOT / "include" / "consts.h", r"VI_\w+")
# Directory.Build.props defines the version and company macros for the compiler (consts.h checks for
# them). Only strings the template leaves out (the About box) may use them, so a stand-in will do.
BUILD_MACRO = "\x01"
for name in re.findall(r"defined\((VI_\w+)\)", (ROOT / "include" / "consts.h").read_text(encoding="latin-1")):
    MACROS.setdefault(name, f'"{BUILD_MACRO}{name}"')
RANGE = defines(ROOT / "include" / "resource.h", r"NONLOCALIZED_\w+|IDC_BASE")
NONLOCALIZED = range(int(RANGE["NONLOCALIZED_BASE"]), int(RANGE["NONLOCALIZED_END"]) + 1)
IDC_BASE = int(RANGE["IDC_BASE"])  # from here on, GetString keeps the built-in text after a tab


def literal(code):
    """The text of a C expression of string literals and VI_ macros, escapes left as written."""
    out = []
    for text, name in TOKEN.findall(code):
        if name:
            if name not in MACROS:
                sys.exit(f"strings.c uses {name}, which include/consts.h does not define")
            out.append(literal(MACROS[name]))
        else:
            out.append(text)
    return "".join(out)


def entries(lines, unicode):
    """The entries of the Unicode or the ANSI build, in order, as [id, text]."""
    found = [[0, ""]]  # the empty entry before the first "\0"
    active = []
    for line in lines:
        if line.startswith("#ifdef UNICODE"):
            active.append(unicode)
        elif line.startswith("#ifndef UNICODE"):
            active.append(not unicode)
        elif line.startswith("#else"):
            active[-1] = not active[-1]
        elif line.startswith("#endif"):
            active.pop()
        elif all(active):
            m = COMMENT_ID.match(line)
            texts = literal(COMMENT_ID.sub("", line)).split("\\0")[1:]
            if m:
                found.append([int(m.group(1)), "\\0".join(texts)])
            else:  # placeholders: empty entries that take the next IDs
                for _ in texts:
                    found.append([found[-1][0] + 1, ""])
    return found


text = SRC.read_text(encoding="latin-1")
start = text.index('static const CHAR strings[] = ""')
end = text.index('\n"";', start)
source = text[start:end].split("\n")[1:]
table = entries(source, unicode=True)
# A string only the ANSI build has is an empty entry in the Unicode build: list its text too.
for entry, ansi in zip(table, entries(source, unicode=False)):
    if entry[0] != ansi[0]:
        sys.exit("the UNICODE and ANSI branches of the string table yield different IDs")
    entry[1] = entry[1] or ansi[1]

lines = [
    f"#Sample translation file for {literal('VI_NAME')}.",
    "#Please take care not to modify or reorder the ID numbers to the left of the texts.",
    "#Deleting unwanted lines is OK.",
    f"1\t\t{literal('VI_VERSYNC')}",
    "2\t\tEnglish (Plugin Template)",
    "3\t\t1",
    "4\t\t(Translator Name)",
    "5\t\t(Translator Contact Info)",
]
for i, (num, value) in enumerate(table):
    # A one-character entry below a space stands for the entry that many places after it.
    m = re.fullmatch(r"\\([1-7])", value)
    if m:
        value = table[i + int(m.group(1))][1]
    if num >= IDC_BASE:
        value = value.split("\\t")[0]
    if num <= 5 or num in NONLOCALIZED or not value:
        continue
    if BUILD_MACRO in value:
        sys.exit(f"string {num} uses a macro that Directory.Build.props defines: a plugin cannot replace it")
    if value.startswith(" "):
        value = "`" + value
    if value.endswith(" "):
        value += "`"
    lines.append(f"{num}{chr(9) * (2 if num < 1000 else 1)}{value}")

new = ("\r\n".join(lines) + "\r\n").encode("latin-1")
if OUT.exists() and OUT.read_bytes() == new:
    print(f"english-template.lng is up to date ({len(lines) - 3} strings)")
    sys.exit(0)
if "--check" in sys.argv:
    sys.exit("english-template.lng is out of date: run devtools/lng-template.py")
OUT.write_bytes(new)
print(f"english-template.lng rewritten ({len(lines) - 3} strings)")
