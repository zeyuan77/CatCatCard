#pragma once

#include "gameplay/Card.h"

#include <vector>

struct Player
{
    std::vector<NumberCard> hand;
    int roundsWon = 0;
    int functionBonusScore = 0;    // 功能牌提供的额外分数（如发财喵），每回合重置
    int extraNumberPlaysThisTurn = 0; // 兴奋喵：本回合可额外放置的数字牌次数
};
