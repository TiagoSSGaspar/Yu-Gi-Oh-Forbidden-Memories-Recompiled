"""Reading a picture someone imports: PNG always, and JPEG, BMP, WebP and
GIF when the Pillow package is there.

Every place the editor imports a picture (card art, the map's screenshot,
sprites and textures, the pack's cover, a duelist's face and busts, a
Guardian Star's icon, the tower's scenes, and the UI pages' title, menu,
duel, frames and board pictures) reads its file through `read` here and
gets the same `pngio.Image`; what the mod stores is always a PNG, written
by the editor, since the port reads PNGs only (libpng, art.c). PNG goes
through `pngio`, as before, with or without Pillow: Pillow is optional and
only ever decodes the other formats.

The mod's own files are read with `pngio.read`, never through here: a
JPEG in a mod folder is the error the game would give.

The packaged editor ships Pillow (PILLOW, the version
tools/pc/fm_editor/build_exe.py pins and .github/workflows/pc-release.yml
installs), so its dialogs offer every format. Run from the source, it is
optional: `python -m pip install pillow` adds the other formats, and
without it choosing one gives a message naming Pillow. Pillow's and its
libraries' licences ship with the editor's archives
(tools/pc/fm_editor/THIRD_PARTY_NOTICES.txt).
"""
from __future__ import annotations

import io
import warnings
from pathlib import Path

from . import pngio
from .pngio import Image

# The formats Pillow decodes for the editor, by Pillow's name for them, and
# the extensions the file dialogs offer for them. MPO is what it calls a .jpg
# with more pictures after the first (a phone's, with its depth or HDR map).
FORMATS = {"JPEG": "JPG", "MPO": "JPG", "BMP": "BMP", "WEBP": "WebP", "GIF": "GIF"}
PILLOW_EXTENSIONS = (".jpg", ".jpeg", ".bmp", ".webp", ".gif")
MOST_PIXELS = 64_000_000        # pngio's limit: a decompression bomb stops here
PILLOW = "13.0.0"
# One 2x2 picture of each format the editor reads, base64: made by Pillow
# (PNG is pngio's too). The shipped editor's self-check decodes them
# (fm-editor pictures, test_editor_package.py), so a plugin left out of the
# package fails there.
SAMPLES = {
    "PNG": "iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAYAAABytg0kAAAAFUlEQVR4nGNkZGJmYWBgYGACESAM"
           "AADMAA51g/xXAAAAAElFTkSuQmCC",
    "JPEG": "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAgGBgcGBQgHBwcJCQgKDBQNDAsLDBkSEw8UHRofHh0a"
            "HBwgJC4nICIsIxwcKDcpLDAxNDQ0Hyc5PTgyPC4zNDL/2wBDAQkJCQwLDBgNDRgyIRwhMjIyMjIy"
            "MjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjL/wAARCAACAAIDASIA"
            "AhEBAxEB/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQA"
            "AAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3"
            "ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWm"
            "p6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/8QAHwEA"
            "AwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREAAgECBAQDBAcFBAQAAQJ3AAECAxEEBSEx"
            "BhJBUQdhcRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5OkNERUZHSElK"
            "U1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0tba3"
            "uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwDwWiii"
            "mI//2Q==",
    "BMP": "Qk1GAAAAAAAAADYAAAAoAAAAAgAAAAIAAAABABgAAAAAABAAAADEDgAAxA4AAAAAAAAAAAAACgkI"
           "CgkIAAAKCQgKCQgAAA==",
    "WebP": "UklGRkYAAABXRUJQVlA4WAoAAAAQAAAAAQAAAQAAQUxQSAUAAAAADg4ODgBWUDggGgAAADABAJ0B"
            "KgIAAgABQCYlpAADcAD+/K5L3jgA",
    "GIF": "R0lGODdhAgACAIEAAAAAAMgeKAAAAAAAACwAAAAAAgACAAAIBwABBAgAICAAOw==",
}               # what the release packages: wheels for CPython 3.10+ on Windows, Linux and
                               # macOS arm64 (build_exe.py's pin, the workflow's install)


class ImageFileError(pngio.PngError):
    """A picture that cannot be read (a PngError, so every importer's
    handler takes it)."""


def pillow():
    """Pillow's Image and ImageOps modules, or None when it is not
    installed. Imported on each call, never kept."""
    try:
        from PIL import Image as PilImage, ImageOps
    except ImportError:
        return None
    return PilImage, ImageOps


