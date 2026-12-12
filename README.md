# mod-ah-bot-sellers-only

An [AzerothCore](https://www.azerothcore.org) module that stops players from posting auctions, so
only [AH Bot Plus](https://github.com/NathanHandley/mod-ah-bot-plus) (`mod-ah-bot-plus`) stocks the
auction house.

## How it works

The module drops the client's "post auction" request (`CMSG_AUCTION_SELL_ITEM`) before the core
handles it. AH Bot Plus adds its auctions directly, not through that request, so it keeps listing
as before.

- **Blocked:** a player posting an auction. The item stays in the bag and no deposit is taken.
  The auction window gets an error and the player gets a chat message, at most once every
  5 seconds per player, so bulk-posting addons do not flood the chat.
- **Still works:** browsing, searching, bidding, buyout, cancelling your own existing auctions
  and collecting auction mail.
- **Not touched:** anything outside the auction house. Trade and mail, including
  cash-on-delivery, work as before.

Player auctions that exist when the module is turned on are left alone. They sell or expire
normally and the usual mail goes out.

The Auctions tab stays visible in the client; the module cannot hide it. A post attempt from
there simply fails with the error and the chat message.

### AH Bot Plus buyer

The AH Bot Plus buyer never buys auctions owned by its own characters. With players unable to
post, it finds nothing to buy once the old player auctions are gone. You can leave it on or turn
it off in `mod_ahbot.conf`; the module does not change it.

## Installation

1. Clone this repository into the `modules/` directory of your AzerothCore source tree.
2. Re-run CMake and build the worldserver.
3. Copy `conf/mod_ah_bot_sellers_only.conf.dist` to your config directory as
   `mod_ah_bot_sellers_only.conf` (CMake also installs it) and adjust the options.

No database changes are required. Once the module is built in, posting is blocked by default.

## Configuration

All three options are applied by `.reload config`, without a restart.

| Option | Default | Description |
| --- | --- | --- |
| `AhBotSellersOnly.Enable` | `1` | Block players from posting auctions. |
| `AhBotSellersOnly.ExemptSecurityLevel` | `0` | Accounts at or above this security level may still post (1 moderator, 2 game master, 3 administrator). `0` exempts nobody. |
| `AhBotSellersOnly.Message` | `"Players cannot post auctions on this realm."` | Chat message shown on a blocked post. Empty (`""`) sends no chat message; the auction window still gets its error. |

## License

Released under the [MIT license](LICENSE).
