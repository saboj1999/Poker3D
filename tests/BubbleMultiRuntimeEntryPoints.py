"""Actual source entrypoint/fence invariants; does not claim native linkage."""
from pathlib import Path
root=Path(__file__).resolve().parent.parent
main=(root/'src/main.cpp').read_text()
walk=(root/'src/WalkController.h').read_text()
assert 'const bool bubbleMultiMode=mode=="--bubble-multi-solo"' in main
assert 'const bool bubbleMode=bubbleNativeSmoke||mode=="--bubble-craps-solo"||bubbleMultiMode' in main
assert 'bubbleOnline=steamEnabled&&casinoTravel&&!bubbleMode' in main
assert 'if(bubbleMultiMode&&bubbleMultiPreview&&holdem&&!netMode&&!titleLaunch&&!holdemTogether)' in main
assert 'if(bubbleMultiMode&&!crapsSolo)throw' in main
assert 'bubbleMultiVisual->load(*engine' in main and 'walk.bubbleMultiPreview=bubbleMultiPreview' in main
assert 'BubbleMultiPlacement::blocksCamera(id,true,eye,radius)' in main
assert 'if(bubbleMultiPreview && p.y<1.50f' in walk
assert '(!bubbleSolo || !bubbleSolo->busy())&&(!bubbleMulti||!bubbleMulti->busy())' in main
assert '(!crapsSolo||!crapsSolo->busy())&&(!bubbleMulti||!bubbleMulti->busy())' in main
assert 'crapsBusy|=bubbleMulti->busy();crapsCapture|=bubbleMultiCapture' in main
assert '(!bubbleMultiReleaseFence.pending()||bubbleMulti->active())&&!crapsBusy&&!crapsCapture' in main
assert 'if(vp.hasPointer()&&bubbleMultiRendered&&bubbleMultiHudRendered&&bubbleMultiHudRendered->matches(vp.width,vp.height)&&bubbleMultiRendered->ratio==ratio)' in main
assert 'if(!bubbleMultiHudRendered->blocks(p.x,p.y))ndc=' in main
assert 'if(bubbleMultiMode&&!roomHud.rulesPointerReady())throw' in main
assert 'modalAction=bubbleMultiHudRendered->modal(p.x,p.y)' in main
assert 'bubbleMultiHudRendered=bubbleMultiHudPending' in main
assert 'if(bubbleMultiCapture)inventory.suspendInput(native)' in main
assert 'const auto inputView=bubbleMultiRendered.value_or(relaxed)' in main
assert 'bubbleMultiReleaseFence.update(wasActive||bubbleMulti->consumeEnter(),focused,rawHeld)' in main
assert 'if (!bubbleMultiCapture && !seated && !doorLocksMovement) walk.step' in main
assert 'else if(bubbleMultiCapture || rulesCapture' in main
assert 'drawWithGameplayZoom(focus->lens);if(hudWidth>0&&hudHeight>0)bubbleMultiRendered=*focus' in main
assert 'if(bubbleMultiSavedCamera)camera=*bubbleMultiSavedCamera' in main
assert 'if(bubbleMultiSavedThird)thirdPerson=*bubbleMultiSavedThird' in main
assert 'POKER3D_BUBBLE_MULTI_V003_RUNTIME' not in main
assert 'POKER3D_BUBBLE_MULTI_V003_RUNTIME' in (root/'tools/New-PlaytestZip.ps1').read_text()
assert 'Poker3D::BubbleMultiSeatPose::visual(*bubbleMulti->seat())' in main
assert 'bubbleMultiSeatPose?Poker3D::Motion::Sit:motion' in main
assert 'avatarRoot,avatarYaw,avatarMotion,bubbleMultiSeatPose?0.f:jump.progress()' in main
assert 'if(!bubbleMultiSeatPose)cameraOffset' in main
assert 'bubbleMultiSavedYaw=hostYaw' in main and 'if(bubbleMultiSavedYaw)hostYaw=*bubbleMultiSavedYaw' in main
print('Private opt-in main actual scene/authority/walk/modal/pointer/exit and no public packager marker PASS')
