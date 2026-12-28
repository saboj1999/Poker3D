"""Static wiring witness: actual main gameplay input paths, not a native build."""
from pathlib import Path
s=(Path(__file__).parent.parent/'src/main.cpp').read_text()
p=s.index('const auto rulesResult=tableRules.update')
assert p<s.index('const auto gameplayKey=')<s.index('const bool escape=cardGuestSmoke')
for needle in (
 'if(crapsSolo && crapsSolo->active() && crapsSolo->stand())return TR::Seat{TR::Game::Craps',
 'rawRulesKey(GLFW_KEY_F7)||(sharedCrapsRules&&rawRulesKey(GLFW_KEY_R))',
 '(!rulesCapture || (sharedCrapsRules&&crapsSolo->active()))',
 '!sharedCrapsRules&&keyDown(GLFW_KEY_R)',
 'return gameplayKey(key)==GLFW_PRESS;',
 'if(chessOwn && !chessPending)return TR::Seat{TR::Game::Chess',
 'if(cardTableRoom && cardWasSeated && !localCardPending)if(const auto own=cardSeatFor(localSlot))',
 'if(blackjackSolo[blackjackTable].ui.seated)return TR::Seat{TR::Game::Blackjack',
 'if(soloBaccaratActive())return TR::Seat{TR::Game::Baccarat',
 'if(rouletteSeat>=0)return TR::Seat{TR::Game::Roulette',
 'if(seated&&!pendingSeat)',
 'rulesCapture?GLFW_RELEASE:glfwGetKey(native,key)',
 'rulesCapture?GLFW_RELEASE:glfwGetMouseButton(native,button)',
 'const bool controls=!rulesCapture && chessAllowed',
 'const bool inputReady=!rulesCapture && focused && !menuBlocks;',
 'seated && !menuBlocks && !rulesCapture,seated,',
 'const bool controls=tableSeated && !pendingSeat && !menuBlocks && !rulesCapture;',
 'inventoryAllowed&&!rulesCapture,now,allowClosedGameplay&&!rulesCapture,fixture',
 'const bool slotModalFree=!menuBlocks && !inventory.active()',
 'const bool eligible=!rulesCapture && inside && inventoryAllowed && allowClosedGameplay && !inventory.active()',
 'compactPoker&&inventoryAllowed&&!rulesOpen',
 'game->advance(baccaratNow,baccaratWallet);',
 'holdem->tick(step,pressed,',
 'view->tick(glm::clamp(dt,0.f,.05f),pressed,controls,tableSeated,inside)',
 'updatePokerAutoStart();','publishTable();'):
 assert needle in s,needle
assert s.count('const bool tableInput=!rulesCapture && Poker3D::RouletteInventoryInput::ownsTableInput(')==3
assert s.count('drawRules();')==s.count('roomHud.draw(')
assert 'menuBlocks |= rulesCapture' not in s and 'menuBlocks|=rulesCapture' not in s
print('Table Rules main source entry points verified: all local/online confirmed seat modes, gates before actions, draw hooks, unmodified slot modal and timer/host calls.')
