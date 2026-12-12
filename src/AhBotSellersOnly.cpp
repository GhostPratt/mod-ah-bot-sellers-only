/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Affero General Public License as published by the
 * Free Software Foundation; either version 3 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AuctionHouseMgr.h"
#include "Chat.h"
#include "Config.h"
#include "GameTime.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <unordered_map>

namespace
{
    // How often one player is told in chat why the post failed. Auction addons
    // post many items in a row; the error result still goes out for each one.
    constexpr Milliseconds MessageCooldown = 5s;

    // All of this is read and written on the world thread only:
    // CMSG_AUCTION_SELL_ITEM is a thread-unsafe opcode and config (re)loads run
    // there too. CanPacketReceive itself also runs on map threads, so nothing
    // here may be touched before the opcode check.
    bool enabled = true;
    uint32 exemptSecurityLevel = 0;
    std::string message = "Players cannot post auctions on this realm.";
    std::unordered_map<ObjectGuid::LowType, Milliseconds> lastMessageTime;
}

class AhBotSellersOnlyWorldScript : public WorldScript
{
public:
    AhBotSellersOnlyWorldScript() : WorldScript("AhBotSellersOnlyWorldScript") { }

    void OnAfterConfigLoad(bool /*reload*/) override
    {
        enabled = sConfigMgr->GetOption<bool>("AhBotSellersOnly.Enable", true);
        exemptSecurityLevel = sConfigMgr->GetOption<uint32>("AhBotSellersOnly.ExemptSecurityLevel", 0);
        message = sConfigMgr->GetOption<std::string>("AhBotSellersOnly.Message", "Players cannot post auctions on this realm.");
    }
};

class AhBotSellersOnlyServerScript : public ServerScript
{
public:
    AhBotSellersOnlyServerScript()
        : ServerScript("AhBotSellersOnlyServerScript", { SERVERHOOK_CAN_PACKET_RECEIVE }) { }

    bool CanPacketReceive(WorldSession* session, WorldPacket const& packet) override
    {
        if (packet.GetOpcode() != CMSG_AUCTION_SELL_ITEM)
            return true;

        if (!enabled || !session)
            return true;

        if (exemptSecurityLevel != 0 && uint32(session->GetSecurity()) >= exemptSecurityLevel)
            return true;

        if (!message.empty())
        {
            if (Player* player = session->GetPlayer())
            {
                Milliseconds now = GameTime::GetGameTimeMS();
                auto itr = lastMessageTime.find(player->GetGUID().GetCounter());
                if (itr == lastMessageTime.end())
                {
                    ChatHandler(session).SendSysMessage(message);
                    lastMessageTime.emplace(player->GetGUID().GetCounter(), now);
                }
                else if (now - itr->second >= MessageCooldown)
                {
                    ChatHandler(session).SendSysMessage(message);
                    itr->second = now;
                }
            }
        }

        // Same answer the core gives for its trial account restriction. Without
        // it the auction window keeps waiting for a result. The handler never
        // runs, so the item stays in the bag and no deposit is taken.
        session->SendAuctionCommandResult(0, AUCTION_SELL_ITEM, ERR_AUCTION_RESTRICTED_ACCOUNT);
        return false;
    }
};

void AddAhBotSellersOnlyScripts()
{
    new AhBotSellersOnlyWorldScript();
    new AhBotSellersOnlyServerScript();
}
