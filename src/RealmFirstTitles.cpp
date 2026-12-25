/*
 * AzerothCore Module: mod-realm-first-titles
 * Author: AlsoNotMehh
 * License: GNU AGPL v3
 */

#include "RealmFirstTitles.h"
#include "AchievementMgr.h"
#include "AchievementScript.h"
#include "Chat.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerScript.h"
#include "PlayerbotAIConfig.h"
#include "RandomPlayerbotMgr.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldScript.h"
#include "WorldSession.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// mod-forever-journal's Sync copies achievements between an account's characters; a copy is not this character's own deed.
#if __has_include("JournalTofuSync.h")
#include "JournalTofuSync.h"
#define TOFU_REALM_FIRST_HAS_JOURNAL_SYNC 1
#endif

using namespace Acore::ChatCommands;

namespace
{
enum class RewardGroup : uint8
{
    BlizzlikeRaid,
    RestoredBeta,
    LightOfDawnFallback
};

struct RealmFirstTitleReward
{
    uint32 AchievementId;
    uint32 TitleId;
    RewardGroup Group;
    char const* Label;
};

std::array<RealmFirstTitleReward, 43> constexpr RealmFirstTitleRewards =
{{
    // Blizzlike Wrath realm-first raid titles.
    { 456,  139, RewardGroup::BlizzlikeRaid,        "Obsidian Slayer" },
    { 1400, 120, RewardGroup::BlizzlikeRaid,        "The Magic Seeker" },
    { 1402, 122, RewardGroup::BlizzlikeRaid,        "Conqueror of Naxxramas" },
    { 3117, 158, RewardGroup::BlizzlikeRaid,        "Death's Demise" },
    { 3259, 159, RewardGroup::BlizzlikeRaid,        "The Celestial Defender" },
    { 4078, 170, RewardGroup::BlizzlikeRaid,        "Grand Crusader" },

    // The realm-first Lich King achievement had no unique title in live 3.3.5.
    // This optional fallback grants a title only if explicitly enabled.
    // Tofu: custom title 186 (tofu_2026_11_19_06_custom_titles.sql), not stock 173 The Light of Dawn, which achievement 4584
    // also grants: a title shared with another achievement would be removed at login from a character that lacks 4576.
    { 4576, 186, RewardGroup::LightOfDawnFallback,  "The Lichbane" },

    // Restored Level 80 Classes, Races, and Grand Master Profession Realm First titles.
    { 457,  85,  RewardGroup::RestoredBeta,         "The Supreme" },
    { 458,  95,  RewardGroup::RestoredBeta,         "The Nightslayer" },
    { 459,  94,  RewardGroup::RestoredBeta,         "The Dreadnaught" },
    { 460,  93,  RewardGroup::RestoredBeta,         "The Arcanist" },
    { 461,  92,  RewardGroup::RestoredBeta,         "The Scourgeborne" },
    { 462,  91,  RewardGroup::RestoredBeta,         "The Beaststalker" },
    { 463,  90,  RewardGroup::RestoredBeta,         "The Doomcaller" },
    { 464,  89,  RewardGroup::RestoredBeta,         "The Devout" },
    // Tofu: custom title 184, not stock 156 Crusader, which Argent Tournament achievements 2816 and 2817 also grant.
    { 465,  184, RewardGroup::RestoredBeta,         "The Lightsworn" },
    { 466,  87,  RewardGroup::RestoredBeta,         "The Dreamwalker" },
    { 467,  86,  RewardGroup::RestoredBeta,         "The Stormcaller" },
    // Tofu: custom title 185, not stock 113 of Gnomeregan, which Argent Tournament achievement 2762 also grants.
    { 1404, 185, RewardGroup::RestoredBeta,         "of the Gnomefolk" },
    { 1405, 110, RewardGroup::RestoredBeta,         "of the Sin'dorei" },
    { 1406, 111, RewardGroup::RestoredBeta,         "of the Draenei" },
    { 1407, 112, RewardGroup::RestoredBeta,         "of the Bronzebeard" },
    { 1408, 114, RewardGroup::RestoredBeta,         "of the Human Kingdoms" },
    { 1409, 115, RewardGroup::RestoredBeta,         "of the Kaldorei" },
    { 1410, 116, RewardGroup::RestoredBeta,         "of the Orcish Clans" },
    { 1411, 117, RewardGroup::RestoredBeta,         "of the Shu'halo" },
    { 1412, 118, RewardGroup::RestoredBeta,         "of the Darkspear" },
    { 1413, 119, RewardGroup::RestoredBeta,         "of the Forsaken" },
    { 1414, 97,  RewardGroup::RestoredBeta,         "Grand Master Blacksmith" },
    { 1415, 96,  RewardGroup::RestoredBeta,         "Grand Master Alchemist" },
    { 1416, 98,  RewardGroup::RestoredBeta,         "Iron Chef" },
    { 1417, 99,  RewardGroup::RestoredBeta,         "Grand Master Enchanter" },
    { 1418, 100, RewardGroup::RestoredBeta,         "Grand Master Engineer" },
    { 1419, 101, RewardGroup::RestoredBeta,         "Doctor" },
    { 1420, 102, RewardGroup::RestoredBeta,         "Grand Master Angler" },
    { 1421, 103, RewardGroup::RestoredBeta,         "Grand Master Herbalist" },
    { 1422, 104, RewardGroup::RestoredBeta,         "Grand Master Scribe" },
    { 1423, 105, RewardGroup::RestoredBeta,         "Grand Master Jewelcrafter" },
    { 1424, 106, RewardGroup::RestoredBeta,         "Grand Master Leatherworker" },
    { 1425, 107, RewardGroup::RestoredBeta,         "Grand Master Miner" },
    { 1426, 108, RewardGroup::RestoredBeta,         "Grand Master Skinner" },
    { 1427, 109, RewardGroup::RestoredBeta,         "Grand Master Tailor" },
    { 1463, 123, RewardGroup::RestoredBeta,         "Hero of Northrend" },
}};

struct RealmFirstTitleSettings
{
    bool Enabled = true;
    bool GrantBlizzlikeRaidTitles = true;
    bool GrantRestoredBetaTitles = true;
    bool GrantLightOfDawnFallback = false;
    bool RequireCanonicalFirstHolder = true;
    bool SyncOnLogin = true;
    bool RepairOnStartup = true;
    bool AnnounceGrantedTitles = true;
    bool AutoSetCurrentTitle = true;
    bool AuditRepairOfflineCharacters = true;
    bool PreventGMAchievements = true;
    bool PreventBotAchievements = true;
    bool AllowPlayerOptOut = false;
    bool EveryoneCanEarn = false;
    bool RecheckOnLogin = false;
    bool RevokeOnChange = false;
    uint32 AuditOutputLimit = 25;
    uint32 ReportOutputLimit = 50;
};

RealmFirstTitleSettings Settings;

bool IsGMPlayer(Player const* player)
{
    if (!player)
        return false;

    if (player->IsGameMaster())
        return true;

    if (player->GetSession() && player->GetSession()->GetSecurity() > SEC_PLAYER)
        return true;

    return false;
}

// Tofu: random and addclass bots live on the playerbots random-bot accounts; altbots live on real player accounts and are not excluded.
bool IsExcludedBotAccount(uint32 accountId)
{
    if (!Settings.PreventBotAchievements || !accountId)
        return false;

    return sPlayerbotAIConfig.IsInRandomAccountList(accountId) || sRandomPlayerbotMgr.IsAddClassAccount(accountId);
}

bool IsExcludedBot(Player const* player)
{
    if (!player || !player->GetSession())
        return false;

    return IsExcludedBotAccount(player->GetSession()->GetAccountId());
}

// Tofu: a player may opt the character out of earning new Realm Firsts (.realmfirst optout on). The choice is the
// player setting "mod-realm-first-titles" index 0 (1 = opted out); the core deletes it with the character. Realm
// Firsts the character already holds are kept.
constexpr char OPT_OUT_SETTING_SOURCE[] = "mod-realm-first-titles";
constexpr uint8 OPT_OUT_SETTING_INDEX = 0;

bool IsOptedOut(Player* player)
{
    if (!Settings.AllowPlayerOptOut || !player)
        return false;

    return player->GetPlayerSetting(OPT_OUT_SETTING_SOURCE, OPT_OUT_SETTING_INDEX).value != 0;
}

bool IsRewardEnabled(RealmFirstTitleReward const& reward)
{
    switch (reward.Group)
    {
        case RewardGroup::BlizzlikeRaid:
            return Settings.GrantBlizzlikeRaidTitles;
        case RewardGroup::RestoredBeta:
            return Settings.GrantRestoredBetaTitles;
        case RewardGroup::LightOfDawnFallback:
            return Settings.GrantLightOfDawnFallback;
    }

    return false;
}

RealmFirstTitleReward const* GetRewardForAchievement(uint32 achievementId)
{
    if (!Settings.Enabled)
        return nullptr;

    auto itr = std::find_if(RealmFirstTitleRewards.begin(), RealmFirstTitleRewards.end(), [achievementId](RealmFirstTitleReward const& reward)
    {
        return reward.AchievementId == achievementId && IsRewardEnabled(reward);
    });

    return itr != RealmFirstTitleRewards.end() ? &*itr : nullptr;
}

bool IsRealmFirstAchievement(AchievementEntry const* achievement)
{
    if (!achievement)
        return false;

    if (achievement->flags & (ACHIEVEMENT_FLAG_REALM_FIRST_KILL | ACHIEVEMENT_FLAG_REALM_FIRST_REACH))
        return true;

    return GetRewardForAchievement(achievement->ID) != nullptr;
}

std::vector<RealmFirstTitleReward const*> GetActiveRewards()
{
    std::vector<RealmFirstTitleReward const*> rewards;
    if (!Settings.Enabled)
        return rewards;

    for (RealmFirstTitleReward const& reward : RealmFirstTitleRewards)
        if (IsRewardEnabled(reward))
            rewards.push_back(&reward);

    return rewards;
}

std::string BuildActiveAchievementCsv()
{
    std::ostringstream stream;
    bool first = true;

    for (RealmFirstTitleReward const* reward : GetActiveRewards())
    {
        if (!first)
            stream << ',';

        stream << reward->AchievementId;
        first = false;
    }

    return stream.str();
}

char const* GetTitleName(CharTitlesEntry const* title, Player const* player)
{
    if (!title || !player)
        return "";

    LocaleConstant locale = player->GetSession() ? player->GetSession()->GetSessionDbLocaleIndex() : LOCALE_enUS;
    char const* name = player->getGender() == GENDER_FEMALE ? title->nameFemale[locale] : title->nameMale[locale];
    if (!name || !*name)
        name = player->getGender() == GENDER_FEMALE ? title->nameFemale[LOCALE_enUS] : title->nameMale[LOCALE_enUS];

    return name ? name : "";
}

std::optional<ObjectGuid::LowType> GetCanonicalRealmFirstHolderGuid(uint32 achievementId)
{
    QueryResult result = CharacterDatabase.Query(
        "SELECT `guid` FROM `character_achievement` "
        "WHERE `achievement` = {} "
        "ORDER BY `date` ASC, `guid` ASC LIMIT 1",
        achievementId);

    if (!result)
        return std::nullopt;

    return result->Fetch()[0].Get<uint32>();
}

bool IsCanonicalRealmFirstHolder(ObjectGuid::LowType guid, uint32 achievementId)
{
    std::optional<ObjectGuid::LowType> canonicalGuid = GetCanonicalRealmFirstHolderGuid(achievementId);
    return canonicalGuid && *canonicalGuid == guid;
}

bool RemoveRealmFirstTitle(Player* player, RealmFirstTitleReward const& reward)
{
    if (!player)
        return false;

    CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward.TitleId);
    if (!title || !player->HasTitle(title))
        return false;

