"""Native-independent static main integration witness, not a native build."""
from pathlib import Path
s=(Path(__file__).parent.parent/'src/main.cpp').read_text()
assert s.index('rulesCapture=rulesResult.consume||recoveryUi.capture()') < s.index('const auto gameplayKey=')
for n in ('steamRoom->authenticatedPeer(peer)','hostTable.recoveryStanding(peer)','!slotHeld(peer)','!bubbleReserved(peer)','rouletteFree(peer,netClock())','cardTableRoom->walletBusy(peer)','Stations::reachable(casinoInterior,Stations::Cashier,eye,.30f)','hostTable.creditRecovery(peer,credit)','recoveryAuthority.disconnect(recoveryIdentity[peer])','recoveryAuthority.active(recoveryIdentity[peer])','RQW::decodeIntent(packet)','steamRoom->sendTableState(peer,RQW::encode(peer,reply->view()))','view->recipient==steamRoom->slot()','RQW::decodeView(packet)','raw(GLFW_KEY_F11)','!crapsBusy&&!crapsCapture&&!pinballOwnsModal','!rouletteWalletBusy&&!ownPokerEscrow&&!otherCardEscrow','wallet.creditRecovery(0,credit)','recoveryUi.savedCaptured()','rulesCapture|=recoveryResult.consume','const bool cashierEligible=!rulesCapture','const bool prizeEligible=!rulesCapture','const bool jukeboxEligible=!rulesCapture','RQ::draw(recoveryQuizHud,recoveryUi,rv,','updatePokerAutoStart();','publishTable();'):
    assert n in s,n
assert 'creditRecovery' not in (Path(__file__).parent.parent/'src/CashierWire.h').read_text()
assert 'menuBlocks|=rulesCapture' not in s and 'menuBlocks |= rulesCapture' not in s
print('Recovery quiz actual host/solo cashier and recipient packet wiring, other-game escrow fences, UI capture, and existing host clock hooks PASS (source witness only)')
