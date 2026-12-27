"""Exact original/corrected private asset validation; no native SDK."""
import hashlib,json,subprocess,sys,tempfile,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
old=Path(sys.argv[1]);new=Path(sys.argv[2])
assert hashlib.sha256(old.read_bytes()).hexdigest()=="ebe467944bf18329241f33618d91dc3b3e7e26cfdff1469c0c66b32039247e8f"
assert hashlib.sha256(new.read_bytes()).hexdigest()=="b884b870fac0a5dfbc3ac4bf83296bedef2c4e50223c7f6e6cbf1450675662a1"
catalog=(root/'tools/LocalSlotAssets-v007.json').read_bytes()
pin=hashlib.sha256(catalog).hexdigest()
assert pin=="19e260ca65a3969250ae2e24bbcaa56257a7a26e282e73d417c745ac32e01e42"
manifest={r["path"]:r for r in json.loads(catalog)}
assert len(manifest)==255
with tempfile.TemporaryDirectory() as folder:
    folder=Path(folder);src=folder/'source';game=folder/'game';game.mkdir();(game/'caldera.toml').touch()
    with zipfile.ZipFile(old) as previous,zipfile.ZipFile(new) as corrected:
        assert previous.testzip() is None and corrected.testzip() is None
        paths=lambda z:{n for n in z.namelist() if n.startswith('assets/') and not n.endswith('/')}
        assert paths(previous)==paths(corrected)==set(manifest)
        changed=[]
        for p,r in manifest.items():
            a,b=previous.read(p),corrected.read(p)
            assert len(a)==len(b)==r["bytes"] and hashlib.sha256(b).hexdigest()==r["sha256"]
            if a!=b:changed.append(p)
            f=src/p;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b)
        assert set(changed)=={
            'assets/models/slots-v007-dynamic/01-cherry-circuit-shell-caldera.glb',
            'assets/models/slots-v007-dynamic/02-gilt-heritage-reserve-shell-caldera.glb',
            'assets/models/slots-v007-dynamic/02-gilt-heritage-shell-caldera.glb'}
        run=[sys.executable,'-B',str(root/'tools/Install-LocalSlotAssets.py'),'--authorized-runtime-root',str(src),'--game-root',str(game)]
        subprocess.run(run,check=True)
        marker=game/'assets/models/slots-v007-dynamic/runtime-installed.sha256'
        assert marker.read_text()==pin+'\nslot-v007-gameplay-protocol=0x3A\n'
        assert all(hashlib.sha256((game/p).read_bytes()).hexdigest()==r['sha256'] for p,r in manifest.items())
        # Old same-size shell cannot be installed under new catalogue.
        (src/changed[0]).write_bytes(previous.read(changed[0]))
        failed=subprocess.run(run,capture_output=True)
        assert failed.returncode and marker.read_text()==pin+'\nslot-v007-gameplay-protocol=0x3A\n'
        assert all(hashlib.sha256((game/p).read_bytes()).hexdigest()==r['sha256'] for p,r in manifest.items())
        # Real C++ startup guard at the exact current build protocol, no engine.
        code=folder/'verify.cpp';code.write_text('#include "SlotCabinetRuntimeStamp.h"\nint main(){try{Poker3D::Slots::Cabinet::verifyRuntimeInstallation();return 0;}catch(...){return 1;}}\n')
        binary=folder/'verify';subprocess.run(['g++','-std=c++20','-I'+str(root/'src'),str(code),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],cwd=game,check=True)
        marker.write_text('4a142a97b055011f330ec20c0804bb5dac85df58c71316997b001ebc82295bbb\nslot-v007-gameplay-protocol=0x3A\n')
        assert subprocess.run([str(binary)],cwd=game).returncode==1
        marker.write_text(pin+'\nslot-v007-gameplay-protocol=0x37\n')
        assert subprocess.run([str(binary)],cwd=game).returncode==1
ps=(root/'tools/New-PlaytestZip.ps1').read_text()
assert pin in ps and 'Slot ZIP entry hash mismatch' in ps and 'Slot ZIP marker mismatch' in ps and 'Slot runtime manifest differs' in ps
print('PASS corrected 255 exact paths and hashes, 3 same-size changes/252 identical, installer final readback, old shell rejection, real C++ old digest/protocol rejection, packaging guard source')
