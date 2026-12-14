#!/usr/bin/env python3
import sys
import os
import datetime
from PIL import Image
from PIL.ExifTags import TAGS
from PIL.PngImagePlugin import PngInfo

IMAGE_EXTENSIONS = (".jpg", ".jpeg", ".png", ".gif", ".bmp")

# reverse map "ExifTagName" -> numeric id, for --modify
TAG_IDS = {name: tag_id for tag_id, name in TAGS.items()}


def format_value(value):
    if isinstance(value, bytes):
        return value.decode("utf-8", errors="replace")
    return value


def display_metadata(filepath):
    print(f"\n{'='*55}")
    print(f"  File: {filepath}")
    print(f"{'='*55}")

    ext = os.path.splitext(filepath)[1].lower()
    if ext not in IMAGE_EXTENSIONS:
        print(f"  [!] Unsupported extension: {ext}")
        return

    if not os.path.isfile(filepath):
        print(f"  [!] File not found.")
        return

    stat = os.stat(filepath)
    mtime = datetime.datetime.fromtimestamp(stat.st_mtime)
    try:
        ctime = datetime.datetime.fromtimestamp(stat.st_birthtime)
    except AttributeError:
        ctime = datetime.datetime.fromtimestamp(stat.st_ctime)

    print(f"  {'File size':<28}: {stat.st_size} bytes")
    print(f"  {'Created':<28}: {ctime.strftime('%Y-%m-%d %H:%M:%S')}")
    print(f"  {'Last modified':<28}: {mtime.strftime('%Y-%m-%d %H:%M:%S')}")

    try:
        img = Image.open(filepath)
        print(f"  {'Format':<28}: {img.format}")
        print(f"  {'Mode':<28}: {img.mode}")
        print(f"  {'Dimensions':<28}: {img.width} x {img.height} px")

        try:
            exif = img.getexif()
            if exif:
                print(f"\n  --- EXIF Data ---")
                for tag_id, value in exif.items():
                    tag_name = TAGS.get(tag_id, f"Tag_{tag_id}")
                    print(f"  {tag_name:<28}: {format_value(value)}")
            else:
                print(f"\n  No EXIF data.")
        except Exception:
            print(f"\n  No EXIF data.")

        if img.info:
            extra = {k: v for k, v in img.info.items() if k != "exif"}
            if extra:
                print(f"\n  --- {img.format} Metadata ---")
                for key, value in extra.items():
                    print(f"  {str(key):<28}: {format_value(value)}")

    except Exception as e:
        print(f"  [!] Error reading image: {e}")


def _open_checked(filepath):
    ext = os.path.splitext(filepath)[1].lower()
    if ext not in IMAGE_EXTENSIONS:
        print(f"  [!] {filepath}: unsupported extension: {ext}")
        return None
    if not os.path.isfile(filepath):
        print(f"  [!] {filepath}: file not found.")
        return None
    return Image.open(filepath)


def delete_metadata(filepath):
    """Strip ALL metadata: re-saving without exif/pnginfo drops EXIF and PNG text chunks."""
    img = _open_checked(filepath)
    if img is None:
        return
    img.load()
    img.save(filepath)
    print(f"  [+] {filepath}: metadata removed.")


def modify_metadata(filepath, tag, value):
    """Set one metadata field: EXIF tag for JPEG, text chunk for PNG."""
    img = _open_checked(filepath)
    if img is None:
        return
    fmt = (img.format or "").upper()
    if fmt in ("JPEG", "JPG"):
        if tag not in TAG_IDS:
            print(f"  [!] {filepath}: unknown EXIF tag '{tag}'.")
            return
        exif = img.getexif()
        exif[TAG_IDS[tag]] = value
        img.save(filepath, exif=exif)
    elif fmt == "PNG":
        meta = PngInfo()
        meta.add_text(tag, value)
        img.save(filepath, pnginfo=meta)
    else:
        print(f"  [!] {filepath}: --modify supports JPEG/PNG only (got {fmt}).")
        return
    print(f"  [+] {filepath}: set {tag} = {value}")


def main():
    args = sys.argv[1:]
    if args and args[0] in ("-d", "--delete"):
        files = args[1:]
        if not files:
            print("Usage: ./scorpion -d FILE1 [FILE2 ...]")
            sys.exit(1)
        for f in files:
            delete_metadata(f)
        return
    if args and args[0] in ("-m", "--modify"):
        if len(args) < 3 or "=" not in args[1]:
            print("Usage: ./scorpion -m TAG=VALUE FILE1 [FILE2 ...]")
            sys.exit(1)
        tag, _, value = args[1].partition("=")
        for f in args[2:]:
            modify_metadata(f, tag, value)
        return

    if len(args) < 1:
        print("Usage: ./scorpion FILE1 [FILE2 ...]")
        print("       ./scorpion -d FILE...            (delete all metadata)")
        print("       ./scorpion -m TAG=VALUE FILE...  (set a metadata field)")
        sys.exit(1)

    for filepath in args:
        display_metadata(filepath)


if __name__ == "__main__":
    main()
