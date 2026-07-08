#!/usr/bin/env python3

import json
import shlex
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "compile_commands.json"
OUTPUT = ROOT / ".vscode" / "compile_commands.json"

REMOVE_FLAGS = {
    "-mlongcalls",
    "-fstrict-volatile-bitfields",
    "-fno-tree-switch-conversion",
}


def sanitize_command(command: str) -> str:
    parts = shlex.split(command)
    if not parts:
        return command

    sanitized = ["clang++", "-include", str((ROOT / "tools" / "editor_compat.inc").resolve())]
    for part in parts[1:]:
        if part in REMOVE_FLAGS:
            continue
        sanitized.append(part)

    return shlex.join(sanitized)


def main() -> int:
    data = json.loads(SOURCE.read_text())
    for entry in data:
        entry["command"] = sanitize_command(entry["command"])

    OUTPUT.write_text(json.dumps(data, indent=2) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
