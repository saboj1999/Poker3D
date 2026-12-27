#!/usr/bin/env python3
"""Stage and verify the external v007 slot runtime, then publish a valid marker."""
import argparse
import hashlib
import json
import os
import re
import shutil
import tempfile
from pathlib import Path

MARKER = Path("assets/models/slots-v007-dynamic/runtime-installed.sha256")
GAMEPLAY = "slot-v007-gameplay-protocol=0x34"
LOCK = ".slot-v007-install.lock"
ASSET = re.compile(r"assets/(models/slots-v007-dynamic/[a-z0-9-]+\.glb|textures/(?:slot-v007-|wh-slot-v007-)[a-z0-9-]+\.png)")
SHA = re.compile(r"[0-9a-f]{64}")


def digest(path):
    with path.open("rb") as stream:
        h = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
        return h.hexdigest()


def safe_path(root, relative):
    """Strict relative path; never follow a symlink/junction under either root."""
    path = root
    for part in relative.parts:
        path = path / part
        if path.is_symlink() or getattr(path, "is_junction", lambda: False)():
            raise ValueError(f"Linked asset path is not supported: {path}")
    if not path.resolve().is_relative_to(root):
        raise ValueError(f"Asset path escapes runtime root: {path}")
    return path


def verify(path, entry):
    if (not path.is_file() or path.stat().st_size != entry["bytes"]
            or digest(path) != entry["sha256"]):
        raise ValueError("Missing or different slot runtime asset: " + entry["path"])


def marker_content(manifest_sha):
    return manifest_sha + "\n" + GAMEPLAY + "\n"


def install(source, target, manifest, manifest_sha):
    source, target = source.resolve(), target.resolve()
    if not (target / "caldera.toml").is_file() or (target / ".git").exists():
        raise ValueError("GameRoot must be built runtime with caldera.toml, not a Git checkout")
    if not SHA.fullmatch(manifest_sha) or not isinstance(manifest, list) or not manifest:
        raise ValueError("Invalid slot manifest")
    marker = safe_path(target, MARKER)
    seen = set()
    entries = []
    # Validate every source and destination path before any destination writes.
    for entry in manifest:
        if (not isinstance(entry, dict) or not isinstance(entry.get("path"), str)
                or not ASSET.fullmatch(entry["path"])
                or not isinstance(entry.get("sha256"), str) or not SHA.fullmatch(entry["sha256"])
                or type(entry.get("bytes")) is not int or entry["bytes"] <= 0):
            raise ValueError("Invalid or unsafe slot manifest entry")
        relative = Path(entry["path"])
        key = entry["path"].casefold()
        if key in seen:
            raise ValueError("Duplicate asset path: " + entry["path"])
        seen.add(key)
        a, b = safe_path(source, relative), safe_path(target, relative)
        verify(a, entry)
        entries.append((relative, a, b, entry))

    # One installer per runtime. A stale lock after process termination must be
    # removed manually only after confirming no installer/game is running.
    lock = target / LOCK
    try:
        lock.mkdir()
    except FileExistsError as error:
        raise ValueError("Slot install already running or stale lock; close game/installer and inspect before removing " + str(lock)) from error
    try:
        # A corrupt prior marker is unsafe even if this staging attempt fails.
        # A still-valid prior install is left intact until all new files stage.
        marker = safe_path(target, MARKER)
        if marker.exists():
            try:
                if marker.read_text(encoding="ascii") not in (manifest_sha + "\n", marker_content(manifest_sha)):
                    raise ValueError("Old slot marker does not match manifest")
                for relative, _, _, entry in entries:
                    verify(safe_path(target, relative), entry)
            except (OSError, UnicodeError, ValueError):
                marker.unlink()

        # Same destination filesystem, no writes to the live runtime asset paths.
        with tempfile.TemporaryDirectory(prefix=".slot-v007-stage-", dir=target) as temp:
            stage = Path(temp)
            for relative, a, _, entry in entries:
                staged = stage / relative
                staged.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(a, staged)
                verify(staged, entry)
                with staged.open("r+b") as stream:
                    os.fsync(stream.fileno())

            # File changes begin only after complete staging. Remove the old
            # success marker first: a copy/replace failure, Ctrl-C or process
            # termination can leave files incomplete, never a success marker.
            marker = safe_path(target, MARKER)
            marker.unlink(missing_ok=True)
            for relative, _, _, entry in entries:
                b = safe_path(target, relative)
                b.parent.mkdir(parents=True, exist_ok=True)
                os.replace(stage / relative, b)

            # Validate all final paths, sizes and bytes, not only each copy.
            for relative, _, _, entry in entries:
                verify(safe_path(target, relative), entry)
            marker = safe_path(target, MARKER)
            marker.parent.mkdir(parents=True, exist_ok=True)
            pending = stage / "marker.pending"
            with pending.open("w", encoding="ascii", newline="\n") as stream:
                stream.write(marker_content(manifest_sha))
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(pending, marker)  # atomic publication, after final full readback
        return len(entries)
    finally:
        lock.rmdir()


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--authorized-runtime-root", type=Path, required=True)
    p.add_argument("--game-root", type=Path, required=True)
    args = p.parse_args()
    manifest_path = Path(__file__).resolve().parent / "LocalSlotAssets-v007.json"
    manifest_bytes = manifest_path.read_bytes().replace(b"\r\n", b"\n")
    manifest = json.loads(manifest_bytes)
    count = install(args.authorized_runtime_root, args.game_root, manifest,
                    hashlib.sha256(manifest_bytes).hexdigest())
    print(f"Verified and installed {count} v007 slot runtime assets.")
    print("Requires the matching separate v007 gameplay build, protocol 0x34, and POKER3D_ENABLE_SLOTS=1 on matching peers.")


if __name__ == "__main__":
    main()
