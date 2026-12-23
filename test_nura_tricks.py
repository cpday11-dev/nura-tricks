#!/usr/bin/env python3
"""Unit tests for nura-tricks helper, manager, and catalog."""

import importlib.machinery
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent


def load_module(name: str, path: Path):
    loader = importlib.machinery.SourceFileLoader(name, str(path))
    spec = importlib.util.spec_from_loader(name, loader)
    assert spec is not None
    mod = importlib.util.module_from_spec(spec)
    loader.exec_module(mod)
    return mod


root_helper = load_module("nura_tricks_root_helper", HERE / "nura-tricks-root-helper")
ai_manager = load_module("nura_tricks_manager", HERE / "nura-tricks-manager")


class TestNuraTricks(unittest.TestCase):
    def test_catalog_structure(self):
        catalog = json.loads((HERE / "apps.json").read_text(encoding="utf-8"))
        self.assertEqual(catalog["container"]["name"], "nura-ai")
        images = catalog["container"]["images"]
        self.assertIn("quay.io/toolbx/ubuntu-toolbox:24.04", images)
        ids = [a["id"] for a in catalog["apps"]]
        self.assertEqual(ids, ["antigravity", "chatgpt", "dsh-desktop", "steam"])
        for app in catalog["apps"]:
            self.assertIn("NuraTricks", app["icon_resource"])
            self.assertIn("/usr/share/nura-tricks/", app["fallback_icon_path"])

    def test_container_mirror_preference_user_override_and_fallback(self):
        with tempfile.TemporaryDirectory() as td:
            user_m = Path(td) / "user-mirror"
            sys_m = Path(td) / "sys-mirror"
            legacy_m = Path(td) / "legacy-mirror"

            # Default when nothing exists -> tuna
            info_def = ai_manager.inspect_alpine_mirrors(user_m, sys_m, legacy_m)
            self.assertEqual(info_def["mode"], "tuna")
            self.assertTrue(ai_manager.is_host_using_tuna(info_def))

            # System default official when no user override
            sys_m.write_text("official\n", encoding="utf-8")
            info_sys = ai_manager.inspect_alpine_mirrors(user_m, sys_m, legacy_m)
            self.assertEqual(info_sys["mode"], "official")
            self.assertFalse(ai_manager.is_host_using_tuna(info_sys))

            # User writes tuna override -> overrides system marker without root
            ai_manager.write_container_mirror_mode("tuna", user_marker=user_m)
            info_user = ai_manager.inspect_alpine_mirrors(user_m, sys_m, legacy_m)
            self.assertEqual(info_user["mode"], "tuna")
            self.assertIn("mirrors.tuna.tsinghua.edu.cn/ubuntu-ports/", info_user["repositories_text"])

            # Toggle back to official
            ai_manager.write_container_mirror_mode("official", user_marker=user_m)
            info_off = ai_manager.inspect_alpine_mirrors(user_m, sys_m, legacy_m)
            self.assertEqual(info_off["mode"], "official")
            self.assertIn("ports.ubuntu.com/ubuntu-ports/", info_off["repositories_text"])

    def test_ubuntu_sources_rewrite(self):
        deb822 = "Types: deb\nURIs: http://ports.ubuntu.com/ubuntu-ports/\nSuites: noble\n"
        tuna = ai_manager.rewrite_ubuntu_sources_text(deb822, True)
        self.assertIn("https://mirrors.tuna.tsinghua.edu.cn/ubuntu-ports/", tuna)
        back = ai_manager.rewrite_ubuntu_sources_text(tuna, False)
        self.assertIn("http://ports.ubuntu.com/ubuntu-ports/", back)

    def test_pre_init_tuna_hook_eval_safe(self):
        hook = ai_manager.build_pre_init_tuna_hook()
        self.assertNotIn('"', hook)
        self.assertNotIn("'", hook)
        self.assertNotIn("\\", hook)
        self.assertIn("mirrors.tuna.tsinghua.edu.cn/ubuntu-ports", hook)

    def test_subid_allocation_non_overlapping(self):
        with tempfile.TemporaryDirectory() as td:
            subuid = Path(td) / "subuid"
            subuid.write_text("alice:100000:65536\n", encoding="utf-8")
            added = root_helper.ensure_subid_entry(subuid, "user")
            self.assertTrue(added)
            self.assertIn("user:165536:65536", subuid.read_text(encoding="utf-8"))
            self.assertFalse(root_helper.ensure_subid_entry(subuid, "user"))

    def test_version_comparison(self):
        self.assertEqual(ai_manager.compare_versions("2.42.0", "2.43.0"), -1)
        self.assertEqual(ai_manager.compare_versions("2.43.0", "2.43.0"), 0)
        self.assertEqual(ai_manager.compare_versions("2.0.29~next", "v2.0.29-next"), 0)
        self.assertEqual(ai_manager.compare_versions("0.3.0-rc.5", "0.3.0"), -1)


if __name__ == "__main__":
    unittest.main(verbosity=2)
