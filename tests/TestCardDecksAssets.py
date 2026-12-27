"""Verify exact overlay, reject a damaged or unexpected file before writing."""
import importlib.util
import pathlib
import tempfile
import sys
import zipfile
p=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("installer",p/"tools/Install-CardDecksV004.py")
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
overlay=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tempdir:
    work=pathlib.Path(tempdir)
    target=work/"runtime";(target/"assets/textures").mkdir(parents=True)
    legacy=target/"assets/textures/poker3d-holdem-atlas.png";legacy.write_bytes(b"legacy untouched")
    assert installer.install(overlay,target)==48 and not (target/"assets/textures/card-decks-v004").exists()
    assert installer.install(overlay,target,True)==48
    assert installer.install(overlay,target,True)==48
    assert legacy.read_bytes()==b"legacy untouched"
    actual=target/"assets/textures/card-decks-v004/A-classic/poker3d-card-back.png"
    actual.write_bytes(b"wrong")
    try: installer.install(overlay,target,True)
    except ValueError: pass
    else: raise AssertionError("wrong runtime file was accepted")
    assert actual.read_bytes()==b"wrong"
    fresh=work/"fresh";(fresh/"assets/textures").mkdir(parents=True)
    for kind in ("extra","corrupt","duplicate"):
        dst=work/(kind+".zip")
        with zipfile.ZipFile(overlay) as z,zipfile.ZipFile(dst,"w") as out:
            changed=False
            for x in z.infolist():
                data=z.read(x)
                if kind=="corrupt" and x.filename.endswith("poker3d-card-back.png") and not changed:
                    data=b"invalid";changed=True
                out.writestr(x.filename,data)
                if kind=="duplicate" and x.filename.endswith("poker3d-card-back.png") and not changed:
                    out.writestr(x.filename,data);changed=True
            if kind=="extra": out.writestr("../bad",b"no")
        try: installer.install(dst,fresh,True)
        except ValueError: pass
        else: raise AssertionError(kind+" accepted")
        assert not (fresh/"assets/textures/card-decks-v004").exists()
print("Card asset installer PASS dry-run, 48 exact install/reinstall, no legacy replacement, conflict/corrupt/extra/duplicate fail before writes")
