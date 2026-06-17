#include "gameplay/FunctionCard.h"

#include <algorithm>
#include <array>
#include <chrono>

namespace
{
const std::array<FunctionCard, 12>& FunctionDefinitions()
{
    static const std::array<FunctionCard, 12> definitions = {{
        {FunctionCardType::Excite, FunctionEffectTiming::Immediate, "兴奋喵", "本回合可打出两张数字牌。", "images/function_cards/excite.jpg"},
        {FunctionCardType::Freeze, FunctionEffectTiming::Immediate, "冰冻喵", "使对方下回合跳过功能牌阶段。", "images/function_cards/freeze.jpg"},
        {FunctionCardType::Fortune, FunctionEffectTiming::Immediate, "发财喵", "获得两张数字牌。", "images/function_cards/fortune.jpg"},
        {FunctionCardType::Shrink, FunctionEffectTiming::RequiresTarget, "变小喵", "使对方的一个已放置喵变为 1 分（当前格子效果维持不变）。", "images/function_cards/shrink.jpg"},
        {FunctionCardType::Recolor, FunctionEffectTiming::RequiresTarget, "变色喵", "指定一个格子，可以将其改为其他颜色（包括变成普通格）。", "images/function_cards/recolor.jpg"},
        {FunctionCardType::Veto, FunctionEffectTiming::Reaction, "否决喵", "当对方宣称打出一张功能牌时，可以使用否决使该功能牌失效。", "images/function_cards/veto.jpg"},
        {FunctionCardType::Demolish, FunctionEffectTiming::RequiresTarget, "拆迁喵", "拆掉并丢弃对方一个已放置的喵。", "images/function_cards/demolish.jpg"},
        {FunctionCardType::Bankrupt, FunctionEffectTiming::Immediate, "破产喵", "双方丢弃所有数字牌。", "images/function_cards/bankrupt.jpg"},
        {FunctionCardType::Greed, FunctionEffectTiming::Immediate, "贪心喵", "获得两张功能牌，之后从手牌（数字/功能）中选择一张丢弃。", "images/function_cards/greed.jpg"},
        {FunctionCardType::Skip, FunctionEffectTiming::Immediate, "跳过喵", "使对方下回合跳过数字牌阶段。", "images/function_cards/skip.jpg"},
        {FunctionCardType::Sabotage, FunctionEffectTiming::Immediate, "过河拆喵", "查看对手任意 3 张手牌后，选择其中一张丢弃。", "images/function_cards/sabotage.jpg"},
        {FunctionCardType::Steal, FunctionEffectTiming::Immediate, "顺手牵喵", "从双方打出的最近 5 张功能牌中随机抽走一张加入己方手牌。", "images/function_cards/steal.jpg"},
    }};
    return definitions;
}
}

FunctionDeck::FunctionDeck()
    : random_(static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count()))
{
    Reset();
}

void FunctionDeck::Reset()
{
    cards_.clear();
    for (const FunctionCard& card : FunctionDefinitions())
        cards_.push_back(card);

    std::shuffle(cards_.begin(), cards_.end(), random_);
}

bool FunctionDeck::HasCards() const
{
    return !cards_.empty();
}

std::optional<FunctionCard> FunctionDeck::Draw()
{
    if (cards_.empty())
        return std::nullopt;

    FunctionCard card = cards_.back();
    cards_.pop_back();
    return card;
}

std::optional<FunctionCard> FunctionDeck::Take(FunctionCardType type)
{
    const auto found = std::find_if(cards_.begin(), cards_.end(), [type](const FunctionCard& card) {
        return card.type == type;
    });
    if (found == cards_.end())
        return std::nullopt;

    FunctionCard card = *found;
    cards_.erase(found);
    return card;
}

int FunctionDeck::Count() const
{
    return static_cast<int>(cards_.size());
}

const FunctionCard& FunctionCardDefinition(FunctionCardType type)
{
    const auto& definitions = FunctionDefinitions();
    const auto found = std::find_if(definitions.begin(), definitions.end(), [type](const FunctionCard& card) {
        return card.type == type;
    });
    return found != definitions.end() ? *found : definitions.front();
}

std::vector<FunctionCardType> AllFunctionCardTypes()
{
    std::vector<FunctionCardType> types;
    for (const FunctionCard& card : FunctionDefinitions())
        types.push_back(card.type);
    return types;
}
