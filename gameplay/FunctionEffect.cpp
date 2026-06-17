#include "gameplay/FunctionEffect.h"
#include "gameplay/Deck.h"
#include "gameplay/FunctionCard.h"
#include "gameplay/Rules.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <unordered_map>

namespace
{

// 功能牌名称表
const std::unordered_map<FunctionCardType, std::string>& CardNames()
{
    static const std::unordered_map<FunctionCardType, std::string> names = {
        {FunctionCardType::Excite, "兴奋喵"},
        {FunctionCardType::Freeze, "冰冻喵"},
        {FunctionCardType::Fortune, "发财喵"},
        {FunctionCardType::Shrink, "变小喵"},
        {FunctionCardType::Recolor, "变色喵"},
        {FunctionCardType::Veto, "否决喵"},
        {FunctionCardType::Demolish, "拆迁喵"},
        {FunctionCardType::Bankrupt, "破产喵"},
        {FunctionCardType::Greed, "贪心喵"},
        {FunctionCardType::Skip, "跳过喵"},
        {FunctionCardType::Sabotage, "过河拆喵"},
        {FunctionCardType::Steal, "顺手牵喵"},
    };
    return names;
}

// 清空杯位数据（保留 forcedCardValue 兼容，全部重置）
void ClearCup(Cup& cup)
{
    cup.occupied = false;
    cup.placedCard.reset();
    cup.owner.reset();
    cup.score = 0;
    cup.forcedCardValue.reset();
}

// 从数字牌堆摸一张牌加入手牌
void DrawOneNumberCard(Deck& deck, Player& player)
{
    if (const std::optional<NumberCard> card = deck.Draw())
        player.hand.push_back(*card);
}

// 格式化消息：AI 使用
std::string AIMsg(const std::string& cardName, const std::string& action)
{
    return "AI 使用" + cardName + action;
}

} // anonymous namespace

