from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'src/main.cpp').read_text()
for marker in (
 'TableFocus::pokerOverview(!rulesCapture,cardView,handOrbit,renderedFov,baseFov)',
 'TableFocus::pokerOverview(controls,targetPeek>0.f,thirdPerson,renderedFov,baseFov)',
 'if(bjSeat)playFov=Poker3D::TableFocus::apply',
 'else if(blackjackEngaged)',
 'Poker3D::TableFocus::Game::Chess,chessOrigin,root',
 'rouletteCinematic.composeFitted(seatView',
 'rouletteCinematic.matchesDrawn(t,unsigned(rouletteSeat)',
 'rouletteCinematic.noteDrawn(rouletteCinematic.canPick(wheelView)',
 'if(crapsSolo && crapsSolo->active() && crapsSolo->stand() && renderedFov<baseFov',
 'bubbleSolo&&bubbleSolo->active())bubbleFocusSeat=bubbleSolo->seat()',
 'bubbleOnline&&bubbleState&&bubbleState->stand<4',
 'freshClick&&bubbleSolo->active()&&near&&glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)!=GLFW_PRESS',
 'allowed&&freshClick&&engaged&&near&&glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)!=GLFW_PRESS',
 'drawWithGameplayZoom(tableFov);camera=relaxed;',
 'engine->drawWithViewFieldOfView(tableFov);camera=relaxed;',
): assert marker in s,marker
# Existing accepted input, per-game holds and peeks remain distinct; never change host or wallet.
assert 'CardLook::Peek::None' in s and 'pick(native,camera,chessFov)' in s
assert 'freshClick=click&&!bubbleClickWas;bubbleClickWas=click' in s
print('Actual main source confirmed-seat/standing, hold-only/peeks, draw-pick lens and physical click fence entrypoints PASS')
