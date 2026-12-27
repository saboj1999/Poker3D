"""Stage only the exact regular Craps v003 preview art from the approved archive."""
import argparse
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import struct
import zipfile

PACKAGE = "White-House-Craps-v003-Developer.zip"
APPROVED = "6be05456d48e538ba298a83e48fe64ec604f509d1a8bca37ed93a53d70f467c6"
MODELS = tuple("assets/models/craps/craps-regular" + suffix + "-caldera.glb"
               for suffix in ("", "-rail-stitch", "-drink-holders"))

def inner_blob(path):
    if path.name == PACKAGE:
        return path.read_bytes()
    with zipfile.ZipFile(path) as bundle:
        info = bundle.getinfo(PACKAGE)
        if info.file_size > 24_000_000:
            raise ValueError("Unexpected Craps archive size")
        return bundle.read(info)

def payloads(blob):
    if hashlib.sha256(blob).hexdigest() != APPROVED:
        raise ValueError("Not the verified regular Craps v003 developer archive")
    with zipfile.ZipFile(io.BytesIO(blob)) as archive:
        manifest = {r["path"]: r for r in json.loads(archive.read("SHA256-MANIFEST.json"))}
        def checked(name):
            data = archive.read(name)
            row = manifest[name]
            if len(data) != row["bytes"] or hashlib.sha256(data).hexdigest() != row["sha256"]:
                raise ValueError("Manifest mismatch: " + name)
            return data
        staged = {}
        for model in MODELS:
            payload = staged[model] = checked("caldera/" + model)
            magic, version, total, size, kind = struct.unpack_from("<4sIII4s", payload)
            if (magic, version, total, kind) != (b"glTF", 2, len(payload), b"JSON") or size > total - 20:
                raise ValueError("Invalid Caldera GLB: " + model)
            document = json.loads(payload[20:20 + size])
            for image in document["images"]:
                uri = image["uri"]
                if not re.fullmatch(r"\.\./\.\./textures/[A-Za-z0-9_-]+\.png", uri):
                    raise ValueError("Unexpected dependency: " + uri)
                target = "assets/textures/" + PurePosixPath(uri).name
                staged[target] = checked("caldera/" + target)
        if len(staged) != 15:
            raise ValueError("Unexpected preview dependency count")
        return staged

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="exact developer ZIP or supplied Drive wrapper")
    parser.add_argument("overlay", type=Path, help="new or existing preview overlay directory")
    opts = parser.parse_args()
    files = payloads(inner_blob(opts.source))
    root = opts.overlay.resolve()
    for name in files:
        if not (root / name).resolve().is_relative_to(root):
            raise ValueError("Output escapes overlay: " + name)
    for name, data in files.items():
        dest = root / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)
    sums = "".join(f"{hashlib.sha256(files[n]).hexdigest()}  {n}\n" for n in sorted(files))
    (root / "CrapsPreviewSHA256SUMS.txt").write_text(sums, encoding="utf-8")
    print("Staged and hashed", len(files), "regular Craps preview dependencies", "in", root)

if __name__ == "__main__":
    main()
