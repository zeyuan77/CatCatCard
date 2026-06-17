#pragma once

#include "gameplay/Card.h"
#include "gameplay/Cup.h"

namespace Rules
{
inline int CalculateScore(const NumberCard& card, const Cup& cup)
{
    // 变小喵：强制将已放置卡牌点数视为 1（格子倍率照常）
    const int effectiveValue = cup.forcedCardValue ? *cup.forcedCardValue : card.value;

    int score;
    if (cup.color == CardColor::White)
        score = effectiveValue;
    else if (cup.color == card.color)
        score = effectiveValue * 2;
    else
        score = 0;

    return score;
}
}
