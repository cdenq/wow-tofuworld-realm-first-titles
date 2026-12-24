/*
 * AzerothCore Module: mod-realm-first-titles, Tofu fork: what other modules may ask it.
 * License: GNU AGPL v3
 */

#ifndef MOD_REALM_FIRST_TITLES_H
#define MOD_REALM_FIRST_TITLES_H

#include "Define.h"

namespace RealmFirstTitles
{
    // The CharTitles id this module grants with an achievement under the loaded conf, or 0 when it grants none. The conf is read at startup and by .reload config.
    uint32 TitleForAchievement(uint32 achievementId);
}

#endif
