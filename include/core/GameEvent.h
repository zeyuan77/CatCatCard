#pragma once

#include "core/GameState.h"
#include "gameplay/FunctionCard.h"

#include <optional>

// 游戏事件类型：游戏循环中可被发布并被监听者响应的离散事件。
// 反应型功能牌（如否决喵）在事件被消费前插队处理，是其干净实现的基础。
enum class GameEventType
{
    CardPlaced,        // 数字牌放入杯位
    TurnEnded,         // 一方回合结束
    RoundSettled,      // 本轮结算
    FunctionCardUsed,  // 功能牌被使用（效果生效前可被否决）
    FunctionTurnEnded  // 功能牌模式一方回合结束
};

struct GameEvent
{
    GameEventType type;
    TurnOwner source = TurnOwner::Player;        // 触发方
    std::optional<FunctionCardType> functionCard; // 仅 FunctionCardUsed 有效
    int cupIndex = -1;                            // 涉及的杯位（无则 -1）
    bool cancelled = false;                       // 被反应型效果取消后置真
};
