#!/usr/bin/env python3
"""Regenerate the `stringsidx` array in strings.c from the string table.

strings.c keeps the built-in strings in one concatenated CHAR array. Each entry
starts with "\\0" and most lines carry their resource ID in a comment:

    /*		500		STR_METAPAD						*/	"\\0" VI_NAME

A line without a comment is a placeholder: each "\\0" in it is an empty entry that
takes the next ID after the entry before it (for retired or build-specific strings).

`stringsidx` lists the entries' IDs in order, delta-encoded for size (see ExpandDifMap
in encoding.c): the first value is the first ID (0, the empty entry before the first
"\\0"), and each later value is `id[i] - id[i-1] - 1`. The table and the index must
stay in step. After adding, removing or renumbering a string, run:

    devtools/strings-index.py            # rewrite stringsidx in strings.c
    devtools/strings-index.py --check    # only verify (exit 1 if out of date)

Both branches of an `#ifdef UNICODE ... #else ... #endif` block in the table must
yield the same IDs, since one index serves both.

strings.c keeps its line endings: CRLF in a Windows checkout (Git's core.autocrlf), LF otherwise.
"""
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "strings.c"
COMMENT_ID = re.compile(r"^/\*[^0-9\n]*?(\d+)\s+\S+.*?\*/")
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def entry_ids(lines, unicode):
    ids = [0]  # the empty entry before the first "\0"
    active = []
    for n, line in enumerate(lines, 1):
        if line.startswith("#ifdef UNICODE"):
            active.append(unicode)
        elif line.startswith("#ifndef UNICODE"):
            active.append(not unicode)
        elif line.startswith("#else"):
            active[-1] = not active[-1]
        elif line.startswith("#endif"):
            active.pop()
        elif line.startswith("#"):
            sys.exit(f"strings.c table line {n}: unsupported directive: {line}")
        elif all(active):
            code = COMMENT_ID.sub("", line)
            entries = sum(lit.count("\\0") for lit in LITERAL.findall(code))
            m = COMMENT_ID.match(line)
            if m:
                if entries != 1:
                    sys.exit(f"strings.c table line {n}: expected one entry, found {entries}")
                ids.append(int(m.group(1)))
            else:
                last = ids[-1]
                ids.extend(range(last + 1, last + 1 + entries))
    return ids


raw = SRC.read_bytes().decode("latin-1")
eol = "\r\n" if "\r\n" in raw else "\n"
text = raw.replace("\r\n", "\n")
start = text.index('static const CHAR strings[] = ""')
end = text.index('\n"";', start)
table = text[start:end].split("\n")[1:]

ids = entry_ids(table, unicode=True)
if entry_ids(table, unicode=False) != ids:
    sys.exit("the UNICODE and ANSI branches of the string table yield different IDs")
bad = [(a, b) for a, b in zip(ids, ids[1:]) if b <= a]
if bad:
    sys.exit(f"string IDs must be strictly increasing; out of order: {bad[:5]}")

deltas = [ids[0]] + [b - a - 1 for a, b in zip(ids, ids[1:])]
line = "static WORD stringsidx[] = {" + ",".join(map(str, deltas)) + "};"

pat = re.compile(r"^static WORD stringsidx\[\] = \{[^}]*\};$", re.M)
current = pat.search(text)
if not current:
    sys.exit("stringsidx not found")

if current.group(0) == line:
    print(f"stringsidx is up to date ({len(ids)} entries)")
    sys.exit(0)
if "--check" in sys.argv:
    sys.exit(f"stringsidx is out of date ({len(ids)} entries): run devtools/strings-index.py")
SRC.write_bytes(pat.sub(lambda _: line, text, count=1).replace("\n", eol).encode("latin-1"))
print(f"stringsidx rewritten ({len(ids)} entries)")
