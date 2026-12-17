#pragma once

#include "GameInfo.h"

// The list of games shown on the home screen. To add a game: add its entry
// here, its case in GameSessionFactory.cpp and its icon in GameIcon.cpp.
namespace GameCatalog {
    const QVector<GameInfo>& games();
}
