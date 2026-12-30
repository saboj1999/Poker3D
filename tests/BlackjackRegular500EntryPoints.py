"""Source integration witness; not a claimed native client launch."""
from pathlib import Path
r=Path(__file__).parent.parent;s=(r/'src/main.cpp').read_text();solo=(r/'src/BlackjackTableUi.h').read_text();host=(r/'src/BlackjackHostTable.h').read_text();wire=(r/'src/CasinoTableWire.h').read_text()
for n in ('GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_END','blackjackStakeEdges[j]=down&&!blackjackStakeWas[j]','!pendingCardBet&&(cardGameInput||bjClick)&&cardWasSeated','Poker3D::BlackjackStake::adjust(blackjackOnlineWager,bjWallet->chips','Poker3D::BlackjackStake::canSelect(bjWallet->chips,blackjackOnlineWager)','bjClickLegal(BJB::Action::Deal)))placeCardBet(0,unsigned(blackjackOnlineWager))','BJHud::stakeControls(controls,blackjackOnlineWager,bjCap,"D",true)'):
 assert n in s,n
assert 'bjCanBet10' not in s and 'placeCardBet(0,10)' not in s
assert 'clock.pending() || !mayWager' in solo and 'Hud::stakeControls(controls,amount,cap,"D",true)' in solo
assert 'chips>Rules::maxBet || chips%2' in host and 'Rules::canFundInitial(available,chips)' in host
assert 'std::uint16_t chips' in wire
assert 'bjCurrentState.matches(a,bjClickedState)' in s and 'state.matches(*bjClick,bjClickedState)' in s and 'bjKeyFence.update' in s
assert 'details+=BJB::fallbackBetText(bjCanBet,blackjackOnlineWager,bjBetBlocked)' in s and 'std::uint64_t(state->round)<<16' in s
assert 'if(!bjButtonsReady||rulesOpen){BJB::draw(bjButtonsHud,BJB::Layout{}' in s and 'bjDisplayedSeat.reset()' in s
assert '2 to 1000'  in (r/'src/TableRules.h').read_text()
print('Actual solo + online adjustable stake, confirmed-seat/pending/modal gates, exact host range/wallet validation, existing packet and rules text PASS (source witness only)')