    player->SetTitle(title, true);
    LOG_INFO("module.realmfirsttitles", "Removed title {} ({}) from {} because this character is not eligible for achievement {}.",
        reward.TitleId, reward.Label, player->GetName(), reward.AchievementId);
    return true;
}

bool EnsureRealmFirstTitle(Player* player, RealmFirstTitleReward const& reward, bool announce)
{
    if (!player || !Settings.Enabled)
        return false;

    AchievementEntry const* achievement = sAchievementStore.LookupEntry(reward.AchievementId);
    if (!achievement)
        return false;

    CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward.TitleId);
    if (!title)
    {
        LOG_WARN("module.realmfirsttitles", "RealmFirstTitles: missing CharTitles.dbc entry {} for achievement {} ({}).",
            reward.TitleId, reward.AchievementId, reward.Label);
        return false;
    }

    if (IsExcludedBot(player))
    {
        RemoveRealmFirstTitle(player, reward);
        return false;
    }

    bool const hasAchieved = player->HasAchieved(reward.AchievementId);
    bool const isCanonical = !Settings.RequireCanonicalFirstHolder || IsCanonicalRealmFirstHolder(player->GetGUID().GetCounter(), reward.AchievementId);
    bool const shouldHaveTitle = hasAchieved && isCanonical;

    if (!shouldHaveTitle)
    {
        if (!hasAchieved)
            RemoveRealmFirstTitle(player, reward);
        return false;
    }

    if (player->HasTitle(title))
        return false;

    player->SetTitle(title);

    if (Settings.AutoSetCurrentTitle)
        player->SetCurrentTitle(title);

    if (announce && Settings.AnnounceGrantedTitles)
    {
        ChatHandler(player->GetSession()).PSendSysMessage(
            "Realm first title confirmed: {}.",
            GetTitleName(title, player));
    }

    LOG_INFO("module.realmfirsttitles", "Granted title {} ({}) to {} for achievement {}.",
        reward.TitleId, reward.Label, player->GetName(), reward.AchievementId);

    return true;
}

uint32 SyncRealmFirstTitles(Player* player, bool announce)
{
    if (!player || !Settings.Enabled)
        return 0;

    uint32 granted = 0;
    for (RealmFirstTitleReward const* reward : GetActiveRewards())
        if (EnsureRealmFirstTitle(player, *reward, announce))
            ++granted;

    return granted;
}

