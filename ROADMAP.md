# Poker3D roadmap

**Pitch:** A private poker night in a 3D room that’s as much about hanging out with friends as playing cards. Four human seats, one automated dealer, one good table. Texas Hold’em is the proposed first variant; confirm it against the existing poker-logic repo before choosing the integration.

**Play chips only.** Everyone gets free session chips. Refill or return them between hands; they reset with the room. No real-money purchases, payouts, redemption, transfers, or persistent economy.

## 1. Make the room feel good

- Graybox one cozy backroom: an oval felt table under a warm pendant, four chairs with clear views of the board and pot, and a dealer station. A sideboard for props and a clear route around the chairs leave room for walking later. Keep the room small enough to recognize everyone at a glance.
- Start with seated cameras and a readable turn indicator, hand, pot, stack count, and action controls. Test from all four seats before polishing. Make the board readable without forcing camera movement.
- Build the graybox as a portable authored Caldera scene with stable seat, dealer, prop, and camera anchors. Include placeholder assets so a new contributor can open it without building or editing Caldera itself.

## 2. Play a whole hand locally

- Review the separate poker-logic repo’s license, rules coverage, and interfaces before importing anything. Reuse it behind a small game-owned adapter if it fits; keep rules, rendering, and networking separate.
- Automate the dealer. Play from seating through dealing, betting rounds, showdown, payout, and the next hand, with a headless rules check covering folds, ties, and all-ins/side pots before friend playtesting.
- Start with a simple UI and placeholders. A playable loop matters more than animated shuffling or perfect card art.

## 3. Get friends around the same table

- Start with invite-only peer-to-peer sessions, one player hosting and friends joining. Reuse Caldera’s proven friend-playtest transport where practical. Prove host plus one guest on separate machines, then fill all four seats.
- The host owns the deck, deals, turn order, actions, chip balances, and payouts. Guests send action requests, not state changes. Send each guest only their own hidden cards plus public table state. The host is trusted in this friends-only version and can technically inspect the deck; competitive anti-cheat isn’t a first-release goal.
- Let people join or rejoin a seat between hands. A disconnected player gets a short grace period then checks if legal or folds; host departure ends the session cleanly for now. Defer host migration and public matchmaking.
- First friend-playtest pass: four players complete multiple consecutive hands, agree on the public pot/stack results, never receive another guest’s unrevealed cards, and recover from one guest disconnect without wedging the table.

## 4. Give the room a personality

- Mouse-look stays captured while walking or seated so players can use props from their chairs. Only explicit View Cards mode while seated releases the cursor for card and betting controls. Exiting that mode restores mouse-look.
- **Walking:** Add optional stand/walk/sit between hands after the seated loop works. Mid-hand, stay seated or fold explicitly before leaving. A seated player never needs to get up to play or refill fake chips.
- **First props:** A squeaky rubber duck you can toss, a tiny “objection” bell, a fold flag that pops up from your seat, and a paper-airplane dispenser. Start with the duck and bell as the cheapest test of shared comedy.
- Props are cosmetic. Use host-approved spawn/throw events with cooldowns and automatic cleanup. Don’t let props change cards or chip balances, block controls, or flood the room with noise. Add a mute setting for gag sounds.

## Later: cashier, audio, and gag rewards

- **Cashier booth:** Between hands, let players visit a booth to trade table chips for pretend cash, or trade play cash for chips. Start with session-only balances. Nothing can be bought with, paid out as, or redeemed for real money.
- **Audio design:** Give the room a cohesive sound pass: ambience, footsteps, seating, cards, chip stacks and tosses, HUD cues, booths, and gag items.
- **Prize booth:** A separate arcade-style redemption counter for earn-only tickets and silly in-game items. See the staged plan below.

### Prize booth rollout

1. **Prop first.** Draft the booth as a static model with a ticket slot, a pickup tray, and simple display prizes. Pick a spot and add a fitted static hitbox after the design is approved; no economy or interaction code in the art pass.
2. **Player inventory and awards.** Start with session-only ticket balances and item stacks, owned by the multiplayer host and keyed to the player rather than the occupied stool. On a completed hand, grant each eligible player one participation ticket and a small bonus to genuine pot winners; folded players still participated, uncalled returns are not wins, and aborted hands grant nothing. Exact amounts are tuning values. Record each award once per hand/player even if messages repeat or players reconnect. Keep tickets separate from pretend cash and poker chips. No real-money purchases, cash-outs, or trading. The inventory data can ship before [CAL-123](http://localhost:4200/apps/deck/board/2/card/128); a player-facing inventory panel can reuse it once available.
3. **Catalog-driven shop.** Open a modal redemption menu via CAL-123 and use the same presentation pattern for inventory. Store each item as data: stable ID, display name, description, icon/model references, ticket price, stack limit, and an optional behavior ID from a reviewed game-side registry. Do not encode new gameplay behavior in catalog data or put one branch per item into the menu. The host validates the booth interaction, item, price, balance and stack space, then deducts tickets and grants the item atomically. Duplicate requests must not charge twice.
4. **First playable pass.** Earn tickets over one hand, open the booth between hands, and buy one item. Verify balance and inventory on host/client and reject invalid, duplicate, or unaffordable requests without side effects. Start with a squeaky duck, novelty glasses and a wind-up chatterbox (ownership and a simple use action first); add more catalog rows without menu changes. Persistence, trading, random prizes, and an elaborate economy are out of scope.

## How we’ll build and document it

Poker3D owns the room, game rules adapter, table UI, and session behavior. Keep Caldera pinned to the SDK revision that runs the sample; file reusable engine gaps on the Caldera board and game-specific work on the Poker3D board. Jake and Spot can pair on the layout and playtests; agents can take bounded jobs such as placeholder props, fixtures, and build docs. First tickets after settling the roadmap: room graybox, poker-logic adapter, and two-machine host/join.

This roadmap was drafted with Spot (OpenAI) from Jake’s design brief. For future AI-assisted changes, record what the assistant contributed, what a person chose or reviewed, and how to verify or reproduce the result. Keep useful prompts, decisions and asset-generation recipes in the repo alongside editable sources, with tool/model and licenses when known. Don’t publish credentials, private chat, or personal data. The goal is for someone else to understand the choices, swap assets, change rules and build the game without needing the original assistant session.
