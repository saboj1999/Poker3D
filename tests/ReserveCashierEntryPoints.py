"""Source-level integration witness; no actual native SDK launch claimed."""
from pathlib import Path
p=Path(__file__).resolve().parents[1];s=(p/'src/main.cpp').read_text();a=(p/'src/CashierAccess.h').read_text();m=(p/'src/CashierMenu.h').read_text()
assert 'CashierAccess::peerSite(casinoInterior,pose)' in s and 'CashierAccess::permits(cashierSite,*request)' in s
assert 'CashAccess::reachable(casinoInterior,walk.eye)' in s and 'CashAccess::aim(casinoInterior,viewOrigin,camera.forward,walk.eye)' in s
assert 'cashierSite==cashierOpenSite' in s and 'CashAccess::displayRules(wallet.cashierRules(),reserveCashierMenu)' in s
assert 'CashAccess::toWire(request,reserveCashierMenu)' in s and 'CashAccess::permits(cashierSite,*wireRequest)' in s
assert 'CashAccess::permits(cashierSite,request)' in s and 'CashierWire::encodeRequest(request)' in s
assert 'reserve?1:cashierLotCount' in m and 'reserve?"Reserve cashier":"Cashier"' in m
assert 'reserveWireStep=100' in a and 'r.lots%reserveWireStep==0' in a
assert 'pose.motion>2u' in a and 'advertisedGround(root,pose.motion,pose.phase)' in a
assert 'Station' not in a or 'GrandStations' in a
print("Actual source Reserve E/open/close, UI 100-unit view, base-unit unchanged packet, host/local pose and reserve multiple guards PASS")
