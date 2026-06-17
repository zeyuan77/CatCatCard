#include "gameplay/AI.h"

#include "gameplay/Rules.h"

#include <algorithm>
#include <cstdlib>
#include <limits>

AIMove AI::ChooseMove(const std::vector<NumberCard>& hand, const std::vector<Cup>& cups, bool deckHasCards) const
{
    AIMove best;
    int bestScore = std::numeric_limits<int>::min();

    for (int cardIndex = 0; cardIndex < static_cast<int>(hand.size()); ++cardIndex)
    {
        for (int cupIndex = 0; cupIndex < static_cast<int>(cups.size()); ++cupIndex)
        {
            if (cups[cupIndex].occupied)
                continue;

            const int score = ScoreFor(hand[cardIndex], cups[cupIndex]);
            if (score > bestScore)
            {
                bestScore = score;
                best = {false, cardIndex, cupIndex};
            }
        }
    }

    if (bestScore <= 0 && deckHasCards)
        return {true, -1, -1};

    return best;
}

int AI::ScoreFor(const NumberCard& card, const Cup& cup) const
{
    return Rules::CalculateScore(card, cup);
}

// ============================================================================
// 功能牌决策
// ============================================================================

AIFunctionMove AI::ChooseFunctionMove(
    const std::vector<FunctionCard>& hand,
    const std::vector<Cup>& cups,
    int aiNumberHandSize,
    int recentFunctionCount) const
{
    bool hasPlayable = false;
    for (const auto& card : hand)
    {
        if (card.type != FunctionCardType::Veto) { hasPlayable = true; break; }
    }
    if (!hasPlayable)
        return {true, -1, -1};

    int playableCount = 0;
    for (const auto& card : hand)
        if (card.type != FunctionCardType::Veto) ++playableCount;
    const int playChance = 50 + playableCount * 10;
    if ((std::rand() % 100) >= playChance)
        return {true, -1, -1};

    int chosenIndex = -1;
    int chosenTarget = -1;
    int bestImpact = -1;

    for (int i = 0; i < static_cast<int>(hand.size()); ++i)
    {
        const FunctionCardType type = hand[i].type;
        if (type == FunctionCardType::Veto)
            continue;

        int impact = 0;
        int target = -1;

        switch (type)
        {
        // -------- 目标型 --------
        case FunctionCardType::Demolish:
            target = PickFunctionTarget(cups, type, TurnOwner::Player);
            if (target >= 0)
            {
                impact = cups[target].score;
                if (cups[target].placedCard && cups[target].color == cups[target].placedCard->color)
                    impact = impact * 3 / 2;
            }
            break;

        case FunctionCardType::Shrink:
            // 变小喵：目标变为 1 分，按损失的分差评估
            target = PickFunctionTarget(cups, type, TurnOwner::Player);
            if (target >= 0 && cups[target].placedCard)
            {
                const int currentScore = cups[target].score;
                // 预估变小后得分：基础1分×格子倍率
                const int afterShrink = (cups[target].color == CardColor::White) ? 1
                    : (cups[target].color == cups[target].placedCard->color) ? 2 : 0;
                impact = currentScore - afterShrink;
            }
            break;

        case FunctionCardType::Recolor:
            target = PickFunctionTarget(cups, type, TurnOwner::Player);
            if (target >= 0)
                impact = cups[target].score;
            break;

        // -------- 即时牌 --------
        case FunctionCardType::Freeze:
            // 冰冻喵：对方功能牌手牌越多越有价值
            impact = 4;
            break;

        case FunctionCardType::Fortune:
            // 发财喵：数字牌越多价值越高，但手牌少时更急需
            if (aiNumberHandSize <= 2)
                impact = 7;
            else
                impact = 4;
            break;

        case FunctionCardType::Skip:
            // 跳过喵：跳过数字牌阶段，对方手牌越多价值越高
            impact = 5;
            break;

        case FunctionCardType::Bankrupt:
            // 破产喵：对方数字牌越多价值越高
            impact = 4;
            break;

        case FunctionCardType::Greed:
            // 贪心喵：摸 2 功能牌，需要有功能牌手牌可弃时才划算
            impact = 6;
            break;

        case FunctionCardType::Excite:
            // 兴奋喵：有数字牌时可用
            if (aiNumberHandSize > 0)
                impact = 6;
            break;

        case FunctionCardType::Sabotage:
            // 过河拆喵：查看并丢弃对手手牌
            impact = 5;
            break;

        case FunctionCardType::Steal:
            // 顺手牵喵：有历史牌可偷时用
            if (recentFunctionCount > 0)
                impact = recentFunctionCount * 2;
            break;

        default:
            break;
        }

        if (impact > bestImpact)
        {
            bestImpact = impact;
            chosenIndex = i;
            chosenTarget = target;
        }
    }

    if (chosenIndex < 0 || bestImpact < 2)
        return {true, -1, -1};

    return {false, chosenIndex, chosenTarget};
}

