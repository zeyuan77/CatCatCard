#pragma once

enum class TurnOwner
{
    Player,
    AI
};

enum class AppState
{
    Home,
    Shop,
    Rules,
    FunctionMode,
    Playing
};

enum class RulesTab
{
    Basic,
    Scoring,
    FunctionMode,
    FunctionCards
};

enum class RoundState
{
    Playing,
    Settled,
    MatchOver
};

enum class AdvancedPhase
{
    PlayerFunction,
    PlayerNumber,
    AIFunction,
    AINumber
};

// 功能牌响应连锁状态
enum class ChainState
{
    None,
    AwaitingResponse,         // AI 响应玩家功能牌
    AwaitingPlayerResponse,   // 玩家响应 AI 功能牌
    AwaitingDiscard,          // 贪心喵：选择一张手牌丢弃
    AwaitingHandInspect       // 过河拆喵：查看对手手牌并选择丢弃
};
