#pragma once

#include "gameplay/Card.h"
#include "gameplay/Cup.h"
#include "gameplay/FunctionCard.h"

#include <vector>

// 数字牌出牌决策
struct AIMove
{
    bool drawCard = true;
    int cardIndex = -1;
    int cupIndex = -1;
};

// 功能牌出牌决策
struct AIFunctionMove
{
    bool skip = true;          // true = 跳过功能牌阶段
    int cardIndex = -1;        // 选中的功能牌索引
    int targetCupIndex = -1;   // 目标杯位（无需目标时 -1）
};

// AI 响应玩家功能牌的决策
struct AIResponseMove
{
    bool useVeto = false;      // 使用否决喵
    bool useSkip = false;      // 使用跳过喵
};

class AI
{
public:
    AIMove ChooseMove(const std::vector<NumberCard>& hand, const std::vector<Cup>& cups, bool deckHasCards) const;

    /// 选择 AI 功能牌阶段要打出的功能牌
    AIFunctionMove ChooseFunctionMove(
        const std::vector<FunctionCard>& hand,
        const std::vector<Cup>& cups,
        int aiNumberHandSize,
        int recentFunctionCount = 0) const;

    /// 决定 AI 如何响应玩家打出的功能牌
    AIResponseMove DecideResponse(
        const std::vector<FunctionCard>& hand,
        FunctionCardType playerCardType,
        int targetScore) const;

private:
    int ScoreFor(const NumberCard& card, const Cup& cup) const;

    /// 为指定功能牌类型选择最佳目标杯位
    int PickFunctionTarget(const std::vector<Cup>& cups, FunctionCardType type, TurnOwner targetOwner) const;
};