int AI::PickFunctionTarget(const std::vector<Cup>& cups, FunctionCardType type, TurnOwner targetOwner) const
{
    int bestIndex = -1;
    int bestValue = -1;

    for (int i = 0; i < static_cast<int>(cups.size()); ++i)
    {
        if (!cups[i].occupied)
            continue;
        if (cups[i].owner != targetOwner)
            continue;

        int metric = -1;
        switch (type)
        {
        case FunctionCardType::Demolish:
            metric = cups[i].score;
            if (cups[i].placedCard && cups[i].color == cups[i].placedCard->color)
                metric = metric * 3 / 2;
            break;

        case FunctionCardType::Shrink:
            metric = cups[i].placedCard ? cups[i].placedCard->value : 0;
            // 同色杯损失更大
            if (cups[i].placedCard && cups[i].color == cups[i].placedCard->color)
                metric *= 2;
            break;

        case FunctionCardType::Recolor:
            if (cups[i].placedCard && cups[i].color == cups[i].placedCard->color)
                metric = cups[i].score;
            else
                metric = 0;
            break;

        default:
            metric = cups[i].score;
        }

        if (metric > bestValue)
        {
            bestValue = metric;
            bestIndex = i;
        }
    }
    return bestIndex;
}

AIResponseMove AI::DecideResponse(
    const std::vector<FunctionCard>& hand,
    FunctionCardType playerCardType,
    int targetScore) const
{
    int threatLevel = 0;
    switch (playerCardType)
    {
    case FunctionCardType::Demolish:
    case FunctionCardType::Shrink:
    case FunctionCardType::Bankrupt:
        threatLevel = targetScore;
        break;
    case FunctionCardType::Steal:
        threatLevel = 5; // 功能牌被偷威胁较大
        break;
    case FunctionCardType::Skip:
        threatLevel = 4; // 跳过数字牌阶段
        break;
    case FunctionCardType::Greed:
        threatLevel = 4; // 摸功能牌+丢弃
        break;
    case FunctionCardType::Fortune:
        threatLevel = 3; // 摸数字牌
        break;
    case FunctionCardType::Freeze:
        threatLevel = 3; // 跳过功能牌阶段
        break;
    case FunctionCardType::Recolor:
        threatLevel = targetScore;
        break;
    case FunctionCardType::Excite:
        threatLevel = 2;
        break;
    case FunctionCardType::Sabotage:
        threatLevel = 4; // 手牌被查看并丢弃
        break;
    default:
        threatLevel = 3;
    }

    // 否决喵
    const auto veto = std::find_if(hand.begin(), hand.end(),
        [](const FunctionCard& card) { return card.type == FunctionCardType::Veto; });
    if (veto != hand.end())
    {
        const int vetoChance = threatLevel >= 5 ? 100 : 40 + threatLevel * 10;
        if ((std::rand() % 100) < vetoChance)
            return {true, false};
    }

    // 跳过喵（跳过数字牌阶段）
    const auto skip = std::find_if(hand.begin(), hand.end(),
        [](const FunctionCard& card) { return card.type == FunctionCardType::Skip; });
    if (skip != hand.end())
    {
        const int skipChance = threatLevel >= 5 ? 40 : threatLevel >= 3 ? 25 : 15;
        if ((std::rand() % 100) < skipChance)
            return {false, true};
    }

    return {false, false};
}