void ValidateRealmFirstTitleRewards()
{
    if (!Settings.Enabled)
        return;

    uint32 active = 0;
    uint32 missingAchievements = 0;
    uint32 missingTitles = 0;

    for (RealmFirstTitleReward const* reward : GetActiveRewards())
    {
        ++active;
        std::string const label = reward->Label ? reward->Label : "";

        if (!sAchievementStore.LookupEntry(reward->AchievementId))
        {
            ++missingAchievements;
            LOG_ERROR("module.realmfirsttitles",
                "RealmFirstTitles: active reward '{}' references missing Achievement.dbc id {}.",
                label, reward->AchievementId);
        }

        if (!sCharTitlesStore.LookupEntry(reward->TitleId))
        {
            ++missingTitles;
            LOG_ERROR("module.realmfirsttitles",
                "RealmFirstTitles: active reward '{}' references missing CharTitles.dbc id {}.",
                label, reward->TitleId);
        }
    }

    LOG_INFO("module.realmfirsttitles",
        "RealmFirstTitles: validated {} active reward mapping(s), missingAchievements={}, missingTitles={}.",
        active, missingAchievements, missingTitles);
}

void SendPlayerStatus(ChatHandler* handler, Player* player)
{
    if (!handler || !player)
        return;

    uint32 matchingAchievements = 0;
    uint32 missingTitles = 0;

    for (RealmFirstTitleReward const* reward : GetActiveRewards())
    {
        if (!player->HasAchieved(reward->AchievementId))
            continue;

        ++matchingAchievements;
        CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward->TitleId);
        if (!title || !player->HasTitle(title))
            ++missingTitles;
    }

    handler->PSendSysMessage(
        "RealmFirstTitles: {} has {} watched achievements; {} missing titles.",
        player->GetName(), matchingAchievements, missingTitles);
}

std::array<uint32, 6> ParseKnownTitles(std::string const& text)
{
    std::array<uint32, 6> values = { 0, 0, 0, 0, 0, 0 };
    std::stringstream stream(text);
    for (std::size_t i = 0; i < values.size() && (stream >> values[i]); ++i) { }
    return values;
}

bool HasKnownTitle(std::array<uint32, 6> const& knownTitles, CharTitlesEntry const* title)
{
    if (!title || title->bit_index >= knownTitles.size() * 32)
        return false;

    uint32 const offset = title->bit_index / 32;
    uint32 const flag = 1u << (title->bit_index % 32);
    return (knownTitles[offset] & flag) != 0;
}

bool AddKnownTitle(std::array<uint32, 6>& knownTitles, CharTitlesEntry const* title)
{
    if (!title || title->bit_index >= knownTitles.size() * 32)
        return false;

    uint32 const offset = title->bit_index / 32;
    uint32 const flag = 1u << (title->bit_index % 32);
    if (knownTitles[offset] & flag)
        return false;

    knownTitles[offset] |= flag;
    return true;
}

bool RemoveKnownTitle(std::array<uint32, 6>& knownTitles, CharTitlesEntry const* title)
{
    if (!title || title->bit_index >= knownTitles.size() * 32)
        return false;

    uint32 const offset = title->bit_index / 32;
    uint32 const flag = 1u << (title->bit_index % 32);
    if ((knownTitles[offset] & flag) == 0)
        return false;

    knownTitles[offset] &= ~flag;
    return true;
}

std::string KnownTitlesToString(std::array<uint32, 6> const& knownTitles)
{
    std::ostringstream stream;
    for (std::size_t i = 0; i < knownTitles.size(); ++i)
    {
        if (i)
            stream << ' ';

        stream << knownTitles[i];
    }

    return stream.str();
}

bool UpdateOfflineTitle(ObjectGuid::LowType guid, std::string const& knownTitlesText, CharTitlesEntry const* title, bool shouldHaveTitle)
{
    if (!Settings.AuditRepairOfflineCharacters || !title)
        return false;

    std::array<uint32, 6> knownTitles = ParseKnownTitles(knownTitlesText);
    bool changed = shouldHaveTitle ? AddKnownTitle(knownTitles, title) : RemoveKnownTitle(knownTitles, title);
    if (!changed)
        return false;

    std::string updatedTitles = KnownTitlesToString(knownTitles);
    if (shouldHaveTitle && Settings.AutoSetCurrentTitle)
    {
        CharacterDatabase.Execute(
            "UPDATE `characters` SET `knownTitles` = '{}', `chosenTitle` = IF(`chosenTitle` = 0, {}, `chosenTitle`) WHERE `guid` = {} AND `online` = 0",
            updatedTitles, title->bit_index, guid);
    }
    else
    {
        CharacterDatabase.Execute(
            "UPDATE `characters` SET `knownTitles` = '{}', `chosenTitle` = IF(`chosenTitle` = {}, 0, `chosenTitle`) WHERE `guid` = {} AND `online` = 0",
            updatedTitles, title->bit_index, guid);
    }

    return true;
}

struct AuditStats
{
    uint32 Rows = 0;
    uint32 Missing = 0;
    uint32 RepairedOnline = 0;
    uint32 RepairedOffline = 0;
    uint32 MissingUnrepaired = 0;
    uint32 Extra = 0;
    uint32 RemovedOnline = 0;
    uint32 RemovedOffline = 0;
};

bool CharacterHasWatchedTitle(ObjectGuid::LowType guid, std::string const& knownTitlesText, CharTitlesEntry const* title)
{
    if (!title)
        return false;

    if (Player* onlinePlayer = ObjectAccessor::FindPlayerByLowGUID(guid))
        return onlinePlayer->HasTitle(title);

    return HasKnownTitle(ParseKnownTitles(knownTitlesText), title);
}

bool CharacterHasAchievement(ObjectGuid::LowType guid, uint32 achievementId)
{
    return bool(CharacterDatabase.Query(
        "SELECT 1 FROM `character_achievement` WHERE `guid` = {} AND `achievement` = {} LIMIT 1",
        guid, achievementId));
}

