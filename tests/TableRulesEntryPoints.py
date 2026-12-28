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
# Pinball's dedicated renderers own the cabinet HUD, not a card-table Rules panel.
pin_online=s.index('if(pinballPreview && pinballVisual && pinballOnlineRequested && steamRoom && inRoom)')
pin_solo=s.index('if(pinballPreview && pinballVisual && !pinballOnlineRequested)')
assert pin_online<pin_solo
online=s[pin_online:pin_solo]
solo=s[pin_solo:s.index('const bool slotSoloAvailable=',pin_solo)]
assert 'free=inside && !rulesCapture' in online and 'steamRoom->tick(' in online
assert 'eligible=!rulesCapture' in solo and '!netMode && !titleLaunch' in solo
assert 'doorTravel.busy() || pinballSavedCamera.has_value()' in s
assert 'permitted=!pinballOwnsModal' in s
pin_draw='roomHud.draw(viewport.width,viewport.height,true)'
pin_fixture=s[s.index('if(pinballSteamSmoke) {'):s.index('if(pinballNativeSmoke) {',s.index('if(pinballSteamSmoke) {'))]
assert online.count(pin_draw)==solo.count(pin_draw)==pin_fixture.count(pin_draw)==1 and s.count(pin_draw)==3
bubble_fixture=s[s.index('if(bubbleNativeSmoke) {'):s.index('std::array<std::uint32_t,6> crapsDiceMeshes')]
bubble_draw='roomHud.draw(vp.width,vp.height,true)'
assert s.count(bubble_draw)==bubble_fixture.count(bubble_draw)==1
assert s.count('drawRules();')==s.count('roomHud.draw(')-s.count(pin_draw)-s.count(bubble_draw)
assert 'menuBlocks |= rulesCapture' not in s and 'menuBlocks|=rulesCapture' not in s
print('Table Rules main source entry points verified: all local/online confirmed seat modes, gates before actions, draw hooks, unmodified slot modal and timer/host calls.')
