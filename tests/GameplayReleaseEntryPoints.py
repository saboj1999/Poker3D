"""Exact main integration audit (not native GLFW execution)."""
from pathlib import Path
main=(Path(__file__).resolve().parents[1]/'src/main.cpp').read_text()
checks=[
 'Poker3D::GameplayReleaseFence gameplayReleaseFence;',
 'const bool sharedGameplayReady=gameplayReleaseFence.sample(inRoom,',
 'glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE,',
 'menus.active(),\n#else\n                false,',
 'for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)',
 'for(int b=GLFW_MOUSE_BUTTON_1;b<=GLFW_MOUSE_BUTTON_LAST;++b)',
 'return inRoom&&!sharedGameplayReady',
 'const auto gameplayKey=[&](int key){return sharedGameplayBlocked()||rulesCapture||arcadeCaptures||',
 'const auto gameplayMouse=[&](int button){return (sharedGameplayBlocked()||rulesCapture||arcadeCaptures||',
 'glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE && !rulesCapture && !arcadeCaptures) && !sharedGameplayBlocked();',
 'else if(sharedGameplayBlocked() || bubbleMultiCapture || rulesCapture || doorLocksMovement',
 'auto action=menus.tick(native,',
 'const bool pokerLeaveKey=gameplayKey(GLFW_KEY_L)==GLFW_PRESS;',
 'const bool seatPressed = !crapsBusy && !crapsCapture && inside && !doorOwnsE && pressed(GLFW_KEY_E)',
 'gameplayKey(GLFW_KEY_H)==GLFW_PRESS,',
 'gameplayKey(GLFW_KEY_K)==GLFW_PRESS',
 'const bool blackjackB=blackjackSmoke ?',
 'const bool rawSlotE=slotNativeSmoke?',
 'return gameplayKey(key)==GLFW_PRESS;',
 'const bool escape=cardGuestSmoke ?',
 'holdem->tick(holdemSmoke?.125f:step,pressed,',
 'const bool cardGameInput=tableInput && cardFocused && !menuBlocks',
 'const bool inputReady=!sharedGameplayBlocked() && !rulesCapture && focused && !menuBlocks;',
 'const bool panelInput=!sharedGameplayBlocked() && tableInput && focused && !menuBlocks && !closedPanel;',
 'if(!panelInput) baccaratGame->suspendPanel(native,gameplayReleaseFence.rearmed()&&tableInput&&focused&&!menuBlocks&&!closedPanel);',
 'engine->update(!sharedGameplayBlocked() && current && controls',
 'engine->update(!sharedGameplayBlocked() && bool(seatAt)',
 'engine->update(!sharedGameplayBlocked() && tableInput && !blackjackEngaged',
 'const bool gameCursor=!sharedGameplayBlocked() && !rulesCapture',
 'zoomInput.update(allowed&&!sharedGameplayBlocked()&&!rulesCapture,ordinary)',
]
for c in checks:assert c in main,c
assert main.index('gameplayReleaseFence.sample(inRoom,')<main.index('const auto gameplayKey=[&]')<main.index('auto action=menus.tick(native,')
# Separate owners are untouched: dedicated native modal raw controls,
# direct pause/menu controls, only subgame common key/mouse adapter fenced.
print(len(checks)+2,'exact entry-point witnesses PASS; early capture, common key/mouse, next hand, title/menu separate, ongoing clocks')