AuditStats AuditRealmFirstTitles(ChatHandler* handler, bool repair)
{
    AuditStats stats;
    std::string achievementCsv = BuildActiveAchievementCsv();
    if (achievementCsv.empty())
        return stats;

    std::unordered_map<uint32, ObjectGuid::LowType> canonicalByAchievement;
    if (Settings.RequireCanonicalFirstHolder)
    {
        for (RealmFirstTitleReward const* reward : GetActiveRewards())
            if (std::optional<ObjectGuid::LowType> guid = GetCanonicalRealmFirstHolderGuid(reward->AchievementId))
                canonicalByAchievement.emplace(reward->AchievementId, *guid);
    }

    QueryResult result = CharacterDatabase.Query(
        "SELECT `ca`.`guid`, `c`.`name`, `ca`.`achievement`, `ca`.`date`, COALESCE(`c`.`knownTitles`, ''), `c`.`online`, `c`.`account` "
        "FROM `character_achievement` `ca` "
        "INNER JOIN `characters` `c` ON `c`.`guid` = `ca`.`guid` "
        "WHERE `ca`.`achievement` IN ({}) "
        "ORDER BY `ca`.`achievement`, `ca`.`date`, `ca`.`guid`",
        achievementCsv);

    if (!result)
        return stats;

    do
    {
        Field* fields = result->Fetch();
        ObjectGuid::LowType const guid = fields[0].Get<uint32>();
        std::string const name = fields[1].Get<std::string>();
        uint32 const achievementId = fields[2].Get<uint32>();
        uint32 const date = fields[3].Get<uint32>();
        std::string const knownTitlesText = fields[4].Get<std::string>();
        bool const online = fields[5].Get<uint8>() != 0;
        bool const excludedBot = IsExcludedBotAccount(fields[6].Get<uint32>());

        ++stats.Rows;

        RealmFirstTitleReward const* reward = GetRewardForAchievement(achievementId);
        if (!reward)
            continue;

        CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward->TitleId);
        if (!title)
            continue;

        bool const hasTitle = CharacterHasWatchedTitle(guid, knownTitlesText, title);
        bool const shouldHaveTitle = !excludedBot && (!Settings.RequireCanonicalFirstHolder || (canonicalByAchievement.contains(achievementId) && canonicalByAchievement[achievementId] == guid));

        if (hasTitle && !shouldHaveTitle)
        {
            ++stats.Extra;
            bool removed = false;

            if (repair)
            {
                if (Player* onlinePlayer = ObjectAccessor::FindPlayerByLowGUID(guid))
                {
                    if (RemoveRealmFirstTitle(onlinePlayer, *reward))
                    {
                        ++stats.RemovedOnline;
                        removed = true;
                    }
                }
                else if (!online)
                {
                    if (UpdateOfflineTitle(guid, knownTitlesText, title, false))
                    {
                        ++stats.RemovedOffline;
                        removed = true;
                    }
                }
            }

            if (handler && stats.Extra <= Settings.AuditOutputLimit)
            {
                handler->PSendSysMessage(
                    "{}: achievement {}, title {} {}. Date {}.",
                    name, achievementId, reward->TitleId,
                    removed ? "removed" : "extra",
                    date);
            }
            continue;
        }

        if (hasTitle || !shouldHaveTitle)
            continue;

        ++stats.Missing;
        bool repaired = false;

        if (repair)
        {
            if (Player* onlinePlayer = ObjectAccessor::FindPlayerByLowGUID(guid))
            {
                if (EnsureRealmFirstTitle(onlinePlayer, *reward, false))
                {
                    ++stats.RepairedOnline;
                    repaired = true;
                }
            }
            else if (!online)
            {
                if (UpdateOfflineTitle(guid, knownTitlesText, title, true))
                {
                    ++stats.RepairedOffline;
                    repaired = true;
                }
            }
        }

        if (!repaired)
            ++stats.MissingUnrepaired;

        if (handler && stats.Missing <= Settings.AuditOutputLimit)
        {
            handler->PSendSysMessage(
                "{}: achievement {}, title {} {}. Date {}.",
                name, achievementId, reward->TitleId,
                repaired ? "repaired" : "missing",
                date);
        }
    } while (result->NextRow());

    return stats;
}

void ListRealmFirstAchievementHolders(ChatHandler* handler)
{
    if (!handler)
        return;

    std::string achievementCsv = BuildActiveAchievementCsv();
    if (achievementCsv.empty())
    {
        handler->PSendSysMessage("No active Realm First rewards.");
        return;
    }

    QueryResult result = CharacterDatabase.Query(
        "SELECT `ca`.`guid`, `c`.`name`, `ca`.`achievement`, `ca`.`date`, COALESCE(`c`.`knownTitles`, '') "
        "FROM `character_achievement` `ca` "
        "INNER JOIN `characters` `c` ON `c`.`guid` = `ca`.`guid` "
        "WHERE `ca`.`achievement` IN ({}) "
        "ORDER BY `ca`.`achievement`, `ca`.`date`, `ca`.`guid`",
        achievementCsv);

    if (!result)
    {
        handler->PSendSysMessage("No characters have watched Realm First achievements.");
        return;
    }

    uint32 rows = 0;
    uint32 printed = 0;
    uint32 missingTitles = 0;

    do
    {
        Field* fields = result->Fetch();
        ObjectGuid::LowType const guid = fields[0].Get<uint32>();
        std::string const name = fields[1].Get<std::string>();
        uint32 const achievementId = fields[2].Get<uint32>();
        uint32 const date = fields[3].Get<uint32>();
        std::string const knownTitlesText = fields[4].Get<std::string>();

        ++rows;

        RealmFirstTitleReward const* reward = GetRewardForAchievement(achievementId);
        if (!reward)
            continue;

        CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward->TitleId);
        bool const hasTitle = CharacterHasWatchedTitle(guid, knownTitlesText, title);
        if (!hasTitle)
            ++missingTitles;

        if (printed < Settings.ReportOutputLimit)
        {
            handler->PSendSysMessage(
                "{}: achievement {} -> title {} ({}) [{}]. Date {}.",
                name, achievementId, reward->TitleId, reward->Label,
                hasTitle ? "has title" : "missing title",
                date);
            ++printed;
        }
    } while (result->NextRow());

    handler->PSendSysMessage(
        "Realm First achievement summary: {} rows, {} shown, {} missing title.",
        rows, printed, missingTitles);
}

void ListRealmFirstTitleHolders(ChatHandler* handler)
{
    if (!handler)
        return;

    QueryResult result = CharacterDatabase.Query(
        "SELECT `guid`, `name`, COALESCE(`knownTitles`, '') FROM `characters` ORDER BY `name` ASC");

    if (!result)
    {
        handler->PSendSysMessage("No characters to inspect.");
        return;
    }

    uint32 holders = 0;
    uint32 printed = 0;
    uint32 withoutAchievement = 0;

    do
    {
        Field* fields = result->Fetch();
        ObjectGuid::LowType const guid = fields[0].Get<uint32>();
        std::string const name = fields[1].Get<std::string>();
        std::string const knownTitlesText = fields[2].Get<std::string>();

        for (RealmFirstTitleReward const* reward : GetActiveRewards())
        {
            CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward->TitleId);
            if (!CharacterHasWatchedTitle(guid, knownTitlesText, title))
                continue;

            ++holders;
            bool const hasAchievement = CharacterHasAchievement(guid, reward->AchievementId);
            if (!hasAchievement)
                ++withoutAchievement;

            if (printed < Settings.ReportOutputLimit)
            {
                handler->PSendSysMessage(
                    "{}: title {} ({}) -> achievement {} [{}].",
                    name, reward->TitleId, reward->Label, reward->AchievementId,
                    hasAchievement ? "has achievement" : "missing achievement");
                ++printed;
            }
        }
    } while (result->NextRow());

    handler->PSendSysMessage(
        "Realm First title summary: {} titles found, {} shown, {} without watched achievement.",
        holders, printed, withoutAchievement);
}

// Tofu: login safety net (RecheckOnLogin). The core checks "reach level", "reach skill", and "complete achievement" criteria
// only when the value changes, and a normal login does not re-check them. Worse, a character that reached level 80 or skill
// 450 while a Realm First was still closed has that criterion saved as complete, and AchievementMgr::CanUpdateCriteria skips
// a complete criterion, so the core never awards the achievement even after the Realm First reopens (EveryoneCanEarn). The
// login recheck therefore reads the character's state itself and completes each Realm First it qualifies for, like the
// one-off retroactive SQL. The raid firsts come from past boss kills, which the core cannot re-derive, so they are granted
// from the matching 25-player kill achievement.
uint8 constexpr REALM_FIRST_LEVEL = 80;
uint16 constexpr REALM_FIRST_SKILL = 450;

struct SkillFirstSource
{
    uint32 SkillId;
    uint32 RealmFirstAchievementId;
};

