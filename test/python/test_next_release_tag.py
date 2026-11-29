#!/usr/bin/env python3
"""Version-policy tests for scripts/build/next_release_tag.py (vX.Y.Z, Z 0..9 -> Y+1)."""

from __future__ import annotations

import importlib.util
import sys
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent.parent


def load_module(rel_path: str, name: str):
    spec = importlib.util.spec_from_file_location(name, REPO_ROOT / rel_path)
    assert spec and spec.loader
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


nrt = load_module("scripts/build/next_release_tag.py", "next_release_tag")
compute_next_version = nrt.compute_next_version
_bump_patch = nrt._bump_patch


class TestNextReleaseTag(unittest.TestCase):
    def test_z_plus_one_until_nine_then_y_plus_one(self) -> None:
        self.assertEqual(compute_next_version((1, 1, 0), [], "auto"), (1, 1, 1))
        self.assertEqual(compute_next_version((1, 1, 8), [], "auto"), (1, 1, 9))
        self.assertEqual(compute_next_version((1, 1, 9), [], "auto"), (1, 2, 0))
        self.assertEqual(compute_next_version((2, 3, 9), [], "auto"), (2, 4, 0))

    def test_patch_bump_rollover_matches_auto(self) -> None:
        self.assertEqual(compute_next_version((1, 1, 9), [], "patch"), (1, 2, 0))
        self.assertEqual(compute_next_version((1, 1, 8), [], "patch"), (1, 1, 9))

    def test_no_prior_tag_starts_v1_0_0(self) -> None:
        self.assertEqual(compute_next_version(None, ["feat: x"], "auto"), (1, 0, 0))
        self.assertEqual(compute_next_version(None, [], "auto"), (1, 0, 0))

    def test_explicit_major_minor_unaffected(self) -> None:
        self.assertEqual(compute_next_version((1, 1, 9), [], "major"), (2, 0, 0))
        self.assertEqual(compute_next_version((1, 1, 9), [], "minor"), (1, 2, 0))

    def test_bump_patch_helper(self) -> None:
        self.assertEqual(_bump_patch(1, 1, 9), (1, 2, 0))
        self.assertEqual(_bump_patch(1, 1, 8), (1, 1, 9))
        self.assertEqual(_bump_patch(1, 1, 0), (1, 1, 1))


if __name__ == "__main__":
    unittest.main()
