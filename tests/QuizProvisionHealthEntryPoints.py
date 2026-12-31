"""Exact host startup receipt integration witness; no native/Steam claim."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'src/main.cpp').read_text()
assert s.count('QuizProvisionHealth::receipt(')==2
assert s.count('RQ::loadHostBank(&health)')==1
assert s.count('RI::Provision::fromEnvironment(&health)')==1
r=s[s.index('const auto provisionRecoveryHost='):s.index('const auto recoveryClock=')]
assert 'if(!recoveryProvisionAttempted)' in r and 'recoveryProvisionAttempted=true' in r
assert r.index('RQ::loadHostBank(&health)')<r.index('QuizProvisionHealth::authority(health,recoveryAuthority.available())')<r.index('QuizProvisionHealth::receipt')
i=s[s.index('const auto setRoomPolicy ='):s.index('impossibleUi.resetConnection();impossibleNotesHandoff=false;',s.index('const auto setRoomPolicy ='))]
assert 'if(room.isHost()){' in i
assert i.index('RI::Provision::fromEnvironment(&health)')<i.index('impossibleRoom.open(')<i.index('QuizProvisionHealth::authority(health,ready)')<i.index('QuizProvisionHealth::receipt')
assert i.index('QuizProvisionHealth::receipt')>i.index('QuizProvisionHealth::authority')
assert 'if(room.isHost())provisionRecoveryHost();' in s
assert 'if(soloInventory){\n                    provisionRecoveryHost();' in s
assert 'recoveryProvisionAttempted=false;recoveryIdentity={};impossibleRoom.reset();' in s
for filename in ('RecoveryQuizWireRuntime.h','ImpossibleWire.h'):
    text=(root/'src'/filename).read_text()
    assert 'QuizProvisionHealth' not in text and 'WHITE_HOUSE_QUIZ_PROVISION' not in text
print('Host-local receipt only: regular once per host room/solo authority, Impossible every host room, reset/reconnect existing, no receipt in wire headers PASS.')