std::array<SkillFirstSource, 14> constexpr SkillFirstSources =
{{
    { 164, 1414 }, // Blacksmithing
    { 171, 1415 }, // Alchemy
    { 185, 1416 }, // Cooking
    { 333, 1417 }, // Enchanting
    { 202, 1418 }, // Engineering
    { 129, 1419 }, // First Aid
    { 356, 1420 }, // Fishing
    { 182, 1421 }, // Herbalism
    { 773, 1422 }, // Inscription
    { 755, 1423 }, // Jewelcrafting
    { 165, 1424 }, // Leatherworking
    { 186, 1425 }, // Mining
    { 393, 1426 }, // Skinning
    { 197, 1427 }, // Tailoring
}};

uint32 ClassRealmFirst(uint8 classId)
{
    switch (classId)
    {
        case CLASS_WARRIOR:      return 459;
        case CLASS_PALADIN:      return 465;
        case CLASS_HUNTER:       return 462;
        case CLASS_ROGUE:        return 458;
        case CLASS_PRIEST:       return 464;
        case CLASS_DEATH_KNIGHT: return 461;
        case CLASS_SHAMAN:       return 467;
        case CLASS_MAGE:         return 460;
        case CLASS_WARLOCK:      return 463;
        case CLASS_DRUID:        return 466;
        default:                 return 0;
    }
}

uint32 RaceRealmFirst(uint8 raceId)
{
    switch (raceId)
    {
        case RACE_HUMAN:         return 1408;
        case RACE_ORC:           return 1410;
        case RACE_DWARF:         return 1407;
        case RACE_NIGHTELF:      return 1409;
        case RACE_UNDEAD_PLAYER: return 1413;
        case RACE_TAUREN:        return 1411;
        case RACE_GNOME:         return 1404;
        case RACE_TROLL:         return 1412;
        case RACE_BLOODELF:      return 1405;
        case RACE_DRAENEI:       return 1406;
        default:                 return 0;
    }
}

// Northrend Vanguard (1463): exalted with the Argent Crusade, Wyrmrest Accord, Kirin Tor, and Knights of the Ebon Blade.
// The core completes it from the four reputation achievements, which another character's may have been copied to this one, so the reputations themselves are asked.
std::array<uint32, 4> constexpr NorthrendVanguardFactions = {{ 1106, 1091, 1090, 1098 }};
uint32 constexpr NORTHREND_VANGUARD = 1463;

bool IsNorthrendVanguard(Player* player)
{
    return std::all_of(NorthrendVanguardFactions.begin(), NorthrendVanguardFactions.end(), [player](uint32 faction) { return player->GetReputationRank(faction) >= REP_EXALTED; });
}

struct RaidFirstSource
{
    uint32 KillAchievementId;
    uint32 RealmFirstAchievementId;
};

std::array<RaidFirstSource, 7> constexpr RaidFirstSources =
{{
    { 625,  456  }, // Besting the Black Dragonflight (25 player) -> Realm First! Obsidian Slayer
    { 623,  1400 }, // The Spellweaver's Downfall (25 player) -> Realm First! Magic Seeker
    { 575,  1402 }, // Kel'Thuzad's Defeat (25 player) -> Realm First! Conqueror of Naxxramas
    { 2893, 3117 }, // The Descent into Madness (25 player) -> Realm First! Death's Demise
    { 3037, 3259 }, // Observed (25 player) -> Realm First! Celestial Defender
    { 3812, 4078 }, // Call of the Grand Crusade (25 player) -> Realm First! Grand Crusader
    { 4584, 4576 }, // The Light of Dawn -> Realm First! Fall of the Lich King
}};

// A character a person is playing: a real client connection. Altbots logged in by playerbots and random or addclass
// bots run on headless sessions (no socket).
bool IsHumanPlayedCharacter(Player const* player)
{
    return player && player->GetSession() && !player->GetSession()->IsHeadless() && !IsExcludedBot(player);
}

uint32 CountHeldRealmFirsts(Player const* player)
{
    uint32 held = 0;
    for (RealmFirstTitleReward const& reward : RealmFirstTitleRewards)
        if (player->HasAchieved(reward.AchievementId))
            ++held;

    return held;
}

// Tofu: RevokeOnChange. A level, class, race, or profession Realm First goes away when the character no longer qualifies for it: a
// profession unlearned, a race or faction change, or a level lowered by a GM. Only while EveryoneCanEarn is on: otherwise the
// Realm First stays closed for the realm and nobody, this character included, could earn it again.
bool RevokesRealmFirsts()
{
    return Settings.Enabled && Settings.RevokeOnChange && Settings.EveryoneCanEarn;
}

// The core counts a racial profession bonus (at most 15, Engineering Specialization and Cultivation) toward 450, so a character
// earns the first at 435 trained points at the earliest. Below that, no race or racial swap reaches 450; at or above it, a lost
// racial bonus alone never costs the first.
uint32 constexpr REALM_FIRST_SKILL_KEEP = REALM_FIRST_SKILL - 15;

// Raid firsts and Northrend Vanguard rest on things that cannot be undone, so they always stay.
bool StillQualifiesForRealmFirst(Player const* player, uint32 achievementId)
{
    bool const isMaxLevel = player->GetLevel() >= REALM_FIRST_LEVEL;

    if (achievementId == 457)
        return isMaxLevel;

    if (achievementId >= 458 && achievementId <= 467)
        return isMaxLevel && achievementId == ClassRealmFirst(player->getClass());

    if (achievementId >= 1404 && achievementId <= 1413)
        return isMaxLevel && achievementId == RaceRealmFirst(player->getRace());

    for (SkillFirstSource const& source : SkillFirstSources)
        if (source.RealmFirstAchievementId == achievementId)
            return player->GetPureSkillValue(source.SkillId) >= REALM_FIRST_SKILL_KEEP;

    return true;
}

// Takes the achievement, its criteria progress, and its title from an online character, in memory, in the database, and in the
// client. The progress has to go too: a criterion still saved as complete would stop the core from awarding the first again.
bool RevokeRealmFirst(Player* player, uint32 achievementId)
{
    AchievementMgr* achievementMgr = player->GetAchievementMgr();
    if (!achievementMgr || !achievementMgr->HasAchieved(achievementId))
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();

    // The core has no call that removes one achievement, only AchievementMgr::Reset for all of them. The getter returns the
    // manager's own map as const; the map itself is not const, so erasing from it is well defined.
    const_cast<CompletedAchievementMap&>(achievementMgr->GetCompletedAchievements()).erase(achievementId);
    CharacterDatabase.Execute("DELETE FROM `character_achievement` WHERE `guid` = {} AND `achievement` = {}", guid, achievementId);

    WorldPacket data(SMSG_ACHIEVEMENT_DELETED, 4);
    data << uint32(achievementId);
    player->SendDirectMessage(&data);

    if (AchievementCriteriaEntryList const* criteriaList = sAchievementMgr->GetAchievementCriteriaByAchievement(achievementId))
        for (AchievementCriteriaEntry const* criteria : *criteriaList)
        {
            achievementMgr->RemoveCriteriaProgress(criteria);
            CharacterDatabase.Execute("DELETE FROM `character_achievement_progress` WHERE `guid` = {} AND `criteria` = {}", guid, criteria->ID);
        }

    if (RealmFirstTitleReward const* reward = GetRewardForAchievement(achievementId))
        RemoveRealmFirstTitle(player, *reward);

    AchievementEntry const* achievement = sAchievementStore.LookupEntry(achievementId);
    char const* name = achievement ? achievement->name[LOCALE_enUS] : "";
    LOG_INFO("module.realmfirsttitles", "RealmFirstTitles: removed Realm First achievement {} ({}) from {} (guid {}), which no longer qualifies for it.", achievementId, name, player->GetName(), guid);
    if (player->GetSession())
        ChatHandler(player->GetSession()).PSendSysMessage("You no longer hold {}", name);

    return true;
}

