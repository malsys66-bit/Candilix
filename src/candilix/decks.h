#pragma once

#include <QtGlobal>

#include "control/controlobject.h"

namespace candilix {

inline ConfigKey fourDecksKey() {
    return ConfigKey(QStringLiteral("[Skin]"), QStringLiteral("show_4decks"));
}

/// How many decks are on the screen. A song must never go to a deck that
/// can't be seen, because it can't be stopped or removed there.
inline int visibleDecks(int allDecks) {
    const auto key = fourDecksKey();
    if (allDecks > 2 && ControlObject::exists(key) && ControlObject::get(key) <= 0) {
        return 2;
    }
    return allDecks;
}

} // namespace candilix
