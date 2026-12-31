"""Static witness: actual main application reciprocal role/headroom gate hookups.
No native main.cpp SDK build claimed."""
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'src/main.cpp').read_text()
def region(start,end):
 a=s.index(start);b=s.index(end,a+len(start));return s[a:b]
gates=[
 ('const auto bubblePermit=','const auto bubbleOtherGross=','pinballHeld(peer)'),
 ('const auto handleRoulette=','const auto sendRoulette=','pinballHeld(peer)'),
 ('cardTableRoom=std::make_unique<CR::SteamBinding>','if(room.mixedEnabled()&&room.isHost()','pinballHeld(slot)'),
 ('chessRoom=std::make_unique<chess::SteamBinding>','room.setPoseAdmission','pinballHeld(peer)'),
 ('slotRoom=std::make_unique<SlotRoomBinding>','// Private Steam playtests','!pinballHeld(peer)'),
 ('room.setTableSeatClaimCheck','room.setSeatsChanged','pinballHeld(peer)'),
 ('const auto handlePinball=','const auto acceptPatronLoot=','PBN::lobbyIntent(req)&&req.action==PBR::Action::Join'),
 ('const auto recoveryBalance=','const auto recoveryHost=','pinballHeld(peer)'),
 ('const auto pintHostActor=','const auto updateBarPintHost=','pinballHeld(peer)'),
]
for start,end,needle in gates:assert needle in region(start,end),(start,needle)
assert 'cabinet.holdsRole(peer)' in region('const auto pinballHeld=','std::array<std::optional<Poker3D::Phase2::Snapshot>')
assert s.count('!cardTableRoom->baccaratCashierAllows(peer,*request)')==1
assert s.count('!cardTableRoom->baccaratCashierAllows(0,request)')==1
pin=(Path(__file__).resolve().parents[1]/'src/PinballNativeOnline.h').read_text()
assert 'if(i.action==R::Action::Control && !permitted)return false;' in pin
print('PASS nine exact main gate hookups, shared authority predicate, both host/guest cashier and revoked Control; no native build claim.')
