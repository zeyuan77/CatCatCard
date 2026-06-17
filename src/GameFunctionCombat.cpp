#include "core/Game.h"

#include "core/Constants.h"
#include "gameplay/FunctionEffect.h"
#include "gameplay/FunctionCard.h"
#include "gameplay/Deck.h"

#include <algorithm>
#include <cstdlib>

// ============================================================================
// 响应连锁：玩家出功能牌 → AI 响应窗口
// ============================================================================

void Game::BeginResponseWindow(int cardIndex, int cupTarget)
{
    pendingCardIndex_ = cardIndex;
    pendingTarget_ = cupTarget;
    chainState_ = ChainState::AwaitingResponse;
    functionModeMessage_ = "等待对方响应……";
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    aiClock_.restart();
}

void Game::RunAIResponse()
{
    if (pendingCardIndex_ < 0 || pendingCardIndex_ >= static_cast<int>(data_.playerFunctionHand.size()))
    {
        chainState_ = ChainState::None;
        pendingCardIndex_ = -1;
        return;
    }

    const FunctionCardType playerCardType = data_.playerFunctionHand[pendingCardIndex_].type;
    const int targetScore = (pendingTarget_ >= 0) ? data_.cups[pendingTarget_].score : 0;
    const AIResponseMove response = ai_.DecideResponse(data_.aiFunctionHand, playerCardType, targetScore);

    // ---------- AI 用否决喵取消玩家牌 ----------
    if (response.useVeto)
    {
        const auto veto = std::find_if(data_.aiFunctionHand.begin(), data_.aiFunctionHand.end(),
            [](const FunctionCard& card) { return card.type == FunctionCardType::Veto; });
        if (veto != data_.aiFunctionHand.end())
        {
            // 被否决的玩家功能牌 + AI 的否决喵一并进入历史
            RecordFunctionCardToHistory(data_.playerFunctionHand[pendingCardIndex_]);
            RecordFunctionCardToHistory(*veto);
            data_.playerFunctionHand.erase(data_.playerFunctionHand.begin() + pendingCardIndex_);
            data_.aiFunctionHand.erase(veto);
            pendingCardIndex_ = -1;
            chainState_ = ChainState::None;
            functionModeMessage_ = "AI 使用否决喵取消了你的功能牌";
            return;
        }
    }

    // ---------- AI 用跳过喵反制（跳过玩家数字牌阶段）----------
    if (response.useSkip)
    {
        const auto skip = std::find_if(data_.aiFunctionHand.begin(), data_.aiFunctionHand.end(),
            [](const FunctionCard& card) { return card.type == FunctionCardType::Skip; });
        if (skip != data_.aiFunctionHand.end())
        {
            RecordFunctionCardToHistory(*skip);
            data_.aiFunctionHand.erase(skip);
            data_.playerSkipNextNumberTurn = true;
            functionModeMessage_ = "AI 响应使用跳过喵，你下回合数字牌阶段被跳过";
        }
    }

    ResolveFunctionChain();
}

void Game::ResolveFunctionChain()
{
    if (pendingCardIndex_ < 0 || pendingCardIndex_ >= static_cast<int>(data_.playerFunctionHand.size()))
    {
        chainState_ = ChainState::None;
        pendingCardIndex_ = -1;
        return;
    }

    const FunctionCardType type = data_.playerFunctionHand[pendingCardIndex_].type;

    EffectContext ctx{
        data_.cups,
        data_.player,
        data_.aiPlayer,
        data_.playerSkipNextFunctionTurn,
        data_.aiSkipNextFunctionTurn,
        data_.playerSkipNextNumberTurn,
        data_.aiSkipNextNumberTurn,
        pendingTarget_,
        recolorSelectedColor_,
        false, // isAI = false（玩家出牌）
        &data_.deck,          // numberDeck
        &data_.functionDeck,  // functionDeck
        &data_.playerFunctionHand, // sourceFunctionHand
        &data_.aiFunctionHand,     // opponentFunctionHand
        &data_.recentFunctionCards // recentFunctionCards
    };
    auto result = ExecuteFunctionEffect(type, ctx);
    functionModeMessage_ = result.message;

    const FunctionCard playedCard = data_.playerFunctionHand[pendingCardIndex_];
    const bool isGreed = (type == FunctionCardType::Greed);
    const bool isSabotage = (type == FunctionCardType::Sabotage);

    data_.playerFunctionHand.erase(data_.playerFunctionHand.begin() + pendingCardIndex_);
    pendingCardIndex_ = -1;
    chainState_ = ChainState::None;
    selectedFunctionCardIndex_ = -1;

    // 记录历史（顺手牵喵要等结算完成后再记，避免抽到刚打出的自己）
    if (type != FunctionCardType::Steal)
    {
        RecordFunctionCardToHistory(playedCard);
    }

    // 贪心喵：进入丢弃选择阶段
    if (isGreed)
    {
        BeginDiscardAfterGreed();
    }

    // 过河拆喵（玩家使用）：触发查看对手手牌
    if (isSabotage)
    {
        BeginHandInspect(TurnOwner::AI);
    }

    // 顺手牵喵：结算完成后自身也进入历史池
    if (type == FunctionCardType::Steal)
    {
        RecordFunctionCardToHistory(playedCard);
    }
}

