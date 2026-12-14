#!/usr/bin/env python3
"""Build the editor as a program of its own with PyInstaller.

    python -m pip install pyinstaller -r tools/pc/fm_editor/requirements-build.txt
    python tools/pc/fm_editor/build_exe.py [--dist tmp/pc/fm-editor] [--version v0.1.3]

Writes <dist>/fm-editor, a program that needs no Python on the player's
machine. On Windows that is fm-editor.exe, fm-editor.pkg and
fm-editor-files/, which stay together; on macOS fm-editor.app; on Linux one file.
The build files stay under <dist>; nothing it writes
belongs in git.

Windows gets no one-file build: that is a small loader with the whole
program appended, unpacked to a temporary folder on every start, which is
what droppers look like to virus scanners (Defender flagged it as
Trojan:Win32/Wacatac.B!ml). The folder build carries version information
too, which scanners also like to see.
"""
import argparse
import json
import os
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]

# The Pillow the editor ships (images.PILLOW): its wheels are for CPython 3.10+
# on Windows, Linux and macOS arm64, and the release builds run Python 3.12
# (requirements-build.txt has their sha256).
PILLOW = "13.0.0"

# What the editor imports through Pillow, and nothing else: format detection
# (PngImagePlugin wrote the PNGs' chunks, and MpoImagePlugin is what a JPEG is
# opened as) and the five formats images.read takes. PyInstaller's own
# hooks/hook-PIL.Image.py would bring every plugin in (AVIF's 7 MB module,
# TIFF, JPEG 2000...), so it is replaced (pillow_hook below).
PILLOW_PLUGINS = ("PngImagePlugin", "JpegImagePlugin", "MpoImagePlugin", "BmpImagePlugin",
                  "WebPImagePlugin", "GifImagePlugin")
# Modules the plugins import by name that PyInstaller's analysis cannot see
# (an import inside a function, or of a name only): a GIF needs these, and
# without them Pillow opens it as "cannot identify image file".
PILLOW_MODULES = ("GimpGradientFile", "GimpPaletteFile", "PaletteFile", "ImageChops", "ImageMath",
                  "ImageOps", "ImagePalette", "ImageSequence")
# What Pillow's modules carry that the editor never uses: the Tk bindings
# (ImageTk), the Qt ones and the little CMS (each imported inside a function,
# so leaving them out is safe). Nothing a kept plugin imports may be here:
# GifImagePlugin imports ImageMath at its top, so it stays in.
PILLOW_EXCLUDES = ("PIL.ImageTk", "PIL.ImageQt", "PIL.ImageCms")


def pillow_hook(work: Path) -> Path:
    """A hook folder of our own, put first in --additional-hooks-dir: it
    replaces PyInstaller's PIL hooks with one that keeps the editor's formats
    only."""
    hooks = work / "hooks"
    hooks.mkdir(parents=True, exist_ok=True)
    plugins = repr(list(PILLOW_PLUGINS))
    modules = repr(list(PILLOW_MODULES))
    text = f"""# Written by build_exe.py (the FM Editor's Pillow).
from PyInstaller.utils.hooks import collect_submodules

hiddenimports = collect_submodules('PIL', lambda name: name.split('.')[-1] in {plugins})
hiddenimports += ['PIL.' + name for name in {modules}]
excludedimports = ['tkinter', 'PyQt5', 'PySide2', 'PyQt6', 'PySide6', 'IPython']
"""
    for name in ("hook-PIL.py", "hook-PIL.Image.py"):
        (hooks / name).write_text(text, encoding="utf-8", newline="\n")
    return hooks


EDITOR_FORMATS = ("PNG", "JPEG", "BMP", "WebP", "GIF")     # images.py's, what PILLOW_PLUGINS reads


def pillow_check():
    """None when the installed Pillow is PILLOW and the formats the editor
    packs (PILLOW_PLUGINS) decode, else what is wrong. The build's hook keeps
    only those plugins, so a plugin missing here would be missing in the
    editor."""
    import importlib.metadata
    import io
    try:
        version = importlib.metadata.version("pillow")
    except importlib.metadata.PackageNotFoundError:
        return "Pillow is not installed: python -m pip install pillow"
    if version != PILLOW:
        return f"Pillow {version} is installed, not {PILLOW}"
    from PIL import Image
    for plugin in PILLOW_PLUGINS:        # imported as the frozen editor imports them
        __import__(f"PIL.{plugin}")
    for fmt, mode, color in (("PNG", "RGBA", (1, 2, 3, 4)), ("JPEG", "RGB", (5, 6, 7)),
                            ("BMP", "RGB", (8, 9, 10)), ("WEBP", "RGBA", (11, 12, 13, 14)),
                            ("GIF", "P", 0)):
        data = io.BytesIO()
        Image.new(mode, (2, 2), color).save(data, fmt)
        data.seek(0)
        with Image.open(data) as picture:
            picture.load()
            picture.convert("RGBA")
    return None


def write_notices(dist: Path) -> Path:
    """fm-editor-THIRD_PARTY_NOTICES.txt for the release archive: ours, then the
    LICENSE the installed Pillow carries, which has its libraries' too."""
    import importlib.metadata
    text = (HERE / "THIRD_PARTY_NOTICES.txt").read_text(encoding="utf-8")
    try:
        package = importlib.metadata.distribution("pillow")
        licence = next(file for file in package.files or () if file.name == "LICENSE").read_text(encoding="utf-8")
        text += f"\n\nPillow {package.version}, with the libraries in its package\n{'-' * 50}\n\n{licence}"
    except (importlib.metadata.PackageNotFoundError, StopIteration):
        pass     # an editor built without Pillow reads PNG only and carries none of it
    out = dist / "fm-editor-THIRD_PARTY_NOTICES.txt"
    out.write_text(text, encoding="utf-8")
    return out


