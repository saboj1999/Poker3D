#!/usr/bin/env python3
"""Transactional marker and asset validation, no external assets or SDK."""
import hashlib
import importlib.util
import tempfile
from pathlib import Path
from unittest.mock import patch

path = Path(__file__).resolve().with_name("Install-LocalSlotAssets.py")
spec = importlib.util.spec_from_file_location("slot_install", path)
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
sha = hashlib.sha256(b"test manifest").hexdigest()


def entry(path, data):
    return {"path": path, "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)}


def fails(fn, error=ValueError):
    try:
        fn()
    except error:
        return
    raise AssertionError("Expected failure")


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    src, dst = root / "source", root / "runtime"
    src.mkdir()
    dst.mkdir()
    (dst / "caldera.toml").touch()
    a = "assets/models/slots-v007-dynamic/first.glb"
    b = "assets/textures/slot-v007-symbol-0.png"
    marker = dst / m.MARKER
    for name, content in ((a, b"first"), (b, b"second")):
        f = src / name
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_bytes(content)
    files = [entry(a, b"first"), entry(b, b"second")]
    (src / b).write_bytes(b"bad")
    fails(lambda: m.install(src, dst, files, sha))
    assert not (dst / a).exists() and not marker.exists()
    (src / b).write_bytes(b"second")
    fails(lambda: m.install(src, dst, files + [files[0]], sha))
    for unsafe in ("../first.glb", "assets/models/slots-v007-dynamic/../first.glb",
                   "assets\\textures\\slot-v007-symbol-0.png",
                   "assets/textures/poker3d-chip.png",
                   "assets/models/slots-v007-dynamic/runtime-installed.sha256",
                   "assets/models/slots-v007-dynamic/FIRST.glb"):
        fails(lambda: m.install(src, dst, [entry(unsafe, b"first")], sha))
    assert not marker.exists()
    assert m.install(src, dst, files, sha) == 2
    assert (dst / a).read_bytes() == b"first" and (dst / b).read_bytes() == b"second"
    assert marker.read_text() == m.marker_content(sha)

    # Pre-existing verified install: failed staging never removes valid marker
    # or writes any live assets; a corrupt prior marker is removed instead.
    with patch.object(m.shutil, "copyfile", side_effect=OSError("staging disk full")):
        fails(lambda: m.install(src, dst, files, sha), OSError)
        assert marker.read_text() == m.marker_content(sha)
        assert (dst / a).read_bytes() == b"first"
        (dst / b).write_bytes(b"broken")
        fails(lambda: m.install(src, dst, files, sha), OSError)
        assert not marker.exists()
    assert m.install(src, dst, files, sha) == 2

    # Deliberate partial publication: old marker removed BEFORE first target
    # replacement; interruption when writing second asset cannot leave marker.
    (dst / b).write_bytes(b"broken")
    marker.write_text(sha + "\n")  # historical stale marker, same manifest SHA
    real_replace = m.os.replace
    changed = []

    def fail_second(source, target):
        if target == dst / b:
            assert not marker.exists()
            raise KeyboardInterrupt("simulated interrupted replacement")
        if target == dst / a:
            assert not marker.exists()
            changed.append(target)
        return real_replace(source, target)

    with patch.object(m.os, "replace", side_effect=fail_second):
        fails(lambda: m.install(src, dst, files, sha), KeyboardInterrupt)
    assert changed == [dst / a] and not marker.exists()
    assert (dst / b).read_bytes() == b"broken"
    assert not (dst / m.LOCK).exists()

    # Recovery and full final verification: inject corruption after replacement.
    def corrupt_second(source, target):
        result = real_replace(source, target)
        if target == dst / b:
            target.write_bytes(b"badbad")
        return result

    with patch.object(m.os, "replace", side_effect=corrupt_second):
        fails(lambda: m.install(src, dst, files, sha))
    assert not marker.exists()
    assert m.install(src, dst, files, sha) == 2
    assert marker.read_text() == m.marker_content(sha)

    def fail_marker(source, target):
        if target == marker:
            raise OSError("simulated marker publication failure")
        return real_replace(source, target)

    with patch.object(m.os, "replace", side_effect=fail_marker):
        fails(lambda: m.install(src, dst, files, sha), OSError)
    assert not marker.exists()
    assert (dst / a).read_bytes() == b"first" and (dst / b).read_bytes() == b"second"
    assert m.install(src, dst, files, sha) == 2

    (dst / m.LOCK).mkdir()
    fails(lambda: m.install(src, dst, files, sha))
    assert marker.read_text() == m.marker_content(sha)
    (dst / m.LOCK).rmdir()
    (dst / ".git").mkdir()
    fails(lambda: m.install(src, dst, files, sha))

print("PASS: preflight, strict paths, duplicate rejection, staged write failure, stale marker, interrupted install, final corruption, safe recovery, lock and checkout refusal.")
