#pragma once

#include "core/GameState.h"
#include "gameplay/Card.h"

#include <optional>

struct Cup
{
    CardColor color = CardColor::White;
    bool occupied = false;
    std::optional<NumberCard> placedCard;
    std::optional<TurnOwner> owner;
    int score = 0;
    // 变小喵：强制将已放置卡牌点数视为该值，格子倍率照常
    std::optional<int> forcedCardValue;
};