// ============================================================================
// 响应连锁：AI 出功能牌 → 玩家响应窗口
// ============================================================================

void Game::BeginPlayerResponseWindow(int aiCardIndex, int cupTarget)
{
    aiPendingCardIndex_ = aiCardIndex;
    pendingTarget_ = cupTarget;
    chainState_ = ChainState::AwaitingPlayerResponse;
    const auto& card = data_.aiFunctionHand[aiCardIndex];
    functionModeMessage_ = "AI 使用了 " + card.name + "！使用否决喵/跳过喵反制，或点击「不响应」";
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    aiClock_.restart();
}

void Game::ResolveAIFunctionChain()
{
    if (aiPendingCardIndex_ < 0 || aiPendingCardIndex_ >= static_cast<int>(data_.aiFunctionHand.size()))
    {
        chainState_ = ChainState::None;
        aiPendingCardIndex_ = -1;
        return;
    }

    const FunctionCardType type = data_.aiFunctionHand[aiPendingCardIndex_].type;
    // 玩家否决喵已取消该牌
    if (type == FunctionCardType::Veto && pendingTarget_ == -999)
    {
        chainState_ = ChainState::None;
        aiPendingCardIndex_ = -1;
        return;
    }

    EffectContext ctx{
        data_.cups,
        data_.aiPlayer,
        data_.player,
        data_.aiSkipNextFunctionTurn,
        data_.playerSkipNextFunctionTurn,
        data_.aiSkipNextNumberTurn,
        data_.playerSkipNextNumberTurn,
        pendingTarget_,
        recolorSelectedColor_,
        true, // isAI = true（AI 出牌）
        &data_.deck,          // numberDeck
        &data_.functionDeck,  // functionDeck
        &data_.aiFunctionHand,     // sourceFunctionHand
        &data_.playerFunctionHand, // opponentFunctionHand
        &data_.recentFunctionCards // recentFunctionCards
    };
    auto result = ExecuteFunctionEffect(type, ctx);
    functionModeMessage_ = result.message;

    const FunctionCard playedCard = data_.aiFunctionHand[aiPendingCardIndex_];
    const bool isGreed = (type == FunctionCardType::Greed);

    data_.aiFunctionHand.erase(data_.aiFunctionHand.begin() + aiPendingCardIndex_);
    aiPendingCardIndex_ = -1;
    chainState_ = ChainState::None;

    // 记录历史（顺手牵喵要等结算完成后再记）
    if (type != FunctionCardType::Steal)
    {
        RecordFunctionCardToHistory(playedCard);
    }

    aiClock_.restart(); // 给 AI 一小段延迟后再次决策

    // AI 贪心喵：自动丢弃最低价值牌
    if (isGreed)
    {
        if (!data_.aiFunctionHand.empty())
        {
            auto it = std::find_if(data_.aiFunctionHand.begin(), data_.aiFunctionHand.end(),
                [](const FunctionCard& c) { return c.type != FunctionCardType::Veto; });
            if (it == data_.aiFunctionHand.end())
                it = data_.aiFunctionHand.end() - 1;
            data_.aiFunctionHand.erase(it);
            functionModeMessage_ += " AI 丢弃了一张功能牌";
        }
        else if (!data_.aiPlayer.hand.empty())
        {
            auto minIt = std::min_element(data_.aiPlayer.hand.begin(), data_.aiPlayer.hand.end(),
                [](const NumberCard& a, const NumberCard& b) { return a.value < b.value; });
            data_.aiPlayer.hand.erase(minIt);
            functionModeMessage_ += " AI 丢弃了一张数字牌";
        }
    }

    // 顺手牵喵（AI 使用）：结算完成后自身也进入历史池
    if (type == FunctionCardType::Steal)
    {
        RecordFunctionCardToHistory(playedCard);
    }
}

