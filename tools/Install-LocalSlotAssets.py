#!/usr/bin/env python3
"""Verify and install only the external v007 slot runtime, never a source checkout."""
import argparse,hashlib,json,shutil
from pathlib import Path, PurePosixPath
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def install(source,target,manifest,manifest_sha):
    source=source.resolve();target=target.resolve()
    if not (target/'caldera.toml').is_file() or (target/'.git').exists():
        raise ValueError('GameRoot must be built runtime with caldera.toml, not a Git checkout')
    if len({x['path'] for x in manifest})!=len(manifest):raise ValueError('Duplicate asset path')
    staged=[]
    for x in manifest:
        rel=PurePosixPath(x['path'])
        path=rel.as_posix()
        if rel.is_absolute() or '..' in rel.parts or not (path.startswith('assets/models/slots-v007-dynamic/') or path.startswith('assets/textures/')):raise ValueError('Unsafe slot manifest path: '+path)
        a=source/Path(*rel.parts);b=target/Path(*rel.parts)
        if not a.resolve().is_relative_to(source) or not b.resolve().is_relative_to(target):raise ValueError('Asset path escapes runtime root')
        if not a.is_file() or a.stat().st_size!=x['bytes'] or digest(a)!=x['sha256']:raise ValueError('Missing or different slot runtime asset: '+path)
        staged.append((a,b,x))
    # Preflight all files before any writes. Destination readback verifies every installed byte.
    for a,b,x in staged:
        if a.resolve()!=b.resolve():
            b.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(a,b)
        if digest(b)!=x['sha256']:raise ValueError('Installed slot asset verification failed: '+x['path'])
    marker=target/"assets/models/slots-v007-dynamic/runtime-installed.sha256"
    if not marker.resolve().is_relative_to(target):raise ValueError("Unsafe marker path")
    marker.write_text(manifest_sha+"\n",encoding="ascii")
    return len(staged)
def main():
    p=argparse.ArgumentParser();p.add_argument('--authorized-runtime-root',type=Path,required=True);p.add_argument('--game-root',type=Path,required=True);a=p.parse_args()
    manifest_path=Path(__file__).resolve().parent/'LocalSlotAssets-v007.json'
    manifest=json.loads(manifest_path.read_text())
    print(f'Verified and installed {install(a.authorized_runtime_root,a.game_root,manifest,digest(manifest_path))} v007 slot runtime assets.')
if __name__=='__main__':main()
