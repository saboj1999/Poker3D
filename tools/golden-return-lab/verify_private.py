#!/usr/bin/env python3
"""Verify exact private selected V012 developer provision and emit C++ gate.
No download, private art coordinates, or asset generation in public source."""
import hashlib,json,sys
from pathlib import Path
MANIFEST="GoldenReturn-V012-ART-GEOMETRY-SHA256.json"
MANIFEST_SHA="3bd07fe3f0d96c7a3cfab591fd10b2c6dd5acbe9822babf1cbd4decfac7c816e"
SOLVER="private/golden-return-v012/GoldenReturnPrivateSolver.h"
SOLVER_SHA="0726dd101afe4db468dcfbedc782a006926ecbebbbe7d936325c6b94a53f1a36"
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def safe(root,path):
 p=root.joinpath(path);assert p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(root.resolve());return p
def verify(root):
 m=safe(root,MANIFEST);assert digest(m)==MANIFEST_SHA,"art/geometry manifest hash mismatch"
 data=json.loads(m.read_text());files=data.get("files",data)
 assert isinstance(files,dict) and len(files)==128,"private manifest shape/count mismatch"
 result={MANIFEST:{"bytes":m.stat().st_size,"sha256":MANIFEST_SHA}}
 for rel,meta in files.items():
  assert not Path(rel).is_absolute() and ".." not in Path(rel).parts
  q=safe(root,rel);size=meta["bytes"];sha=meta["sha256"]
  assert q.stat().st_size==size and digest(q)==sha,"private payload mismatch "+rel
  result[rel]=meta
 q=safe(root,SOLVER);assert digest(q)==SOLVER_SHA,"private solver hash mismatch"
 result[SOLVER]={"bytes":q.stat().st_size,"sha256":SOLVER_SHA}
 return result
if __name__=="__main__":
 try:
  root=Path(sys.argv[1]).resolve(strict=True);res=verify(root)
  if len(sys.argv)==3:
   target=Path(sys.argv[2]);target.write_text("#pragma once\n#include \"GoldenReturnAssetGate.h\"\nnamespace GoldenReturnPrivateAssets {\ninline constexpr Entry entries[]={\n"+"".join("{"+json.dumps(p)+","+str(m["bytes"])+","+json.dumps(m["sha256"])+"},\n" for p,m in sorted(res.items()))+"};\ninline bool verify(const std::filesystem::path& p){return verifyFiles(p,entries);}\n}\n")
  print("Exact private Golden Return payload verified",len(res))
 except Exception as e:print("Golden Return provision refused:",e,file=sys.stderr);sys.exit(3)