void RevokeStaleRealmFirsts(Player* player)
{
    // Not while .gm on: the core refuses new achievements then, so a changed race would lose the old first and not get the new one.
    if (!RevokesRealmFirsts() || !player || !player->IsInWorld() || player->IsGameMaster() || !IsHumanPlayedCharacter(player))
        return;

    for (RealmFirstTitleReward const& reward : RealmFirstTitleRewards)
        if (player->HasAchieved(reward.AchievementId) && !StillQualifiesForRealmFirst(player, reward.AchievementId))
            RevokeRealmFirst(player, reward.AchievementId);
}

void RecheckRealmFirstsAtLogin(Player* player)
{
    if (!Settings.Enabled || !Settings.RecheckOnLogin || !player || !player->IsInWorld() || !IsHumanPlayedCharacter(player))
        return;

    uint32 const heldBefore = CountHeldRealmFirsts(player);

    // Every criterion of these types, not only the Realm First ones: stock achievements the character qualifies for are
    // completed too. The GM, bot, and opt-out gates and the realm-completed check apply as on any live update.
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_LEVEL);
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL);

    // Last, so achievements completed above count.
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_COMPLETE_ACHIEVEMENT);

    // CompletedAchievement does not check whether the Realm First is closed for the realm, so only while none ever closes.
    // It still runs the GM, bot, and opt-out gates (OnPlayerBeforeAchievementComplete) and grants the title as usual.
    if (Settings.EveryoneCanEarn && !player->IsGameMaster())
    {
        std::vector<uint32> qualified;

        if (player->GetLevel() >= REALM_FIRST_LEVEL)
        {
            qualified.push_back(457);
            if (uint32 const classFirst = ClassRealmFirst(player->getClass()))
                qualified.push_back(classFirst);
            if (uint32 const raceFirst = RaceRealmFirst(player->getRace()))
                qualified.push_back(raceFirst);
        }

        for (SkillFirstSource const& source : SkillFirstSources)
            if (player->GetBaseSkillValue(source.SkillId) >= REALM_FIRST_SKILL)
                qualified.push_back(source.RealmFirstAchievementId);

        if (IsNorthrendVanguard(player))
            qualified.push_back(NORTHREND_VANGUARD);

        // Only a kill of its own counts, not one the Journal's Sync copied. The copies are read only when a kill has no Realm First yet.
        std::optional<std::unordered_set<uint32>> copies;
        for (RaidFirstSource const& source : RaidFirstSources)
        {
            if (!player->HasAchieved(source.KillAchievementId) || player->HasAchieved(source.RealmFirstAchievementId))
                continue;
#ifdef TOFU_REALM_FIRST_HAS_JOURNAL_SYNC
            if (!copies)
                copies = Journal::Sync::Copies(player);
#endif
            if (!copies || !copies->count(source.KillAchievementId))
                qualified.push_back(source.RealmFirstAchievementId);
        }

        for (uint32 achievementId : qualified)
            if (!player->HasAchieved(achievementId))
                if (AchievementEntry const* achievement = sAchievementStore.LookupEntry(achievementId))
                    player->CompletedAchievement(achievement);
    }

    uint32 const heldAfter = CountHeldRealmFirsts(player);
    LOG_INFO("module.realmfirsttitles", "RealmFirstTitles: login recheck for {} (guid {}): {} new Realm First achievement(s), {} held.",
        player->GetName(), player->GetGUID().GetCounter(), heldAfter > heldBefore ? heldAfter - heldBefore : 0, heldAfter);
}

void LoadRealmFirstTitleConfig()
{
    Settings.Enabled = sConfigMgr->GetOption<bool>("RealmFirstTitles.Enabled", true);
    Settings.GrantBlizzlikeRaidTitles = sConfigMgr->GetOption<bool>("RealmFirstTitles.GrantBlizzlikeRaidTitles", true);
    Settings.GrantRestoredBetaTitles = sConfigMgr->GetOption<bool>("RealmFirstTitles.GrantRestoredBetaTitles", true);
    Settings.GrantLightOfDawnFallback = sConfigMgr->GetOption<bool>("RealmFirstTitles.GrantLightOfDawnFallback", false);
    Settings.RequireCanonicalFirstHolder = sConfigMgr->GetOption<bool>("RealmFirstTitles.RequireCanonicalFirstHolder", false);
    Settings.SyncOnLogin = sConfigMgr->GetOption<bool>("RealmFirstTitles.SyncOnLogin", true);
    Settings.RepairOnStartup = sConfigMgr->GetOption<bool>("RealmFirstTitles.RepairOnStartup", true);
    Settings.AnnounceGrantedTitles = sConfigMgr->GetOption<bool>("RealmFirstTitles.AnnounceGrantedTitles", true);
    Settings.AutoSetCurrentTitle = sConfigMgr->GetOption<bool>("RealmFirstTitles.AutoSetCurrentTitle", true);
    Settings.AuditRepairOfflineCharacters = sConfigMgr->GetOption<bool>("RealmFirstTitles.AuditRepairOfflineCharacters", true);
    Settings.PreventGMAchievements = sConfigMgr->GetOption<bool>("RealmFirstTitles.PreventGMAchievements", true);
    Settings.PreventBotAchievements = sConfigMgr->GetOption<bool>("RealmFirstTitles.PreventBotAchievements", true);
    Settings.AllowPlayerOptOut = sConfigMgr->GetOption<bool>("RealmFirstTitles.AllowPlayerOptOut", false);
    Settings.EveryoneCanEarn = sConfigMgr->GetOption<bool>("RealmFirstTitles.EveryoneCanEarn", false);
    Settings.RecheckOnLogin = sConfigMgr->GetOption<bool>("RealmFirstTitles.RecheckOnLogin", false);
    Settings.RevokeOnChange = sConfigMgr->GetOption<bool>("RealmFirstTitles.RevokeOnChange", false);
    Settings.AuditOutputLimit = sConfigMgr->GetOption<uint32>("RealmFirstTitles.AuditOutputLimit", 25);
    Settings.ReportOutputLimit = sConfigMgr->GetOption<uint32>("RealmFirstTitles.ReportOutputLimit", 50);

    // Tofu: with every Realm First open to everyone, every holder keeps the title, so the earliest-holder rule is ignored.
    if (Settings.EveryoneCanEarn && Settings.RequireCanonicalFirstHolder)
    {
        LOG_WARN("module.realmfirsttitles", "RealmFirstTitles: RequireCanonicalFirstHolder = 1 is ignored because EveryoneCanEarn = 1.");
        Settings.RequireCanonicalFirstHolder = false;
    }

    if (Settings.RevokeOnChange && !Settings.EveryoneCanEarn)
        LOG_WARN("module.realmfirsttitles", "RealmFirstTitles: RevokeOnChange = 1 is ignored because EveryoneCanEarn = 0.");

    LOG_INFO("module.realmfirsttitles", "RealmFirstTitles: {}. BlizzlikeRaid={}, RestoredBeta={}, LightOfDawnFallback={}, CanonicalOnly={}, LoginSync={}, StartupRepair={}, OfflineRepair={}, PreventGMs={}, PreventBots={}, PlayerOptOut={}, EveryoneCanEarn={}, RecheckOnLogin={}, RevokeOnChange={}.",
        Settings.Enabled ? "enabled" : "disabled",
        Settings.GrantBlizzlikeRaidTitles ? "on" : "off",
        Settings.GrantRestoredBetaTitles ? "on" : "off",
        Settings.GrantLightOfDawnFallback ? "on" : "off",
        Settings.RequireCanonicalFirstHolder ? "on" : "off",
        Settings.SyncOnLogin ? "on" : "off",
        Settings.RepairOnStartup ? "on" : "off",
        Settings.AuditRepairOfflineCharacters ? "on" : "off",
        Settings.PreventGMAchievements ? "on" : "off",
        Settings.PreventBotAchievements ? "on" : "off",
        Settings.AllowPlayerOptOut ? "on" : "off",
        Settings.EveryoneCanEarn ? "on" : "off",
        Settings.RecheckOnLogin ? "on" : "off",
        RevokesRealmFirsts() ? "on" : "off");
}
}

