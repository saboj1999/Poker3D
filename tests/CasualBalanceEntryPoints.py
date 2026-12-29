from pathlib import Path
root=Path(__file__).resolve().parent.parent
main=(root/'src/main.cpp').read_text()
begin=main.index('const auto gameplayWalletMask=')
end=main.index('const auto tickInventory=',begin)
gate=main[begin:end]
for needle in ('PokerPresentation::hideWallet','BlackjackPresentation::hideWallet','BaccaratPresentation::hideWallet','game->resultPresentationPending()','holdem && seated && holdem->resultRevealing()','station.ui.seated && station.resultWagersPending'):
 assert needle in gate,needle
assert 'inventoryBalances,gameplayWalletMask());' in main
assert main.count('true,gameplayWalletMask());')>=3
assert 'soloInventory,gameplayWalletMask());' in main
menu=(root/'src/InventoryMenu.h').read_text()
assert 'balances_=balances.forPresentation(hideGameBalances)' in menu
assert 'compactStats_.drawCompactStats(vp,stats_,balances_)' in menu
assert 'ghost,mouse,stats_,balances_,poker_?&*poker_:nullptr)' in menu
assert 'prizes->assign(i,selectedCell_)' in menu and 'p.move(local,loc(source),loc(destination))' in menu
print('Actual source entrypoints shared mask, compact/full balances and untouched inventory operations PASS')
