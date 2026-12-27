import sys, zipfile, json, struct, hashlib
from pathlib import Path, PurePosixPath
from urllib.parse import unquote
downloads, overlay = (Path(arg).expanduser() for arg in sys.argv[1:3])
choices = [
 ("White-House-Poker-Table-v007-Developer.zip", "v007", ["high_limit-poker-table-caldera.glb"]),
 ("White-House-Baccarat-v005-Developer.zip", "v005", ["baccarat-burgundy-caldera.glb"]),
 ("White-House-Blackjack-v005-Developer.zip", "v005", ["blackjack-burgundy-caldera.glb"]),
 ("White-House-Roulette-v023-Developer.zip", "v023", ["roulette-table-body-high-limit-caldera.glb"]),
]
saved = {}
for archive, version, models in choices:
    with zipfile.ZipFile(downloads / archive) as src:
        files = {PurePosixPath(n).name:n for n in src.namelist() if n.startswith(f"{version}/caldera/assets/") and not n.endswith("/")}
        for model in models:
            p = files[model]
            data = src.read(p)
            if data[:4] != b"glTF" or data[16:20] != b"JSON": raise ValueError(model)
            length = struct.unpack_from("<I", data, 12)[0]
            gltf = json.loads(data[20:20+length])
            refs = [PurePosixPath(unquote(x["uri"])).name for x in gltf.get("images",[]) if "uri" in x and not x["uri"].startswith("data:")]
            for name in [model,*refs]:
                n = files[name]
                rel = n.split("/caldera/",1)[1]
                dest = overlay.joinpath(*PurePosixPath(rel).parts)
                payload=src.read(n)
                sha=hashlib.sha256(payload).hexdigest()
                if rel in saved and saved[rel]!=sha: raise ValueError(f"Conflicting texture: {rel}")
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_bytes(payload)
                saved[rel]=sha
            print(f"{model}: {len(refs)} image references resolved")
(overlay / "ReserveAssetManifest.json").write_text(json.dumps([{"path":n,"sha256":sha} for n,sha in sorted(saved.items())],indent=2))
print(f"Verified {len(saved)} local Reserve runtime files.")