class RealmFirstTitlesWorldScript : public WorldScript
{
public:
    RealmFirstTitlesWorldScript() : WorldScript("RealmFirstTitlesWorldScript", {
        WORLDHOOK_ON_AFTER_CONFIG_LOAD,
        WORLDHOOK_ON_STARTUP
    }) { }

    void OnAfterConfigLoad(bool /*reload*/) override
    {
        LoadRealmFirstTitleConfig();
    }

    void OnStartup() override
    {
        LoadRealmFirstTitleConfig();
        ValidateRealmFirstTitleRewards();

        if (!Settings.Enabled || !Settings.RepairOnStartup)
            return;

        AuditStats stats = AuditRealmFirstTitles(nullptr, true);
        LOG_INFO("module.realmfirsttitles",
            "RealmFirstTitles: startup repair scanned {} watched achievement row(s), missing={}, online repaired={}, offline repaired={}, pending={}.",
            stats.Rows, stats.Missing, stats.RepairedOnline, stats.RepairedOffline, stats.MissingUnrepaired);
    }
};

// Tofu: the core closes a Realm First for the whole realm once anyone completes it (AchievementGlobalMgr::IsRealmCompleted),
// unless a script answers false here. With EveryoneCanEarn on, no Realm First is ever closed, so every character earns each
// one on its own criteria. The GM, bot, and opt-out gates in the player hooks below still apply.
class RealmFirstTitlesAchievementScript : public AchievementScript
{
public:
    RealmFirstTitlesAchievementScript() : AchievementScript("RealmFirstTitlesAchievementScript", {
        ACHIEVEMENTHOOK_IS_REALM_COMPLETED
    }) { }

    bool IsRealmCompleted(AchievementGlobalMgr const* /*globalmgr*/, AchievementEntry const* /*achievement*/, SystemTimePoint /*completionTime*/) override
    {
        return !(Settings.Enabled && Settings.EveryoneCanEarn);
    }
};

class RealmFirstTitlesPlayerScript : public PlayerScript
{
public:
    RealmFirstTitlesPlayerScript() : PlayerScript("RealmFirstTitlesPlayerScript", {
        PLAYERHOOK_ON_LOGIN,
        PLAYERHOOK_ON_ACHI_COMPLETE,
        PLAYERHOOK_ON_BEFORE_ACHI_COMPLETE,
        PLAYERHOOK_ON_BEFORE_CRITERIA_PROGRESS,
        PLAYERHOOK_ON_SET_SKILL
    }) { }

    void OnPlayerLogin(Player* player) override
    {
        if (Settings.SyncOnLogin)
            SyncRealmFirstTitles(player, false);

        // One second after login, like the core's own login check: while the player is still loading, the client would
        // not hear about what was earned. The event belongs to the player, so it is dropped if the player logs out first.
        if (Settings.Enabled && (Settings.RecheckOnLogin || RevokesRealmFirsts()) && IsHumanPlayedCharacter(player))
            player->m_Events.AddEventAtOffset([player]()
            {
                RevokeStaleRealmFirsts(player); // first, so a changed race loses the old first before it gets the new one
                RecheckRealmFirstsAtLogin(player);
            }, std::chrono::seconds(1));
    }

    // Tofu: every way a profession is unlearned or lowered ends in Player::SetSkill, which calls this last, with newValue 0 for an
    // unlearned skill. Altbots of real players are included.
    void OnPlayerSetSkill(Player* player, uint32 skillId, uint32 /*value*/, uint32 /*max*/, uint32 /*step*/, uint32 newValue) override
    {
        // In the world only: while a character loads, its skills are still being filled in. The login check covers what changed offline.
        if (newValue >= REALM_FIRST_SKILL_KEEP || !player || !player->IsInWorld() || !RevokesRealmFirsts())
            return;

        for (SkillFirstSource const& source : SkillFirstSources)
            if (source.SkillId == skillId)
            {
                RevokeRealmFirst(player, source.RealmFirstAchievementId);
                return;
            }
    }

    bool OnPlayerBeforeAchievementComplete(Player* player, AchievementEntry const* achievement) override
    {
        if (!player || !achievement || !Settings.Enabled)
            return true;

        if (!IsRealmFirstAchievement(achievement))
            return true;

        if (Settings.PreventGMAchievements && IsGMPlayer(player))
        {
            LOG_INFO("module.realmfirsttitles", "Prevented GM character {} from completing Realm First achievement {} ({}).",
                player->GetName(), achievement->ID, achievement->name[LOCALE_enUS]);
            return false;
        }

        if (IsExcludedBot(player))
        {
            LOG_INFO("module.realmfirsttitles", "Prevented random or addclass bot {} from completing Realm First achievement {} ({}).",
                player->GetName(), achievement->ID, achievement->name[LOCALE_enUS]);
            return false;
        }

        if (achievement->ID == NORTHREND_VANGUARD && !IsNorthrendVanguard(player))
            return false;

        if (IsOptedOut(player))
        {
            LOG_INFO("module.realmfirsttitles", "Prevented opted-out character {} from completing Realm First achievement {} ({}).",
                player->GetName(), achievement->ID, achievement->name[LOCALE_enUS]);
            return false;
        }

        return true;
    }

    bool OnPlayerBeforeCriteriaProgress(Player* player, AchievementCriteriaEntry const* criteria) override
    {
        if (!player || !criteria || !Settings.Enabled)
            return true;

        // Cheap Realm First test first: this hook fires on every criteria update of every character.
        AchievementEntry const* achievement = sAchievementStore.LookupEntry(criteria->referredAchievement);
        if (!achievement || !IsRealmFirstAchievement(achievement))
            return true;

        if (Settings.PreventGMAchievements && IsGMPlayer(player))
            return false;

        if (IsExcludedBot(player))
            return false;

        if (IsOptedOut(player))
            return false;

        return true;
    }

    void OnPlayerAchievementComplete(Player* player, AchievementEntry const* achievement) override
    {
        if (!achievement)
            return;

        if (RealmFirstTitleReward const* reward = GetRewardForAchievement(achievement->ID))
            EnsureRealmFirstTitle(player, *reward, true);
    }
};

