"""Unscene native requirements; SDK, CTest and packaging belong to obs-plugin-ci."""
from native_caller import stage_standard_install

MODULE = "unscene"
GRAPHICS_TESTS = True
FLAT_LINUX_LEGACY = True
SOURCE_PACKAGE = True
NOTICES = ("MINGCUTE-LICENSE.txt", "MINGCUTE-NOTICE.md")


def configure(root, work, target, version):
    layout = "legacy" if version == "32.2.0" else "modern"
    return ["-DBUILD_TESTING=ON", f"-DUNSCENE_PACKAGE_LAYOUT={layout}"]


def stage(root, installed, destination, target, version):
    return stage_standard_install(installed, destination, MODULE, target, version,
        (root / "LICENSE").read_bytes(), notices={name: (root / name).read_bytes() for name in NOTICES},
        flat_linux_legacy=FLAT_LINUX_LEGACY)
