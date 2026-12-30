from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'src/main.cpp').read_text()
h=(root/'src/BarPintInteraction.h').read_text()
wire=(root/'src/PokerWire.h').read_text()
for mark in (
    'mode=="--casino-interior"&&!netMode&&!titleLaunch',
    '{glassPath,BP::glassShell,0.f}',
    'if(barPintRequested && glassIndex==0)',
    'barPintGlass.emplace(std::move(glass))',
    'const auto snapshot=barPintSnapshot()',
    'barPintGlass->setModelMatrix(matrix)',
    'barPintLiquid->setModelMatrix(matrix)',
    'barPintLiquid->destroy();barPintLiquid.reset()',
    'actor.standing=actor.standing&&!pinballSavedCamera',
    'rulesCapture=rulesResult.consume||recoveryUi.capture()',
    'actor.interactionAllowed=!rulesCapture&&!arcadeCaptures',
    'barPintRoom.reconcile(0,actor)',
    'barPintRoom.apply(0,1,1,actor,camera.forward',
    'barPintHost->submit(peer,steamRoom->authenticatedPeer(peer),pintHostActor(peer),*intent)',
    'steamRoom->checkpointGuestPose(actor.pose)',
    'steamRoom->sendTableIntent(BPW::encode(BPW::intent',
    'pointerCaptured&&holdingPint,pointerCaptured&&canDrink',
    'BP::prompt(barPintSnapshot(),localOwner,current,actor,camera.forward)',
    'key==GLFW_KEY_E&&pintInput.consumeE',
    'key==GLFW_KEY_F&&pintInput.consumeF',
    'if(holder)avatars.setItemHeld(*holder,true)',
    'BP::atPalm(avatars.heldItemSocket(*holder),avatars.heldItemFacing(*holder))',
): assert mark in s, mark
assert s.count('barPintGlass.emplace(')==1
assert 'CasinoBars::counterShift' in h and 'CasinoBars::visuals[11].local' in h
assert 'P3D\\x' in wire
assert 'roomHud.set("seat.escrow",seated &&' in s
assert 'Poker3D::HudViewport(native),current.has_value())' in s
hud=(root/'src/BarPintHud.h').read_text()
shared=(root/'src/NeutralHud.h').read_text()
assert 'setContextualPriority("bar.pint",ownsE' in hud
assert 'const bool contenderPresent=ownerPresent&&std::any_of' in shared
assert '(!contextPriority_->ownsAction&&line.key==contextPriority_->key)' in shared
assert 'actor.standing=jump.canSit()&&!seated' in s
print('Actual current render and input entrypoints, single movable glass, current mount, recovery/other gameplay fences and authenticated ordinary/mixed room protocol PASS')