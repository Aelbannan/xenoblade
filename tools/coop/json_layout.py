"""Rewrite a JSON file without changing its layout.

tools/coop/targets.json is committed as one compact line. A writer that indents it
turns a one-row edit into a 555,000-line diff.
"""

from __future__ import annotations

import json


def dump_like(raw: str, data) -> str:
    """Serialize *data* in the layout of *raw*: one line or indented, same final newline."""
    indent = 2 if "\n" in raw.strip() else None
    return json.dumps(data, indent=indent, ensure_ascii=False) + ("\n" if raw.endswith("\n") else "")
