#!/usr/bin/env python3
"""Print, as a C header, the version and company macros that MSBuild takes from Directory.Build.props.

MSBuild passes MetapadVersionMacros (Directory.Build.props) to the compiler and the resource
compiler; include/consts.h checks for them. The builds that do not use MSBuild, unix/mingw-build.sh
and unix/mingw-test.sh, include this header instead:

    unix/version-macros.py > obj/mingw/version-macros.h

It evaluates only what Directory.Build.props uses: $(Name), $(Name.Replace('a', 'b')),
$([System.DateTime]::UtcNow.Year), and conditions of the form '...' == '...' or '...' != '...'.
"""
import datetime
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

PROPS = Path(__file__).resolve().parent.parent / "Directory.Build.props"
EXPRESSION = re.compile(r"\$\(((?:[^()]|\([^()]*\))*)\)")  # $(...), with one level of (...) inside
properties = {}


def evaluate(expression):
    """The value of what is between $( and )."""
    if expression == "[System.DateTime]::UtcNow.Year":
        return str(datetime.datetime.now(datetime.timezone.utc).year)
    m = re.fullmatch(r"(\w+)\.Replace\('([^']*)', '([^']*)'\)", expression)
    if m:
        return properties.get(m.group(1), "").replace(m.group(2), m.group(3))
    if re.fullmatch(r"\w+", expression):
        return properties.get(expression, "")
    sys.exit(f"{PROPS.name}: version-macros.py cannot evaluate $({expression})")


def expand(text):
    return EXPRESSION.sub(lambda m: evaluate(m.group(1)), text or "")


def holds(condition):
    if condition is None:
        return True
    m = re.fullmatch(r"\s*'([^']*)'\s*(==|!=)\s*'([^']*)'\s*", expand(condition))
    if not m:
        sys.exit(f"{PROPS.name}: version-macros.py cannot evaluate the condition {condition}")
    return (m.group(1) == m.group(3)) == (m.group(2) == "==")


for group in ET.parse(PROPS).getroot().findall("PropertyGroup"):
    if holds(group.get("Condition")):
        for element in group:
            if isinstance(element.tag, str) and holds(element.get("Condition")):
                properties[element.tag] = expand(element.text).strip()

macros = properties.get("MetapadVersionMacros")
if not macros:
    sys.exit(f"{PROPS.name} does not define MetapadVersionMacros")
lines = ["// Made by unix/version-macros.py from Directory.Build.props: do not edit."]
for definition in macros.split(";"):
    name, _, value = definition.partition("=")
    lines.append(f"#define {name} {value}")
sys.stdout.write("\n".join(lines) + "\n")
