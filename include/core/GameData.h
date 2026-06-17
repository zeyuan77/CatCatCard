#pragma once

#include "core/GameState.h"
#include "gameplay/Cup.h"
#include "gameplay/Deck.h"
#include "gameplay/FunctionCard.h"
#include "gameplay/Player.h"

#include <deque>
#include <vector>

// 对局模型数据：一局/一场对战的可序列化状态。
// 不含 UI 交互态（选中、拖拽、动画）和应用导航态（appState/paused），
// 这些留在 Game 中。后续存档/读档只需序列化本结构体。
struct GameData
{
    // 普通模式
    Deck deck;
    Player player;
    Player aiPlayer;
    std::vector<Cup> cups;
    TurnOwner currentTurn = TurnOwner::Player;
    RoundState roundState = RoundState::Playing;

    // 功能牌模式
    FunctionDeck functionDeck;
    std::vector<FunctionCard> playerFunctionHand;
    std::vector<FunctionCard> aiFunctionHand;
    bool playerSkipNextFunctionTurn = false;
    bool aiSkipNextFunctionTurn = false;
    bool playerSkipNextNumberTurn = false;
    bool aiSkipNextNumberTurn = false;
    AdvancedPhase advancedPhase = AdvancedPhase::PlayerFunction;

    // 最近打出的功能牌历史（最多 5 张），供顺手牵喵使用
    std::deque<FunctionCard> recentFunctionCards;
};
