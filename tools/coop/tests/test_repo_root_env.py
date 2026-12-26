"""checkpoint --isolated measures .scratch/landtree, whose tools/ are symlinks back to the main
tree.  Every module a checkpoint step reads the source tree through must take its root from
XB_REPO_ROOT, not from its own (symlink-resolved) __file__, or the gate silently measures the
main tree's unledgered edits instead."""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]

# module -> attribute holding the measured repo root
ROOT_ATTRS = {
    "tools.coop.run": "ROOT",
    "tools.coop.link_gate": "ROOT",
    "tools.coop.extab_gate": "ROOT",
    "tools.coop.text_order_gate": "ROOT",
    "tools.coop.vtable_slot_gate": "ROOT",
    "tools.coop.prototype_gate": "ROOT",
    "tools.coop.registry_check": "ROOT",
    "tools.coop.faithful": "ROOT",
    "tools.coop.smell_report": "ROOT",
    "tools.coop.smell_scan": "ROOT",
    "tools.coop.style_scan": "ROOT",
    "tools.coop.clean_tier": "ROOT",
    "tools.coop.def_index": "ROOT",
    "tools.coop.ptr_sites": "ROOT",
    "tools.coop.view_audit": "ROOT",
    "tools.coop.section_owners": "ROOT",
    "tools.coop.check_script_hazards": "ROOT",
    "tools.coop.detect_pointer_arithmetic": "REPO_ROOT",
}

PROBE = """
import importlib, json, sys
out = {}
for mod, attr in json.loads(sys.argv[1]).items():
    out[mod] = str(getattr(importlib.import_module(mod), attr))
print(json.dumps(out))
"""


def _probe(env_root: str | None) -> dict[str, str]:
    env = dict(os.environ)
    env.pop("XB_REPO_ROOT", None)
    if env_root is not None:
        env["XB_REPO_ROOT"] = env_root
    r = subprocess.run(
        [sys.executable, "-c", PROBE, json.dumps(ROOT_ATTRS)],
        cwd=REPO, env=env, capture_output=True, text=True, check=True,
    )
    return json.loads(r.stdout.strip().splitlines()[-1])


class RepoRootEnvTest(unittest.TestCase):
    def test_default_is_script_repo(self):
        for mod, root in _probe(None).items():
            self.assertEqual(Path(root), REPO, mod)

    def test_env_overrides_root(self):
        with tempfile.TemporaryDirectory() as td:
            want = Path(td).resolve()
            for mod, root in _probe(td).items():
                self.assertEqual(Path(root), want, mod)


if __name__ == "__main__":
    unittest.main()
