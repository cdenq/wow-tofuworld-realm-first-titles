# ![logo](https://raw.githubusercontent.com/azerothcore/azerothcore.github.io/master/images/logo-github.png) AzerothCore Module: mod-realm-first-titles

[![AzerothCore Module](https://img.shields.io/badge/AzerothCore-Module-red?style=flat-square&logo=github)](https://github.com/azerothcore/azerothcore-wotlk)
[![C++20](https://img.shields.io/badge/Language-C++20-00599C?style=flat-square&logo=c%2B%2B)](https://isocpp.org/)
[![Branch 3.3.5a](https://img.shields.io/badge/Branch-3.3.5a-orange?style=flat-square)](https://github.com/azerothcore/azerothcore-wotlk)
[![License AGPL v3](https://img.shields.io/badge/License-AGPL%20v3-blue?style=flat-square)](LICENSE)
[![GitHub Stars](https://img.shields.io/github/stars/AlsoNotMehh/mod-realm-first-titles?style=flat-square&color=yellow&logo=github)](https://github.com/AlsoNotMehh/mod-realm-first-titles/stargazers)

An automatic **Realm First Title & Achievement Management System** for **AzerothCore (WotLK 3.3.5a)** that validates, restores, grants, and audits all **43 canonical Realm First achievements and titles** (Level 80 Overall, Classes, Races, 450 Grand Master Professions, and Raids) with GM testing protection, anti-cheat timestamp auditing, and automated offline character repair.

---

### 💡 Why this module?
In retail World of Warcraft 3.3.5a, Blizzard designed iconic Realm First achievements for reaching Level 80 (Overall, Classes, Races) and Grand Master (450) Professions. However, many associated titles—such as `Assassin <Name>`, `Archmage <Name>`, `<Name> the Supreme`, `Iron Chef <Name>`, and `<Name>, Grand Master Blacksmith`—were left disabled, ungranted, or desynchronized in standard server databases.

**`mod-realm-first-titles`** provides a complete, production-ready solution for private servers:
- **Restores 43 Realm First Titles:** Grants legitimate titles for all Level 80 classes, races, professions, and Wrath raid encounters.
- **Timestamp-Based Anti-Cheat & Canonical Winner Guarantee:** Audits achievement completion timestamps in the database to guarantee only the true, earliest first achiever holds and keeps the prestigious title.
- **Staff / GM Testing Protection:** Automatically prevents GameMaster accounts (`Security > 0` or `.gm on`) from accidentally triggering or consuming Realm First achievements while testing or using administrative commands (e.g. `.levelup 80`, `.setskill 450`).
- **Startup Database Audit & Offline Character Repair:** Automatically scans, audits, and fixes missing or out-of-sync title bitmasks for both online and offline characters on worldserver startup.
- **Instant Login Synchronization:** Validates player achievements on login and immediately rewards missing titles.
- **In-Game Administration Suite:** Complete set of `.realmfirst` GM commands for auditing, inspecting, listing, and granting titles in real-time.

---

## 🏆 Supported Realm First Titles (43 Total)

### 🥇 Level 80 Overall
| Achievement | ID | Rewarded Title | Title ID |
| :--- | :---: | :--- | :---: |
| Realm First! Level 80 | `457` | %s the Supreme | `85` |

---

### ⚔️ Level 80 Classes (10 Titles)
| Class | Achievement | ID | Rewarded Title | Title ID |
| :--- | :--- | :---: | :--- | :---: |
| **Rogue** | Realm First! Level 80 Rogue | `458` | %s the Nightslayer *(Tofu text)* | `95` |
| **Warrior** | Realm First! Level 80 Warrior | `459` | %s the Dreadnaught *(Tofu text)* | `94` |
| **Mage** | Realm First! Level 80 Mage | `460` | %s the Arcanist *(Tofu text)* | `93` |
| **Death Knight** | Realm First! Level 80 Death Knight | `461` | %s the Scourgeborne *(Tofu text)* | `92` |
| **Hunter** | Realm First! Level 80 Hunter | `462` | %s the Beaststalker *(Tofu text)* | `91` |
| **Warlock** | Realm First! Level 80 Warlock | `463` | %s the Doomcaller *(Tofu text)* | `90` |
| **Priest** | Realm First! Level 80 Priest | `464` | %s the Devout *(Tofu text)* | `89` |
| **Paladin** | Realm First! Level 80 Paladin | `465` | %s the Lightsworn *(Tofu custom)* | `184` |
| **Druid** | Realm First! Level 80 Druid | `466` | %s the Dreamwalker *(Tofu text)* | `87` |
| **Shaman** | Realm First! Level 80 Shaman | `467` | %s the Stormcaller *(Tofu text)* | `86` |

---

### 🛡️ Level 80 Races (10 Titles)
| Race | Achievement | ID | Rewarded Title | Title ID |
| :--- | :--- | :---: | :--- | :---: |
| **Gnome** | Realm First! Level 80 Gnome | `1404` | %s of the Gnomefolk *(Tofu custom)* | `185` |
| **Blood Elf** | Realm First! Level 80 Blood Elf | `1405` | %s of the Sin'dorei *(Tofu text)* | `110` |
| **Draenei** | Realm First! Level 80 Draenei | `1406` | %s of the Draenei *(Tofu text)* | `111` |
| **Dwarf** | Realm First! Level 80 Dwarf | `1407` | %s of the Bronzebeard *(Tofu text)* | `112` |
| **Human** | Realm First! Level 80 Human | `1408` | %s of the Human Kingdoms *(Tofu text)* | `114` |
| **Night Elf** | Realm First! Level 80 Night Elf | `1409` | %s of the Kaldorei *(Tofu text)* | `115` |
| **Orc** | Realm First! Level 80 Orc | `1410` | %s of the Orcish Clans *(Tofu text)* | `116` |
| **Tauren** | Realm First! Level 80 Tauren | `1411` | %s of the Shu'halo *(Tofu text)* | `117` |
| **Troll** | Realm First! Level 80 Troll | `1412` | %s of the Darkspear *(Tofu text)* | `118` |
| **Undead** | Realm First! Level 80 Undead | `1413` | %s of the Forsaken *(Tofu text)* | `119` |

---

### 🔨 Grand Master (450) Professions (15 Titles)
| Profession | Achievement | ID | Rewarded Title | Title ID |
| :--- | :--- | :---: | :--- | :---: |
| **Blacksmithing** | Realm First! Grand Master Blacksmith | `1414` | %s, Grand Master Blacksmith | `97` |
| **Alchemy** | Realm First! Grand Master Alchemist | `1415` | %s, Grand Master Alchemist | `96` |
| **Cooking** | Realm First! Grand Master Chef | `1416` | Iron Chef %s | `98` |
| **Enchanting** | Realm First! Grand Master Enchanter | `1417` | %s, Grand Master Enchanter | `99` |
| **Engineering** | Realm First! Grand Master Engineer | `1418` | %s, Grand Master Engineer | `100` |
| **First Aid** | Realm First! Grand Master Medic | `1419` | Doctor %s | `101` |
| **Fishing** | Realm First! Grand Master Angler | `1420` | %s, Grand Master Angler | `102` |
| **Herbalism** | Realm First! Grand Master Herbalist | `1421` | %s, Grand Master Herbalist | `103` |
| **Inscription** | Realm First! Grand Master Scribe | `1422` | %s, Grand Master Scribe | `104` |
| **Jewelcrafting** | Realm First! Grand Master Jewelcrafter | `1423` | %s, Grand Master Jewelcrafter | `105` |
| **Leatherworking** | Realm First! Grand Master Leatherworker | `1424` | %s, Grand Master Leatherworker | `106` |
| **Mining** | Realm First! Grand Master Miner | `1425` | %s, Grand Master Miner | `107` |
| **Skinning** | Realm First! Grand Master Skinner | `1426` | %s, Grand Master Skinner | `108` |
| **Tailoring** | Realm First! Grand Master Tailor | `1427` | %s, Grand Master Tailor | `109` |
| **All 450s** | Realm First! Northrend Vanguard | `1463` | %s, Hero of Northrend | `123` |

---

### 💀 WotLK Raids (7 Encounters)
| Raid Encounter | Achievement | ID | Rewarded Title | Title ID |
| :--- | :--- | :---: | :--- | :---: |
| **Sartharion (3 Drakes)** | Realm First! Obsidian Slayer | `456` | %s the Obsidian Slayer | `139` |
| **Malygos** | Realm First! The Magic Seeker | `1400` | %s the Magic Seeker | `120` |
| **Naxxramas** | Realm First! Conqueror of Naxxramas | `1402` | %s, Conqueror of Naxxramas | `122` |
| **Yogg-Saron (+0)** | Realm First! Death's Demise | `3117` | %s, Death's Demise | `158` |
| **Algalon the Observer** | Realm First! Celestial Defender | `3259` | %s the Celestial Defender | `159` |
| **Trial of the Grand Crusader** | Realm First! Grand Crusader | `4078` | %s the Grand Crusader | `170` |
| **The Lich King (25H)** | Realm First! Fall of the Lich King | `4576` | %s the Lichbane *(Optional, Tofu custom)* | `186` |

---

## 📦 Features

- **Canonical Winner Enforcement:** Compares achievement completion timestamps in the database to guarantee only the legitimate first player keeps each title. Duplicate or invalid title holders are cleanly revoked.
- **GM & Staff Protection:** Prohibits GameMasters (`Security > 0` or `.gm on`) from triggering watched Realm First achievements during administrative tasks or leveling tests.
- **Automatic Offline Character Repair:** Checks character title bitmasks on server startup and repairs missing or desynchronized titles for both online and offline players.
- **Login Synchronization:** Re-validates watched achievements whenever a character enters the world and awards any missing titles immediately.
- **Customizable Title Equipping:** Automatically equips newly awarded Realm First titles upon acquisition or login (configurable).
- **In-Game Audit Suite:** Complete set of `.realmfirst` commands to view winners, list holders, audit missing titles, or perform live bitmask repairs.

---

## 🛡️ GM Commands

| Command | Permission | Description |
| :--- | :---: | :--- |
| `.realmfirst check [<player>]` | GM 2 | Inspects a player's watched Realm First achievements, timestamps, and current title statuses. |
| `.realmfirst refresh [<player>]` | GM 2 | Re-evaluates and grants any missing watched Realm First titles to target player or self. |
| `.realmfirst sync [<player>]` | GM 2 | Alias for `.realmfirst refresh`. |
| `.realmfirst grant <achievementId> [<player>]` | GM 3 | Instantly awards the specified Realm First achievement and equips its title. |
| `.realmfirst audit` | GM 3 | Scans the entire database and repairs all missing/extra titles across online and offline characters. |
| `.realmfirst missing` | GM 2 | Non-destructive audit: lists all characters holding watched achievements without their title. |
| `.realmfirst achievements` | GM 1 | Displays all characters currently holding watched Realm First achievements. |
| `.realmfirst winners` | GM 1 | Alias for `.realmfirst achievements`. |
| `.realmfirst titles` | GM 1 | Displays all characters currently holding watched Realm First titles. |

---

## ⚙️ Configuration Reference (`mod_realm_first_titles.conf`)

| Setting | Default | Description |
| :--- | :---: | :--- |
| `RealmFirstTitles.Enabled` | `1` | Master switch to enable or disable the Realm First Titles module. |
| `RealmFirstTitles.GrantBlizzlikeRaidTitles` | `1` | Enable Blizzlike Wrath realm-first raid titles (Obsidian Slayer, Death's Demise, etc.). |
| `RealmFirstTitles.GrantRestoredBetaTitles` | `1` | Enable restored Level 80 class, race, and profession titles (The Supreme, Assassin, etc.). |
| `RealmFirstTitles.GrantLightOfDawnFallback` | `0` | Enable fallback title grant for Realm First: Fall of the Lich King (Achievement 4576). |
| `RealmFirstTitles.RequireCanonicalFirstHolder` | `0` | `0` = All achievement holders keep title. `1` = Strictly earliest database timestamp winner only. |
| `RealmFirstTitles.PreventGMAchievements` | `1` | Block GM accounts (`Security > 0` or `.gm on`) from earning Realm Firsts via admin commands. |
| `RealmFirstTitles.SyncOnLogin` | `1` | Re-validate and grant missing titles whenever an eligible character logs in. |
| `RealmFirstTitles.RepairOnStartup` | `1` | Automatically audit and repair character title bitmasks on server startup. |
| `RealmFirstTitles.AutoSetCurrentTitle` | `1` | Automatically set newly granted realm-first titles as the player's active title. |
| `RealmFirstTitles.AnnounceGrantedTitles` | `1` | Send a confirmation whisper/notification to the player when their title is granted. |
| `RealmFirstTitles.AuditRepairOfflineCharacters` | `1` | Enable offline character bitmask repair directly in the database during audits. |

---

## 🚀 Installation Guide

1. Clone into your AzerothCore `modules` directory:
   ```bash
   cd azerothcore/modules
   git clone https://github.com/AlsoNotMehh/mod-realm-first-titles.git
   ```
2. Re-run CMake and compile your server:
   ```bash
   cmake -B build
   cmake --build build --config Release
   ```
3. Copy `conf/mod_realm_first_titles.conf.dist` to your `worldserver` configs folder as `mod_realm_first_titles.conf`:
   ```bash
   cp modules/mod-realm-first-titles/conf/mod_realm_first_titles.conf.dist configs/mod_realm_first_titles.conf
   ```

---

## ⭐ Show your support

If you find this module helpful for your server, please consider giving it a **star on GitHub**! It helps more developers in the AzerothCore community discover the project.

---

## 👤 Credits

- **Author:** [AlsoNotMehh](https://github.com/AlsoNotMehh) ([Discord](https://discord.com/users/1063304041419001966) / [Email](mailto:itsbrayanrodriguez@gmail.com))
- **Framework:** [AzerothCore](https://www.azerothcore.org)

---

## 📄 License

This project is licensed under the [GNU AGPL v3 License](LICENSE).

## Tofu Worldview fork (branch `tofu`)

Fork of https://github.com/AlsoNotMehh/mod-realm-first-titles at 32d7756 for the Tofu Worldview server (mod-playerbots fork of AzerothCore). Requires mod-playerbots in the same build.

- New conf key `RealmFirstTitles.PreventBotAchievements` (default 1): playerbots random and addclass bots (characters on the playerbots random-bot accounts) cannot earn Realm First criteria or complete Realm First achievements, so a bot never closes a Realm First for real players. Realm First titles a bot already holds are removed at its login and by the startup and `.realmfirst audit` repairs, and `.realmfirst grant` refuses such a bot. Altbots on real player accounts are not affected.
- New conf key `RealmFirstTitles.AllowPlayerOptOut` (default 0) and player command `.realmfirst optout on|off|status`: a player can opt the current character out of earning new Realm First achievements, so a Realm First stays open for someone else. Realm Firsts it already holds are kept; opting back in counts only new progress. Stored as the player setting `mod-realm-first-titles` index 0. The other `.realmfirst` subcommands stay GM-only.
- New conf key `RealmFirstTitles.EveryoneCanEarn` (default 0): an `AchievementScript::IsRealmCompleted` hook answers false, so the core never closes a Realm First and every character can earn each one and its title. `RequireCanonicalFirstHolder` is ignored while it is on; the GM, bot, and opt-out gates still apply. Characters that already qualify need the core re-check (`at_login` flag 0x400 or `.achievement checkall`).
- New conf key `RealmFirstTitles.RecheckOnLogin` (default 0): one second after a character a person is playing logs in (not a headless playerbots session, not a random or addclass bot), the module re-runs the core's "reach level", "reach skill", and "complete achievement" checks, and, with `EveryoneCanEarn` on, completes every Realm First the character qualifies for from its own state (level 80 with its class and race, base skill 450 per profession, the four reputation achievements for Northrend Vanguard, and the matching 25-player kill achievement for each raid first). The state check is needed because a criterion saved as complete while a Realm First was closed is skipped by the core forever after, so the core alone never awards it. Stock achievements of those kinds are completed too. The GM, bot, and opt-out gates still apply. Log line `RealmFirstTitles: login recheck for <name> (guid <n>): <n> new Realm First achievement(s), <n> held.`
- New conf key `RealmFirstTitles.RevokeOnChange` (default 0): remove a level 80, class, race, or profession Realm First and its title from a character that no longer qualifies for it. A profession first goes at once when the profession is unlearned (or lowered below 435, the least that reaches 450 with a racial bonus), so losing a racial bonus alone never costs it. Level, class, and race firsts are checked one second after a person logs the character in, outside .gm on, so after a race or faction change the old race first is removed and, with RecheckOnLogin = 1, the new one is granted. Raid firsts and Northrend Vanguard always stay. An opted-out character loses firsts the same way and gets no new ones. Ignored unless EveryoneCanEarn = 1.
- A Realm First a bot completed before this fork stays closed for the realm until that bot's `character_achievement` row is deleted and the worldserver restarts (the core loads realm-wide completions only at startup).
- Custom titles instead of shared stock titles: Paladin 465 grants title 184 `%s the Lightsworn` (was 156 Crusader), Gnome 1404 grants 185 `Tinkmaster %s` (was 113 of Gnomeregan), and the Lich King fallback 4576 grants 186 `%s the Lichbane` (was 173 The Light of Dawn). The stock titles are also granted by other achievements (Argent Tournament 2816 and 2817, 2762, and 4584), and the login sync removes a watched title from any character that lacks its Realm First, so it took them from those earners. Titles 184 to 186 are `chartitles_dbc` rows from the Tofu internal repo (`tofu_2026_11_19_06_custom_titles.sql`) plus the client patch; without them the startup log reports them missing and the three Realm Firsts grant no title.