// ============================================================================
// 功能牌历史追踪
// ============================================================================

void Game::RecordFunctionCardToHistory(const FunctionCard& card)
{
    if (data_.recentFunctionCards.size() >= 5)
        data_.recentFunctionCards.pop_front();
    data_.recentFunctionCards.push_back(card);
}

// ============================================================================
// 贪心喵：丢弃选择
// ============================================================================

void Game::BeginDiscardAfterGreed()
{
    const bool hasFunctionCards = !data_.playerFunctionHand.empty();
    const bool hasNumberCards = !data_.player.hand.empty();

    if (!hasFunctionCards && !hasNumberCards)
    {
        functionModeMessage_ = "贪心喵：没有可丢弃的手牌，效果结束";
        return;
    }

    // 牌面要求"从手牌（数字/功能）中选择一张丢弃"，两种类型都允许
    chainState_ = ChainState::AwaitingDiscard;
    greedDiscardingFunction_ = hasFunctionCards; // 默认选中功能牌（如果存在）
    if (hasFunctionCards && hasNumberCards)
        functionModeMessage_ = "贪心喵：请点击一张功能牌或数字牌丢弃";
    else if (hasFunctionCards)
        functionModeMessage_ = "贪心喵：请点击一张功能牌丢弃";
    else
        functionModeMessage_ = "贪心喵：请点击一张数字牌丢弃";
}

void Game::CompleteGreedDiscard(int handIndex, bool isFunctionCard)
{
    if (chainState_ != ChainState::AwaitingDiscard)
        return;

    if (isFunctionCard)
    {
        if (handIndex < 0 || handIndex >= static_cast<int>(data_.playerFunctionHand.size()))
            return;
        // 贪心喵代价丢弃的功能牌不是"打出"，不计入 recentFunctionCards
        data_.playerFunctionHand.erase(data_.playerFunctionHand.begin() + handIndex);
        functionModeMessage_ = "贪心喵：已丢弃一张功能牌";
    }
    else
    {
        if (handIndex < 0 || handIndex >= static_cast<int>(data_.player.hand.size()))
            return;
        data_.player.hand.erase(data_.player.hand.begin() + handIndex);
        functionModeMessage_ = "贪心喵：已丢弃一张数字牌";
    }

    chainState_ = ChainState::None;
}

void Game::AiChooseGreedDiscard()
{
    // AI 自动选择：已在 ResolveAIFunctionChain 中处理
}

// ============================================================================
// 过河拆喵：手牌查看（查看最多 3 张，由玩家选择丢弃其中 1 张）
// ============================================================================

void Game::BeginHandInspect(TurnOwner target)
{
    sabotageTarget_ = target;
    sabotageChoosingInspect_ = true;
    sabotageInspectedFunc_.clear();
    sabotageInspectedNum_.clear();

    Player& targetPlayer = (target == TurnOwner::Player) ? data_.player : data_.aiPlayer;
    std::vector<FunctionCard>& targetFuncHand =
        (target == TurnOwner::Player) ? data_.playerFunctionHand : data_.aiFunctionHand;

    const int totalHand = static_cast<int>(targetFuncHand.size() + targetPlayer.hand.size());
    if (totalHand == 0)
    {
        functionModeMessage_ = "过河拆喵：对手没有可查看的手牌";
        sabotageChoosingInspect_ = false;
        return;
    }

    chainState_ = ChainState::AwaitingHandInspect;
    functionModeMessage_ = "过河拆喵：请选择 " + std::to_string(SabotageInspectLimit()) + " 张对手手牌查看";
}

