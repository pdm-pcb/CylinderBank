import argparse
import hashlib
import shutil
import struct
import zipfile
from pathlib import Path, PurePosixPath


def read_inventory(inventory: Path) -> list[str]:
    names = inventory.read_text(
        encoding="utf-8-sig"
    ).splitlines()

    if not names or len(names) != len(set(names)):
        raise ValueError("Empty or duplicate payload entries")

    for name in names:
        path = PurePosixPath(name)

        if (not name or path.is_absolute() or "\\" in name
                or ".." in path.parts or str(path) != name
                or ":" in name):
            raise ValueError(f"Invalid APK entry: {name}")

    return names


def assemble(
    base: Path,
    out: Path,
    root: Path,
    inventory: Path
) -> None:
    names = read_inventory(inventory)

    # Validate all inputs before touching the output.
    for name in names:
        if not (root / name).is_file():
            raise FileNotFoundError(root / name)

    tmp = out.with_suffix(".tmp")

    try:
        shutil.copyfile(base, tmp)

        with zipfile.ZipFile(tmp, "a") as apk:
            existing = apk.namelist()

            if len(existing) != len(set(existing)):
                raise ValueError("Duplicate linked resource entries")

            for name in names:
                if name in existing:
                    raise ValueError(f"APK entry already exists: {name}")

                apk.write(
                    root / name,
                    name,
                    compress_type=zipfile.ZIP_STORED
                )

        tmp.replace(out)

    finally:
        tmp.unlink(missing_ok=True)


def verify_elf(stream, name: str) -> None:
    # ELF64 header, little-endian AArch64 ET_DYN.
    header = stream.read(64)

    if len(header) != 64 or header[:6] != b"\x7fELF\x02\x01":
        raise ValueError(f"{name}: not little-endian ELF64")

    e_type, e_machine = struct.unpack_from("<HH", header, 16)

    if e_type != 3 or e_machine != 183:
        raise ValueError(f"{name}: not AArch64 ET_DYN")

    phoff, = struct.unpack_from("<Q", header, 32)
    phentsize, phnum = struct.unpack_from("<HH", header, 54)

    if phentsize != 56 or not phnum or phnum == 0xffff:
        raise ValueError(f"{name}: unexpected program header table")

    loads = 0

    stream.seek(phoff)

    for _ in range(phnum):
        fields = stream.read(phentsize)

        if len(fields) != phentsize:
            raise ValueError(f"{name}: truncated program header")

        p_type, _, offset, vaddr, _, _, _, align = struct.unpack(
            "<IIQQQQQQ",
            fields
        )

        if p_type == 1:  # PT_LOAD
            loads += 1

            if (align < 16384 or align & (align - 1)
                    or offset % align != vaddr % align):
                raise ValueError(
                    f"{name}: incompatible LOAD alignment {align}"
                )

    if not loads:
        raise ValueError(f"{name}: no LOAD segments")


def audit(
    apk_path: Path,
    root: Path,
    inventory: Path
) -> None:
    names = read_inventory(inventory)

    with zipfile.ZipFile(apk_path) as apk:
        actual = apk.namelist()

        if len(actual) != len(set(actual)):
            raise ValueError("Duplicate APK entries")

        for name in ["AndroidManifest.xml", "resources.arsc", *names]:
            if name not in actual:
                raise ValueError(f"Missing APK entry: {name}")

        if apk.getinfo("resources.arsc").compress_type != zipfile.ZIP_STORED:
            raise ValueError("Compressed resources.arsc")

        expected_native = {
            n for n in names
            if n.startswith("lib/")
        }

        actual_native = {
            n for n in actual
            if n.startswith("lib/") and n.endswith(".so")
        }

        if expected_native != actual_native:
            raise ValueError("Native library inventory mismatch")

        for name in names:
            info = apk.getinfo(name)

            if name.endswith(".so"):
                if info.compress_type != zipfile.ZIP_STORED:
                    raise ValueError(f"Compressed native library: {name}")

                with apk.open(name) as elf:
                    verify_elf(elf, name)

            with apk.open(name) as packaged, (root / name).open("rb") as expected:
                if (hashlib.file_digest(packaged, "sha256").digest()
                        != hashlib.file_digest(expected, "sha256").digest()):
                    raise ValueError(f"Payload bytes differ: {name}")

        bad = apk.testzip()

        if bad:
            raise ValueError(f"ZIP CRC failure: {bad}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="action", required=True)

    build = sub.add_parser("assemble")

    for arg in ("base", "out", "root", "inventory"):
        build.add_argument(arg, type=Path)

    check = sub.add_parser("audit")

    for arg in ("apk", "root", "inventory"):
        check.add_argument(arg, type=Path)

    args = parser.parse_args()

    if args.action == "assemble":
        assemble(args.base, args.out, args.root, args.inventory)
    else:
        audit(args.apk, args.root, args.inventory)