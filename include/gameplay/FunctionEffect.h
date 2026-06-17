#pragma once

#include "core/GameState.h"
#include "gameplay/Card.h"
#include "gameplay/Cup.h"
#include "gameplay/FunctionCard.h"
#include "gameplay/Player.h"

#include <deque>
#include <string>
#include <vector>

// 前置声明
class Deck;
class FunctionDeck;

// 功能牌效果执行上下文
struct EffectContext
{
    std::vector<Cup>& cups;
    Player& sourcePlayer;         // 使用者
    Player& opponentPlayer;       // 对方
    bool& sourceSkipNext;         // 使用者下回合是否跳过功能牌阶段
    bool& opponentSkipNext;       // 对方下回合是否跳过功能牌阶段
    bool& sourceSkipNextNumber;   // 使用者下回合是否跳过数字牌阶段
    bool& opponentSkipNextNumber; // 对方下回合是否跳过数字牌阶段
    int targetCupIndex = -1;      // 目标杯位，-1 表示无目标
    CardColor recolorColor = CardColor::White; // 变色喵目标颜色
    bool isAI = false;            // 是否是 AI 使用的

    // 发财喵/贪心喵：摸数字牌/功能牌需要的引用
    Deck* numberDeck = nullptr;
    FunctionDeck* functionDeck = nullptr;
    std::vector<FunctionCard>* sourceFunctionHand = nullptr;
    std::vector<FunctionCard>* opponentFunctionHand = nullptr;   // 过河拆喵查看目标

    // 顺手牵喵：功能牌历史
    std::deque<FunctionCard>* recentFunctionCards = nullptr;
};

// 功能牌效果执行结果
struct EffectOutput
{
    std::string message;
};

/// 执行指定类型的功能牌效果
EffectOutput ExecuteFunctionEffect(FunctionCardType type, const EffectContext& ctx);

/// 获取功能牌名称（用于消息拼接）
const std::string& GetFunctionCardName(FunctionCardType type);