void Game::CompleteSabotage(int handIndex, bool isFunctionCard)
{
    if (isFunctionCard)
    {
        std::vector<FunctionCard>& targetFuncHand =
            (sabotageTarget_ == TurnOwner::Player) ? data_.playerFunctionHand : data_.aiFunctionHand;
        if (handIndex < 0 || handIndex >= static_cast<int>(targetFuncHand.size()))
            return;
        targetFuncHand.erase(targetFuncHand.begin() + handIndex);
        functionModeMessage_ = "过河拆喵：已丢弃对手一张功能牌";
    }
    else
    {
        Player& target = (sabotageTarget_ == TurnOwner::Player) ? data_.player : data_.aiPlayer;
        if (handIndex < 0 || handIndex >= static_cast<int>(target.hand.size()))
            return;
        target.hand.erase(target.hand.begin() + handIndex);
        functionModeMessage_ = "过河拆喵：已丢弃对手一张数字牌";
    }
}

bool Game::HitSabotageInspectCard(sf::Vector2f position, int& handIndex, bool& isFunctionCard) const
{
    const int funcCount = static_cast<int>(sabotageInspectedFunc_.size());
    const int numCount = static_cast<int>(sabotageInspectedNum_.size());
    const int total = funcCount + numCount;
    if (total <= 0)
        return false;

    const float totalWidth = total * Constants::kSabotageCardW + (total - 1) * Constants::kSabotageCardGap;
    const float startX = Constants::kSabotagePanelX + (Constants::kSabotagePanelW - totalWidth) / 2.f;

    for (int visualIndex = 0; visualIndex < total; ++visualIndex)
    {
        const sf::FloatRect bounds(
            {startX + visualIndex * (Constants::kSabotageCardW + Constants::kSabotageCardGap), Constants::kSabotageCardY},
            {Constants::kSabotageCardW, Constants::kSabotageCardH});
        if (!bounds.contains(position))
            continue;

        if (visualIndex < funcCount)
        {
            handIndex = sabotageInspectedFunc_[visualIndex];
            isFunctionCard = true;
        }
        else
        {
            handIndex = sabotageInspectedNum_[visualIndex - funcCount];
            isFunctionCard = false;
        }
        return true;
    }

    return false;
}

bool Game::HitSabotageCandidateCard(sf::Vector2f position, int& handIndex, bool& isFunctionCard) const
{
    const Player& targetPlayer = (sabotageTarget_ == TurnOwner::Player) ? data_.player : data_.aiPlayer;
    const std::vector<FunctionCard>& targetFuncHand =
        (sabotageTarget_ == TurnOwner::Player) ? data_.playerFunctionHand : data_.aiFunctionHand;
    const int funcCount = static_cast<int>(targetFuncHand.size());
    const int numCount = static_cast<int>(targetPlayer.hand.size());
    const int total = funcCount + numCount;
    if (total <= 0)
        return false;

    const float gap = total > 1
        ? std::min(Constants::kSabotageCardGap, (Constants::kSabotagePanelW - Constants::kSabotageCardW) / static_cast<float>(total - 1))
        : Constants::kSabotageCardGap;
    const float totalWidth = Constants::kSabotageCardW + (total - 1) * gap;
    const float startX = Constants::kSabotagePanelX + (Constants::kSabotagePanelW - totalWidth) / 2.f;

    for (int visualIndex = total - 1; visualIndex >= 0; --visualIndex)
    {
        const sf::FloatRect bounds(
            {startX + visualIndex * gap, Constants::kSabotageCardY},
            {Constants::kSabotageCardW, Constants::kSabotageCardH});
        if (!bounds.contains(position))
            continue;

        if (visualIndex < funcCount)
        {
            handIndex = visualIndex;
            isFunctionCard = true;
        }
        else
        {
            handIndex = visualIndex - funcCount;
            isFunctionCard = false;
        }
        return true;
    }

    return false;
}

int Game::SabotageInspectLimit() const
{
    const Player& targetPlayer = (sabotageTarget_ == TurnOwner::Player) ? data_.player : data_.aiPlayer;
    const std::vector<FunctionCard>& targetFuncHand =
        (sabotageTarget_ == TurnOwner::Player) ? data_.playerFunctionHand : data_.aiFunctionHand;
    return std::min(3, static_cast<int>(targetFuncHand.size() + targetPlayer.hand.size()));
}

int Game::SabotageSelectedCount() const
{
    return static_cast<int>(sabotageInspectedFunc_.size() + sabotageInspectedNum_.size());
}