EffectOutput ExecuteFunctionEffect(FunctionCardType type, const EffectContext& ctx)
{
    const bool ai = ctx.isAI;
    const auto& name = CardNames().at(type);

    switch (type)
    {
    // ----------------------------------------------------------------
    // 跳过喵：使对方下回合跳过数字牌阶段
    // ----------------------------------------------------------------
    case FunctionCardType::Skip:
    {
        ctx.opponentSkipNextNumber = true;
        if (ai)
            return {AIMsg(name, "，你的下回合数字牌阶段被跳过")};
        return {"已使用：" + name + "，AI 下回合数字牌阶段将被跳过"};
    }

    // ----------------------------------------------------------------
    // 拆迁喵：拆掉并丢弃对方一个已放置的喵
    // ----------------------------------------------------------------
    case FunctionCardType::Demolish:
    {
        ClearCup(ctx.cups[ctx.targetCupIndex]);
        if (ai)
            return {AIMsg(name, "拆掉了你的杯位")};
        return {name + "已拆掉目标杯位"};
    }

    // ----------------------------------------------------------------
    // 过河拆喵：查看对手手牌 → 选择丢弃
    //   AI 路径：自动丢弃对手最高威胁牌
    //   玩家路径：由 Game 层触发 ChainState::AwaitingHandInspect
    // ----------------------------------------------------------------
    case FunctionCardType::Sabotage:
    {
        if (ai)
        {
            // AI：检查对手数字牌和功能牌，丢弃更有价值的
            const int numCount = static_cast<int>(ctx.opponentPlayer.hand.size());
            const int funCount = ctx.opponentFunctionHand ? static_cast<int>(ctx.opponentFunctionHand->size()) : 0;
            if (funCount > 0)
            {
                FunctionCard discarded = ctx.opponentFunctionHand->back();
                ctx.opponentFunctionHand->pop_back();
                return {AIMsg(name, "丢弃了你的一张功能牌")};
            }
            else if (numCount > 0)
            {
                // 丢弃最高点数数字牌
                auto maxIt = std::max_element(ctx.opponentPlayer.hand.begin(), ctx.opponentPlayer.hand.end(),
                    [](const NumberCard& a, const NumberCard& b) { return a.value < b.value; });
                ctx.opponentPlayer.hand.erase(maxIt);
                return {AIMsg(name, "丢弃了你的一张数字牌")};
            }
            return {AIMsg(name, "但对手没有可丢弃的牌")};
        }
        // 玩家路径：效果返回提示，实际查看/丢弃由 Game 层处理
        return {name + "：请查看对手手牌，选择一张丢弃"};
    }

    // ----------------------------------------------------------------
    // 冰冻喵：使对方下回合跳过功能牌阶段
    // ----------------------------------------------------------------
    case FunctionCardType::Freeze:
    {
        ctx.opponentSkipNext = true;
        if (ai)
            return {AIMsg(name, "，你的下回合功能牌阶段被跳过")};
        return {"已使用：" + name + "，AI 下一回合功能牌阶段被跳过"};
    }

    // ----------------------------------------------------------------
    // 变小喵：使对方的一个已放置喵变为 1 分（格子效果维持不变）
    // ----------------------------------------------------------------
    case FunctionCardType::Shrink:
    {
        Cup& target = ctx.cups[ctx.targetCupIndex];
        target.forcedCardValue = 1;
        // 重新计算得分
        if (target.placedCard)
        {
            target.score = Rules::CalculateScore(*target.placedCard, target);
        }
        if (ai)
            return {AIMsg(name, "使你的杯位变为 1 分")};
        return {name + "：目标杯位变为 1 分（格子效果维持不变）"};
    }

    // ----------------------------------------------------------------
    // 破产喵：双方丢弃所有数字牌
    // ----------------------------------------------------------------
    case FunctionCardType::Bankrupt:
    {
        const int srcCount = static_cast<int>(ctx.sourcePlayer.hand.size());
        const int oppCount = static_cast<int>(ctx.opponentPlayer.hand.size());
        ctx.sourcePlayer.hand.clear();
        ctx.opponentPlayer.hand.clear();
        if (ai)
            return {AIMsg(name, "，双方丢弃了所有数字牌")};
        return {name + "：双方丢弃了所有数字牌（共" + std::to_string(srcCount + oppCount) + "张）"};
    }

    // ----------------------------------------------------------------
    // 顺手牵喵：从功能牌历史随机抽一张
    // ----------------------------------------------------------------
    case FunctionCardType::Steal:
    {
        if (!ctx.recentFunctionCards || ctx.recentFunctionCards->empty())
        {
            return {name + "：没有可牵走的功能牌"};
        }
        // 随机抽一张
        const int idx = std::rand() % static_cast<int>(ctx.recentFunctionCards->size());
        FunctionCard stolen = (*ctx.recentFunctionCards)[idx];
        ctx.recentFunctionCards->erase(ctx.recentFunctionCards->begin() + idx);
        // 加入使用者手牌
        if (ctx.sourceFunctionHand)
            ctx.sourceFunctionHand->push_back(stolen);

        if (ai)
            return {AIMsg(name, "牵走了功能牌：" + stolen.name)};
        return {name + "：牵走了功能牌 " + stolen.name};
    }

    // ----------------------------------------------------------------
    // 变色喵：指定格子变为其他颜色
    // ----------------------------------------------------------------
    case FunctionCardType::Recolor:
    {
        ctx.cups[ctx.targetCupIndex].color = ctx.recolorColor;
        // 重新计算得分
        if (ctx.cups[ctx.targetCupIndex].placedCard)
        {
            ctx.cups[ctx.targetCupIndex].score = Rules::CalculateScore(
                *ctx.cups[ctx.targetCupIndex].placedCard, ctx.cups[ctx.targetCupIndex]);
        }
        if (ai)
            return {AIMsg(name, "改变了你的格子颜色")};
        return {name + "已改变目标格子颜色！"};
    }

    // ----------------------------------------------------------------
    // 发财喵：获得两张数字牌
    // ----------------------------------------------------------------
    case FunctionCardType::Fortune:
    {
        int drawn = 0;
        if (ctx.numberDeck)
        {
            for (int i = 0; i < 2; ++i)
            {
                if (ctx.numberDeck->HasCards())
                {
                    DrawOneNumberCard(*ctx.numberDeck, ctx.sourcePlayer);
                    ++drawn;
                }
            }
        }
        if (ai)
            return {AIMsg(name, "摸了 " + std::to_string(drawn) + " 张数字牌")};
        return {name + "：摸了 " + std::to_string(drawn) + " 张数字牌"};
    }

    // ----------------------------------------------------------------
    // 贪心喵：获得两张功能牌，之后从手牌中选择一张丢弃
    //  注意：实际丢弃步骤在 Game 层的 ChainState 中完成。
    //  此处只执行摸功能牌部分。
    // ----------------------------------------------------------------
    case FunctionCardType::Greed:
    {
        int drawn = 0;
        if (ctx.functionDeck && ctx.sourceFunctionHand)
        {
            for (int i = 0; i < 2; ++i)
            {
                if (ctx.functionDeck->HasCards())
                {
                    if (const std::optional<FunctionCard> card = ctx.functionDeck->Draw())
                    {
                        ctx.sourceFunctionHand->push_back(*card);
                        ++drawn;
                    }
                }
            }
        }
        if (ai)
        {
            // AI 自动丢弃一张最低价值牌
            return {AIMsg(name, "摸了 " + std::to_string(drawn) + " 张功能牌")};
        }
        return {name + "：摸了 " + std::to_string(drawn) + " 张功能牌，请选择一张手牌丢弃"};
    }

    // ----------------------------------------------------------------
    // 兴奋喵：本回合可打出两张数字牌
    // ----------------------------------------------------------------
    case FunctionCardType::Excite:
    {
        ctx.sourcePlayer.extraNumberPlaysThisTurn = 1;
        if (ai)
            return {AIMsg(name, "，本回合可打出两张数字牌")};
        return {name + "：本回合可打出两张数字牌！"};
    }

    default:
        return {name + " 的效果尚未接入"};
    }
}

const std::string& GetFunctionCardName(FunctionCardType type)
{
    static const std::string fallback = "未知喵";
    const auto it = CardNames().find(type);
    return it != CardNames().end() ? it->second : fallback;
}