class RealmFirstTitlesCommandScript : public CommandScript
{
public:
    RealmFirstTitlesCommandScript() : CommandScript("RealmFirstTitlesCommandScript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable realmFirstTable =
        {
            { "check",        HandleCheckCommand,        SEC_GAMEMASTER, Console::No },
            { "refresh",      HandleRefreshCommand,      SEC_GAMEMASTER, Console::Yes },
            { "sync",         HandleRefreshCommand,      SEC_GAMEMASTER, Console::Yes },
            { "grant",        HandleGrantCommand,        SEC_GAMEMASTER, Console::No },
            { "audit",        HandleAuditCommand,        SEC_GAMEMASTER, Console::Yes },
            { "missing",      HandleMissingCommand,      SEC_GAMEMASTER, Console::Yes },
            { "achievements", HandleAchievementsCommand, SEC_GAMEMASTER, Console::Yes },
            { "winners",      HandleAchievementsCommand, SEC_GAMEMASTER, Console::Yes },
            { "titles",       HandleTitlesCommand,       SEC_GAMEMASTER, Console::Yes },
            { "optout",       HandleOptOutCommand,       SEC_PLAYER,     Console::No },
        };

        static ChatCommandTable commandTable =
        {
            { "realmfirst", realmFirstTable },
        };

        return commandTable;
    }

    // Tofu: .realmfirst optout [on|off|status], for the player's own current character.
    static bool HandleOptOutCommand(ChatHandler* handler, Optional<std::string> mode)
    {
        Player* player = handler->GetPlayer();
        if (!player || !player->GetSession())
            return false;

        if (!Settings.Enabled || !Settings.AllowPlayerOptOut)
        {
            handler->SendSysMessage("Opting out of Realm First achievements is turned off on this server.");
            return true;
        }

        std::string choice = mode ? *mode : "status";
        std::transform(choice.begin(), choice.end(), choice.begin(), [](unsigned char c) { return char(std::tolower(c)); });

        if (choice == "on")
        {
            player->UpdatePlayerSetting(OPT_OUT_SETTING_SOURCE, OPT_OUT_SETTING_INDEX, 1);
            player->SaveToDB(false, false);
            LOG_INFO("module.realmfirsttitles", "Character {} (guid {}) opted out of Realm First achievements.", player->GetName(), player->GetGUID().GetCounter());
            handler->PSendSysMessage("{} will no longer earn Realm First achievements. Realm Firsts it already holds are kept.", player->GetName());
            return true;
        }

        if (choice == "off")
        {
            player->UpdatePlayerSetting(OPT_OUT_SETTING_SOURCE, OPT_OUT_SETTING_INDEX, 0);
            player->SaveToDB(false, false);
            LOG_INFO("module.realmfirsttitles", "Character {} (guid {}) opted back in to Realm First achievements.", player->GetName(), player->GetGUID().GetCounter());
            handler->PSendSysMessage("{} can earn Realm First achievements again, from new progress only.", player->GetName());
            return true;
        }

        if (choice == "status")
        {
            handler->PSendSysMessage("Realm First achievements for {}: {}.", player->GetName(), IsOptedOut(player) ? "off (opted out)" : "on");
            return true;
        }

        handler->SendSysMessage("Usage: .realmfirst optout on|off|status");
        return true;
    }

    static bool HandleCheckCommand(ChatHandler* handler, Optional<PlayerIdentifier> player)
    {
        if (!player)
            player = PlayerIdentifier::FromTargetOrSelf(handler);

        if (!player || !player->IsConnected())
        {
            handler->PSendSysMessage("Player not found.");
            return false;
        }

        SendPlayerStatus(handler, player->GetConnectedPlayer());
        return true;
    }

    static bool HandleRefreshCommand(ChatHandler* handler, Optional<PlayerIdentifier> player)
    {
        if (!player)
            player = PlayerIdentifier::FromTargetOrSelf(handler);

        if (!player || !player->IsConnected())
        {
            handler->PSendSysMessage("Player not found.");
            return false;
        }

        Player* target = player->GetConnectedPlayer();
        uint32 granted = SyncRealmFirstTitles(target, true);
        SendPlayerStatus(handler, target);

        handler->PSendSysMessage("Sync complete for {}. Titles granted: {}.", target->GetName(), granted);
        return true;
    }

    static bool HandleGrantCommand(ChatHandler* handler, uint32 achievementId, Optional<PlayerIdentifier> player)
    {
        if (!player)
            player = PlayerIdentifier::FromTargetOrSelf(handler);

        if (!player || !player->IsConnected())
        {
            handler->PSendSysMessage("Player not found.");
            return false;
        }

        Player* target = player->GetConnectedPlayer();
        if (IsExcludedBot(target))
        {
            handler->PSendSysMessage("{} is a random or addclass bot and cannot hold Realm First achievements (RealmFirstTitles.PreventBotAchievements).", target->GetName());
            return false;
        }

        AchievementEntry const* achievement = sAchievementStore.LookupEntry(achievementId);
        if (!achievement)
        {
            handler->PSendSysMessage("Achievement ID {} not found.", achievementId);
            return false;
        }

        RealmFirstTitleReward const* reward = GetRewardForAchievement(achievementId);
        if (!reward)
        {
            handler->PSendSysMessage("Achievement ID {} has no configured realm first title reward.", achievementId);
            return false;
        }

        if (!target->HasAchieved(achievementId))
            target->CompletedAchievement(achievement);

        CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward->TitleId);
        if (title)
        {
            target->SetTitle(title);
            if (Settings.AutoSetCurrentTitle)
                target->SetCurrentTitle(title);

            handler->PSendSysMessage("Granted achievement {} ({}) and title {} ({}) to {}.",
                achievementId, achievement->name[LOCALE_enUS], reward->TitleId, reward->Label, target->GetName());
        }

        return true;
    }

    static bool HandleAuditCommand(ChatHandler* handler)
    {
        AuditStats stats = AuditRealmFirstTitles(handler, true);

        handler->PSendSysMessage(
            "RealmFirstTitles audit: rows {}, missing {}, extra {}, online repaired {}, offline repaired {}, online removed {}, offline removed {}, pending {}.",
            stats.Rows, stats.Missing, stats.Extra, stats.RepairedOnline, stats.RepairedOffline, stats.RemovedOnline, stats.RemovedOffline, stats.MissingUnrepaired);

        return true;
    }

    static bool HandleMissingCommand(ChatHandler* handler)
    {
        AuditStats stats = AuditRealmFirstTitles(handler, false);

        handler->PSendSysMessage(
            "RealmFirstTitles missing: rows {}, missing titles {}.",
            stats.Rows, stats.Missing);

        return true;
    }

    static bool HandleAchievementsCommand(ChatHandler* handler)
    {
        ListRealmFirstAchievementHolders(handler);
        return true;
    }

    static bool HandleTitlesCommand(ChatHandler* handler)
    {
        ListRealmFirstTitleHolders(handler);
        return true;
    }
};

uint32 RealmFirstTitles::TitleForAchievement(uint32 achievementId)
{
    RealmFirstTitleReward const* reward = GetRewardForAchievement(achievementId);
    return reward ? reward->TitleId : 0;
}

void Addmod_realm_first_titlesScripts()
{
    new RealmFirstTitlesWorldScript();
    new RealmFirstTitlesAchievementScript();
    new RealmFirstTitlesPlayerScript();
    new RealmFirstTitlesCommandScript();
}