def version_info(label: str) -> str:
    """A PyInstaller version file for fm-editor.exe."""
    match = re.match(r"v(\d+)\.(\d+)\.(\d+)", label)
    numbers = tuple(int(n) for n in match.groups()) + (0,) if match else (0, 0, 0, 0)
    text = label or "development build"
    strings = {"CompanyName": "Yu-Gi-Oh! Forbidden Memories Recompiled",
               "FileDescription": "FM Editor (Yu-Gi-Oh! Forbidden Memories Recompiled mod editor)",
               "FileVersion": text, "InternalName": "fm-editor", "OriginalFilename": "fm-editor.exe",
               "ProductName": "Yu-Gi-Oh! Forbidden Memories Recompiled", "ProductVersion": text,
               "Comments": "https://github.com/Unchiga/Yu-Gi-Oh-Forbidden-Memories-Recompiled"}
    entries = ",\n".join(f"          StringStruct({key!r}, {value!r})" for key, value in strings.items())
    return f"""VSVersionInfo(
  ffi=FixedFileInfo(filevers={numbers}, prodvers={numbers}, mask=0x3f, flags=0x0, OS=0x40004,
                    fileType=0x1, subtype=0x0, date=(0, 0)),
  kids=[
    StringFileInfo([StringTable('040904B0', [
{entries}])]),
    VarFileInfo([VarStruct('Translation', [0x0409, 1200])])
  ]
)
"""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--dist", type=Path, default=ROOT / "tmp" / "pc" / "fm-editor")
    parser.add_argument("--console", action="store_true", help="keep a console window (for the command line)")
    parser.add_argument("--version", default="", help="the release, vX.Y.Z[-PRE], for the version information")
    parser.add_argument("--commit", default=os.environ.get("GITHUB_SHA"), help="source commit (default: Git checkout)")
    parser.add_argument("--pillow-check", action="store_true",
                        help="check that the installed Pillow reads the editor's formats, as the build will pack it")
    arguments = parser.parse_args()
    if arguments.pillow_check:
        problem = pillow_check()
        if problem:
            print(problem)
            return 1
        print(f"Pillow {PILLOW} reads {', '.join(EDITOR_FORMATS)}")
        return 0
    dist = arguments.dist.resolve()
    work = dist / "build"
    work.mkdir(parents=True, exist_ok=True)
    sys.path.insert(0, str(HERE.parent))
    from fm_editor.build_info import source_info
    identity = work / "build-info.json"
    identity.write_text(json.dumps(source_info(arguments.version, arguments.commit)), encoding="utf-8")
    build = ["--noconfirm", "--clean", "--distpath", str(dist), "--workpath", str(work)]
    hooks = pillow_hook(work)
    program = ["--name", "fm-editor", "--specpath", str(work), "--paths", str(HERE.parent),
               "--hidden-import", "text_listing", "--collect-submodules", "fm_editor",
               "--additional-hooks-dir", str(hooks),
               *[word for name in PILLOW_EXCLUDES for word in ("--exclude-module", name)],
               "--add-data", f"{identity}{os.pathsep}fm_editor"]
    if sys.platform == "win32":
        version_file = work / "version.txt"
        version_file.write_text(version_info(arguments.version), encoding="utf-8")
        program += ["--onedir", "--contents-directory", "fm-editor-files", "--version-file", str(version_file)]
    elif sys.platform == "darwin":
        program += ["--onedir", "--target-arch", "arm64",
                    "--osx-bundle-identifier", "org.yfm-redecomp.fm-editor"]
    else:
        program.append("--onefile")
    if not arguments.console:
        program.append("--windowed")
    program.append(str(HERE / "__main__.py"))
    # The spec's collect_submodules imports fm_editor before --paths is in
    # effect; without this it finds nothing and the pages the UI tab loads
    # by name (ui_title, ui_duel, ui_board) are left out of the program.
    env = dict(os.environ)
    env["PYTHONPATH"] = os.pathsep.join(filter(None, [str(HERE.parent), env.get("PYTHONPATH")]))
    makespec = [sys.executable, "-m", "PyInstaller.utils.cliutils.makespec", *program]
    print(" ".join(makespec))
    if subprocess.run(makespec, cwd=str(ROOT), env=env).returncode != 0:
        return 1
    spec = work / "fm-editor.spec"
    text = spec.read_text()
    if sys.platform.startswith("linux"):
        # Tk draws text through fontconfig. The build machine's is older
        # than the player's and chokes on its config files; every desktop
        # has fontconfig and FreeType, so the player's are used.
        assert "\npyz = " in text, "unexpected PyInstaller spec"
        text = text.replace("\npyz = ", "\na.binaries = [b for b in a.binaries\n"
                            "              if not b[0].startswith(('libfontconfig', 'libfreetype'))]\npyz = ", 1)
    if sys.platform == "win32":
        # The Python archive as fm-editor.pkg beside the .exe: a folder
        # build still appends it to the loader by default.
        assert "    exclude_binaries=True,\n" in text, "unexpected PyInstaller spec"
        text = text.replace("    exclude_binaries=True,\n", "    exclude_binaries=True,\n    append_pkg=False,\n", 1)
    spec.write_text(text)
    command = [sys.executable, "-m", "PyInstaller", *build, str(spec)]
    print(" ".join(command))
    result = subprocess.run(command, cwd=str(ROOT), env=env)
    if result.returncode == 0:
        if sys.platform == "win32":
            built = dist / "fm-editor" / "fm-editor.exe"
        elif sys.platform == "darwin" and not arguments.console:
            built = dist / "fm-editor.app"
        else:
            built = dist / "fm-editor"
        print(f"built {built}; {write_notices(dist).name}")
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