void Game::AiChooseSabotageTarget()
{
    // AI 过河拆喵已在 ExecuteFunctionEffect 中处理
}

// ============================================================================
// 摸牌辅助
// ============================================================================

void Game::DrawNumberCardToHand(Player& player, int count)
{
    for (int i = 0; i < count; ++i)
    {
        if (!data_.deck.HasCards())
            break;
        DrawNumberCard(player);
    }
}

// ============================================================================
// AI 功能牌决策
// ============================================================================

void Game::RunFunctionAITurn()
{
    if (aiClock_.getElapsedTime().asSeconds() < Constants::kAiDelaySeconds)
        return;

    if (data_.aiSkipNextFunctionTurn)
    {
        data_.aiSkipNextFunctionTurn = false;
        functionModeMessage_ = "AI 功能牌阶段被跳过（冰冻喵）";
        EndFunctionPhase();
        return;
    }

    AITryPlayFunctionCard();
}

void Game::AITryPlayFunctionCard()
{
    const auto move = ai_.ChooseFunctionMove(
        data_.aiFunctionHand, data_.cups, static_cast<int>(data_.aiPlayer.hand.size()),
        static_cast<int>(data_.recentFunctionCards.size()));

    if (move.skip)
    {
        functionModeMessage_ = "AI 功能牌阶段结束";
        EndFunctionPhase();
        return;
    }

    functionModeMessage_ = "AI 使用了 " + data_.aiFunctionHand[move.cardIndex].name;

    const FunctionCardType type = data_.aiFunctionHand[move.cardIndex].type;
    if (type == FunctionCardType::Demolish || type == FunctionCardType::Shrink
        || type == FunctionCardType::Recolor)
    {
        BeginPlayerResponseWindow(move.cardIndex, move.targetCupIndex);
    }
    else
    {
        BeginPlayerResponseWindow(move.cardIndex, -1);
    }
}

void Game::RunAdvancedAINumberTurn()
{
    if (aiClock_.getElapsedTime().asSeconds() < Constants::kAiDelaySeconds)
        return;

    Player& aiPlayer = data_.aiPlayer;

    const int maxPlays = 1 + std::max(0, aiPlayer.extraNumberPlaysThisTurn);
    int playsRemaining = maxPlays;
    bool acted = false;

    while (playsRemaining > 0)
    {
        if (IsRoundOver())
        {
            // 满盘时必须结算，不能继续出牌
            SettleRound();
            return;
        }

        const AIMove move = ai_.ChooseMove(aiPlayer.hand, data_.cups, data_.deck.HasCards());
        if (move.drawCard)
        {
            if (data_.deck.HasCards())
            {
                const int targetIndex = static_cast<int>(aiPlayer.hand.size());
                if (const std::optional<NumberCard> card = DrawNumberCard(aiPlayer))
                    AddCardFlight(*card, DeckCardPosition(), HandCardPosition(TurnOwner::AI, targetIndex), false);
                acted = true;
            }
            break;
        }
        else
        {
            const bool validCardIndex = move.cardIndex >= 0 && move.cardIndex < static_cast<int>(aiPlayer.hand.size());
            const bool validCupIndex = move.cupIndex >= 0 && move.cupIndex < static_cast<int>(data_.cups.size());
            if (validCardIndex && validCupIndex)
            {
                const NumberCard animatedCard = aiPlayer.hand[move.cardIndex];
                const sf::Vector2f from = HandCardPosition(TurnOwner::AI, move.cardIndex);
                if (PlaceCardToCup(TurnOwner::AI, move.cardIndex, move.cupIndex))
                {
                    AddCardFlight(animatedCard, from, CupCardPosition(move.cupIndex), true);
                    acted = true;
                    --playsRemaining;
                    continue;
                }
            }
            break;
        }
    }

    if (!acted && data_.deck.HasCards())
    {
        const int targetIndex = static_cast<int>(aiPlayer.hand.size());
        if (const std::optional<NumberCard> card = DrawNumberCard(aiPlayer))
            AddCardFlight(*card, DeckCardPosition(), HandCardPosition(TurnOwner::AI, targetIndex), false);
    }

    // AI 的额外出牌次数已在 while 循环中由 playsRemaining 处理，不再需要
    data_.aiPlayer.extraNumberPlaysThisTurn = 0;
    EndAdvancedNumberPhase();
}
