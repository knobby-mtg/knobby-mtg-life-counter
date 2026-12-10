#!/usr/bin/env python3

import argparse
import re
import subprocess
from pathlib import Path


def read_makefile_variable(makefile: Path, name: str) -> str:
    pattern = re.compile(rf"^\s*{re.escape(name)}\s*[:?+]?=\s*(.+?)\s*$", re.MULTILINE)
    match = pattern.search(makefile.read_text(encoding="utf-8"))
    if not match:
        raise ValueError(f"Missing {name} in {makefile}")
    return match.group(1)


def package_version(value: str) -> str:
    if "@" in value:
        return value.rsplit("@", 1)[1]
    return value


def git_version(repo: Path) -> str:
    result = subprocess.run(
        ["git", "-C", str(repo), "describe", "--tags", "--always", "--dirty"],
        check=True,
        capture_output=True,
        text=True,
    )
    return result.stdout.strip()


def c_string(value: str) -> str:
    return value.replace("\\", "\\\\").replace('"', '\\"')


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--makefile", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()

    makefile = Path(args.makefile).resolve()
    output = Path(args.output).resolve()
    repo = makefile.parent

    values = {
        "KNOBBY_APP_VERSION": git_version(repo),
        "KNOBBY_ESP32_CORE_VERSION": package_version(read_makefile_variable(makefile, "ESP32_CORE")),
        "KNOBBY_LVGL_VERSION": package_version(read_makefile_variable(makefile, "LVGL_LIB")),
        "KNOBBY_DISPLAY_PANEL_VERSION": package_version(read_makefile_variable(makefile, "DISPLAY_LIB")),
        "KNOBBY_IO_EXPANDER_VERSION": package_version(read_makefile_variable(makefile, "IO_EXP_LIB")),
        "KNOBBY_ESP_LIB_UTILS_VERSION": package_version(read_makefile_variable(makefile, "UTILS_LIB")),
    }

    output.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "#pragma once",
        "",
    ]
    lines.extend(f'#define {name} "{c_string(value)}"' for name, value in values.items())
    output.write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
