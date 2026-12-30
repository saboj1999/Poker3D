from pathlib import Path
root=Path(__file__).resolve().parent.parent
main=(root/'src/main.cpp').read_text()
menu=(root/'src/InventoryMenu.h').read_text()
wallet=(root/'src/WalletHud.h').read_text()
reference=(root/'src/InventoryReference.h').read_text()
assert 'gameplayWalletMask' not in main and 'hideWallet' not in main
assert 'inventoryBalances);' in main and 'balances_=balances;' in menu
assert 'cardCash?std::optional{cardCash->chips}:std::nullopt,onlineItems.syncedTickets(),true);' in main
assert 'onlineWallet ? std::optional{onlineWallet->chips}:sharedStack,onlineItems.syncedTickets(),true);' in main
assert 'static_cast<unsigned>(holdem->soloPrizes().tickets()),true);' in main
assert 'Chips | Playing hand' not in wallet and 'presentationHidden' not in reference
assert 'Chips settling' not in (root/'src/BaccaratGame.h').read_text()
assert 'compactStats_.drawCompactStats(vp,stats_,balances_)' in menu
assert 'ghost,mouse,stats_,balances_,poker_?&*poker_:nullptr)' in menu
assert 'prizes->assign(i,selectedCell_)' in menu and 'p.move(local,loc(source),loc(destination))' in menu
print('Actual source entrypoints: confirmed wallet values unmasked, compact/full balances and untouched inventory operations PASS')