def available() -> bool:
    return pillow() is not None


def extensions() -> tuple:
    """The extensions an import can read here, PNG first."""
    return (".png",) + (PILLOW_EXTENSIONS if available() else ())


def filetypes() -> list:
    """(label, patterns) for a file dialog asking for a picture."""
    patterns = " ".join("*" + e for e in extensions())
    label = "Images" if available() else "PNG images"
    return [(label, patterns), ("All files", "*.*")]


def kind(data: bytes):
    """The format a file's first bytes say it is ("PNG", "JPG", "BMP",
    "GIF", "WebP"), or None: by content, whatever its name."""
    if data.startswith(pngio.SIGNATURE):
        return "PNG"
    if data.startswith(b"\xff\xd8\xff"):
        return "JPG"
    if data.startswith(b"BM"):
        return "BMP"
    if data.startswith((b"GIF87a", b"GIF89a")):
        return "GIF"
    if data[:4] == b"RIFF" and data[8:12] == b"WEBP":
        return "WebP"
    return None


def decode(data: bytes) -> Image:
    """A picture file's bytes as RGBA. A PNG is pngio's (whatever its name);
    another format is Pillow's, turned upright by its EXIF orientation, its
    first frame if it is animated, alpha 255 where the format has none (a
    JPEG is opaque). Without Pillow, a non-PNG is an ImageFileError saying
    so."""
    what = kind(data)
    if what == "PNG":
        return pngio.decode(data)
    modules = pillow()
    if modules is None:
        if what is None:
            raise ImageFileError("not a PNG file")
        raise ImageFileError(f"{what} needs the Pillow package: python -m pip install pillow")
    return _decode_pillow(data, *modules)


def _decode_pillow(data: bytes, PilImage, ImageOps) -> Image:
    # Pillow's own bomb warning (2 screens) counts as a bomb: a real picture
    # is far under it, and MOST_PIXELS below is the editor's stricter limit.
    with warnings.catch_warnings():
        warnings.simplefilter("error", PilImage.DecompressionBombWarning)
        try:
            picture = PilImage.open(io.BytesIO(data))
        except (PilImage.DecompressionBombError, PilImage.DecompressionBombWarning):
            raise ImageFileError("too large") from None
        except Exception as problem:   # Pillow's UnidentifiedImageError, a truncated header...
            what = kind(data)
            raise ImageFileError(f"a damaged {what} ({problem})" if what
                                 else f"not a picture the editor reads ({problem})") from None
        with picture:
            if picture.format not in FORMATS:
                raise ImageFileError(f"not a picture the editor reads ({picture.format})")
            width, height = picture.size
            if not width or not height:
                raise ImageFileError("an empty picture")
            if width * height > MOST_PIXELS:
                raise ImageFileError(f"too large ({width}x{height}: the editor reads up to {MOST_PIXELS} pixels)")
            try:
                picture.seek(0)         # an animated GIF or WebP: its first frame
                picture.load()
                try:
                    upright = ImageOps.exif_transpose(picture) or picture
                except Exception:       # damaged EXIF: as it is stored
                    upright = picture
                rgba = upright.convert("RGBA")
            except (PilImage.DecompressionBombError, PilImage.DecompressionBombWarning):
                raise ImageFileError("too large") from None
            except Exception as problem:   # truncated data, a bad stream
                raise ImageFileError(f"a damaged {FORMATS[picture.format]} ({problem})") from None
    return Image(rgba.width, rgba.height, rgba.tobytes())


def read(path) -> Image:
    with open(path, "rb") as handle:
        return decode(handle.read())


def read_png(path) -> bytes:
    """The PNG bytes of the picture at `path`, converted when it is another
    format (`read`), for what the mod keeps as a file: a PNG, as the game
    reads it."""
    data = Path(path).read_bytes()
    if kind(data) == "PNG":
        pngio.decode(data)          # a PNG it can read, or PngError
        return data
    return pngio.encode(read(path))


def find(folder, name: str):
    """The file `name` (a .png) in `folder`, or the same name with another
    picture extension (.jpg, .jpeg...), or None. PNG first; the others are
    looked for even without Pillow, so reading one says what is missing."""
    folder, png = Path(folder), Path(name)
    for extension in (png.suffix,) + PILLOW_EXTENSIONS:
        for spelling in (extension, extension.upper()):
            path = folder / (png.stem + spelling)
            if path.is_file():
                return path
    return None
