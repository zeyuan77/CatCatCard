#include "core/Game.h"

#include "core/Constants.h"
#include "gameplay/FunctionEffect.h"
#include "gameplay/FunctionCard.h"

#include <algorithm>

// ============================================================================
// 功能牌模式：输入命令处理
// ============================================================================

void Game::HandleFunctionCommand(const InputCommand& command)
{
    if (command.action == InputAction::NextRound && data_.roundState == RoundState::Settled)
    {
        InitAdvancedRound();
        paused_ = false;
        return;
    }

    if ((command.action == InputAction::NextRound || command.action == InputAction::RestartMatch) &&
        data_.roundState == RoundState::MatchOver)
    {
        InitFunctionMode();
        paused_ = false;
        return;
    }

    if (HandleGlobalCommand(command))
        return;
    if (paused_)
        return;

    if (command.action == InputAction::PreviewFunctionCard)
    {
        PreviewFunctionCard(command.index);
        return;
    }
    if (command.action == InputAction::DismissFunctionPreview)
    {
        DismissFunctionPreview();
        return;
    }
    if (previewFunctionCardIndex_ >= 0 && command.action != InputAction::None)
    {
        DismissFunctionPreview();
        return;
    }

    if (data_.roundState != RoundState::Playing)
        return;

    // ============================================================
    // 贪心喵丢弃状态（数字/功能牌均可选）
    // ============================================================
    if (chainState_ == ChainState::AwaitingDiscard)
    {
        if (command.action == InputAction::SelectFunctionCard && command.index >= 0)
        {
            CompleteGreedDiscard(command.index, true);
        }
        else if (command.action == InputAction::SelectCard && command.index >= 0)
        {
            CompleteGreedDiscard(command.index, false);
        }
        return;
    }

    // ============================================================
    // 玩家响应 AI 功能牌：允许选反制牌或点击「不响应」
    // ============================================================
    if (chainState_ == ChainState::AwaitingPlayerResponse)
    {
        if (command.action == InputAction::SelectFunctionCard && command.index >= 0
            && command.index < static_cast<int>(data_.playerFunctionHand.size()))
        {
            const auto& card = data_.playerFunctionHand[command.index];
            if (card.type == FunctionCardType::Veto)
            {
                // 玩家使用否决喵取消 AI 牌
                const FunctionCard vetoCard = data_.playerFunctionHand[command.index];
                data_.playerFunctionHand.erase(data_.playerFunctionHand.begin() + command.index);
                RecordFunctionCardToHistory(vetoCard);
                if (aiPendingCardIndex_ >= 0 && aiPendingCardIndex_ < static_cast<int>(data_.aiFunctionHand.size()))
                {
                    // 被否决的牌也进入历史
                    RecordFunctionCardToHistory(data_.aiFunctionHand[aiPendingCardIndex_]);
                    data_.aiFunctionHand.erase(data_.aiFunctionHand.begin() + aiPendingCardIndex_);
                }
                aiPendingCardIndex_ = -1;
                chainState_ = ChainState::None;
                functionModeMessage_ = "你使用否决喵取消了 AI 的功能牌！";
                aiClock_.restart();
                // 留在 AI 功能牌阶段，AI 可继续出牌
            }
            else if (card.type == FunctionCardType::Skip)
            {
                // 玩家使用跳过喵（AI 牌仍然结算）
                const FunctionCard skipCard = data_.playerFunctionHand[command.index];
                data_.playerFunctionHand.erase(data_.playerFunctionHand.begin() + command.index);
                RecordFunctionCardToHistory(skipCard);
                data_.aiSkipNextNumberTurn = true;
                // AI 牌继续结算
                ResolveAIFunctionChain();
            }
            else
                functionModeMessage_ = "只能使用否决喵或跳过喵进行反制";
        }
        else if (command.action == InputAction::SelectFunctionTarget)
        {
            // 检查是否点击了「放弃响应」按钮
            const sf::FloatRect declineBtn({Constants::kDeclineResponseX, Constants::kDeclineResponseY},
                                            {Constants::kDeclineResponseW, Constants::kDeclineResponseH});
            if (declineBtn.contains(command.position))
            {
                chainState_ = ChainState::None;
                functionModeMessage_ = "你放弃响应，AI 功能牌生效";
                ResolveAIFunctionChain();
            }
        }
        return;
    }

    if (chainState_ == ChainState::AwaitingHandInspect)
    {
        if (command.action == InputAction::SelectFunctionTarget)
        {
            int handIndex = -1;
            bool isFunctionCard = false;
            if (sabotageChoosingInspect_)
            {
                if (HitSabotageCandidateCard(command.position, handIndex, isFunctionCard))
                {
                    std::vector<int>& selected = isFunctionCard ? sabotageInspectedFunc_ : sabotageInspectedNum_;
                    const auto found = std::find(selected.begin(), selected.end(), handIndex);
                    if (found != selected.end())
                        selected.erase(found);
                    else if (SabotageSelectedCount() < SabotageInspectLimit())
                        selected.push_back(handIndex);

                    if (SabotageSelectedCount() >= SabotageInspectLimit())
                    {
                        sabotageChoosingInspect_ = false;
                        functionModeMessage_ = "过河拆喵：请选择已查看的一张手牌丢弃";
                    }
                    else
                    {
                        functionModeMessage_ = "过河拆喵：已选择 "
                            + std::to_string(SabotageSelectedCount()) + "/"
                            + std::to_string(SabotageInspectLimit()) + " 张手牌";
                    }
                }
                else
                    functionModeMessage_ = "过河拆喵：请选择对手手牌进行查看";
            }
            else if (HitSabotageInspectCard(command.position, handIndex, isFunctionCard))
            {
                CompleteSabotage(handIndex, isFunctionCard);
                chainState_ = ChainState::None;
                sabotageChoosingInspect_ = false;
                sabotageInspectedFunc_.clear();
                sabotageInspectedNum_.clear();
                sabotageInspectMsg_.clear();
            }
            else
                functionModeMessage_ = "过河拆喵：请选择展示出来的一张手牌丢弃";
        }
        return;
    }

    // 响应连锁期间锁定操作（AI 响应窗口）
    if (chainState_ != ChainState::None)
        return;

    // ============================================================
    // 玩家数字牌阶段
    // ============================================================
    if (IsAdvancedPlayerNumberPhase())
    {
        switch (command.action)
        {
        case InputAction::SelectCard:
            selectedCardIndex_ = command.index;
            dragPosition_ = command.position;
            break;
        case InputAction::ReleaseCard:
            if (selectedCardIndex_ >= 0)
            {
                const int cupIndex = renderer_.HitCup(command.position, data_.cups);
                const sf::Vector2f from = dragPosition_ ? *dragPosition_ - sf::Vector2f(Constants::kCardWidth / 2.f, Constants::kCardHeight / 2.f)
                                                        : HandCardPosition(TurnOwner::Player, selectedCardIndex_);
                const bool validCardIndex = selectedCardIndex_ < static_cast<int>(data_.player.hand.size());
                const std::optional<NumberCard> animatedCard = validCardIndex ? std::optional<NumberCard>(data_.player.hand[selectedCardIndex_])
                                                                              : std::nullopt;
                if (animatedCard && cupIndex >= 0 && PlaceCardToCup(TurnOwner::Player, selectedCardIndex_, cupIndex))
                {
                    AddCardFlight(*animatedCard, from, CupCardPosition(cupIndex), true);
                    EndAdvancedNumberPhase();
                }
            }
            selectedCardIndex_ = -1;
            dragPosition_.reset();
            break;
        case InputAction::DrawCard:
            if (data_.deck.HasCards())
            {
                const int targetIndex = static_cast<int>(data_.player.hand.size());
                if (const std::optional<NumberCard> card = DrawNumberCard(data_.player))
                    AddCardFlight(*card, DeckCardPosition(), HandCardPosition(TurnOwner::Player, targetIndex), true);
                // 摸牌直接结束数字牌阶段，不消耗兴奋喵的额外出牌机会
                data_.player.extraNumberPlaysThisTurn = 0;
                EndAdvancedNumberPhase();
            }
            break;
        default:
            break;
        }
        return;
    }

    // ============================================================
    // 玩家功能牌阶段
    // ============================================================
    switch (command.action)
    {
    case InputAction::SelectFunctionCard:
        SelectFunctionCard(command.index);
        break;
    case InputAction::ConfirmFunctionCard:
        ConfirmFunctionCard();
        break;
    case InputAction::CancelFunctionCard:
        CancelFunctionCard();
        break;
    case InputAction::DrawCard:
        if (data_.advancedPhase == AdvancedPhase::PlayerFunction)
        {
            if (!waitingForFunctionTarget_ && !waitingForRecolorColor_)
                DrawPlayerFunctionCard();
        }
        break;
    case InputAction::SelectFunctionTarget:
        if (waitingForRecolorColor_)
        {
            // 变色喵第二步：选择颜色（新增棕色选项）
            const auto colorHit = [&]() -> std::optional<CardColor> {
                constexpr std::array<CardColor, 5> colors = {CardColor::Pink, CardColor::Green, CardColor::Purple, CardColor::Brown, CardColor::White};
                for (int i = 0; i < 5; ++i)
                {
                    sf::FloatRect btn({Constants::kRecolorPaletteStartX + i * Constants::kRecolorPaletteGap, Constants::kRecolorPaletteY},
                                      {Constants::kRecolorSwatchW, Constants::kRecolorSwatchH});
                    if (btn.contains(command.position))
                        return colors[i];
                }
                return std::nullopt;
            }();
            if (colorHit)
            {
                // 禁止选择当前颜色
                if (*colorHit == data_.cups[recolorTargetCup_].color)
                {
                    functionModeMessage_ = "不能选择与当前相同的颜色";
                    return;
                }
                recolorSelectedColor_ = *colorHit;
                waitingForRecolorColor_ = false;
                BeginResponseWindow(selectedFunctionCardIndex_, recolorTargetCup_);
            }
            else
                functionModeMessage_ = "请点击下方色块选择目标颜色";
        }
        else
            SelectFunctionTarget(command.position);
        break;
    case InputAction::EndFunctionPhase:
        if (data_.advancedPhase == AdvancedPhase::PlayerFunction)
        {
            selectedFunctionCardIndex_ = -1;
            DismissFunctionPreview();
            waitingForFunctionTarget_ = false;
            functionModeMessage_ = "功能牌阶段结束，进入数字牌阶段";
            BeginAdvancedPhase(AdvancedPhase::PlayerNumber);
        }
        break;
    default:
        break;
    }
}

// ============================================================================
// 功能牌模式初始化
// ============================================================================

void Game::InitFunctionMode()
{
    data_.player.roundsWon = 0;
    data_.aiPlayer.roundsWon = 0;
    data_.player.functionBonusScore = 0;
    data_.aiPlayer.functionBonusScore = 0;
    data_.functionDeck.Reset();
    data_.playerFunctionHand.clear();
    data_.aiFunctionHand.clear();
    data_.recentFunctionCards.clear();
    DealInitialFunctionCards();
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    data_.playerSkipNextFunctionTurn = false;
    data_.aiSkipNextFunctionTurn = false;
    data_.playerSkipNextNumberTurn = false;
    data_.aiSkipNextNumberTurn = false;
    waitingForFunctionTarget_ = false;
    chainState_ = ChainState::None;
    InitAdvancedRound();
}

void Game::InitAdvancedRound()
{
    data_.deck.Reset();
    data_.player.hand.clear();
    data_.aiPlayer.hand.clear();
    data_.player.functionBonusScore = 0;
    data_.aiPlayer.functionBonusScore = 0;
    data_.player.extraNumberPlaysThisTurn = 0;
    data_.aiPlayer.extraNumberPlaysThisTurn = 0;
    InitCups();
    DealInitialCards();
    BeginAdvancedPhase(AdvancedPhase::PlayerFunction);
    data_.roundState = RoundState::Playing;
    data_.playerSkipNextFunctionTurn = false;
    data_.aiSkipNextFunctionTurn = false;
    data_.playerSkipNextNumberTurn = false;
    data_.aiSkipNextNumberTurn = false;
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    waitingForFunctionTarget_ = false;
    selectedCardIndex_ = -1;
    playerFunctionDrawnThisPhase_ = false;
    aiFunctionDrawnThisPhase_ = false;
    paused_ = false;
    dragPosition_.reset();
    cardAnimations_.clear();
    eventQueue_.clear();
    roundResultFade_ = 0.f;
    frameClock_.restart();
}

// ============================================================================
// 功能牌手牌管理
// ============================================================================

void Game::DealInitialFunctionCards()
{
    DrawFunctionCard(data_.playerFunctionHand);
    DrawFunctionCard(data_.aiFunctionHand);
}

std::optional<FunctionCard> Game::DrawFunctionCard(std::vector<FunctionCard>& hand)
{
    if (const std::optional<FunctionCard> card = data_.functionDeck.Draw())
    {
        hand.push_back(*card);
        return card;
    }
    return std::nullopt;
}

void Game::DrawPlayerFunctionCard()
{
    if (data_.advancedPhase != AdvancedPhase::PlayerFunction)
    {
        functionModeMessage_ = "当前不是玩家功能牌阶段";
        return;
    }
    if (waitingForFunctionTarget_)
    {
        functionModeMessage_ = "请先完成目标选择，或点击取消";
        return;
    }
    if (playerFunctionDrawnThisPhase_)
    {
        functionModeMessage_ = "本功能牌阶段已获得 1 张功能牌";
        return;
    }
    if (!data_.functionDeck.HasCards())
    {
        functionModeMessage_ = "功能牌牌堆已空";
        return;
    }

    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    if (const std::optional<FunctionCard> card = DrawFunctionCard(data_.playerFunctionHand))
    {
        playerFunctionDrawnThisPhase_ = true;
        functionModeMessage_ = "摸取功能牌：" + card->name;
    }
}

// ============================================================================
// 功能牌选择 / 预览 / 确认 / 取消
// ============================================================================

void Game::SelectFunctionCard(int index)
{
    if (data_.advancedPhase != AdvancedPhase::PlayerFunction)
        return;
    DismissFunctionPreview();
    waitingForFunctionTarget_ = false;
    if (index < 0 || index >= static_cast<int>(data_.playerFunctionHand.size()))
        return;

    selectedFunctionCardIndex_ = index;
    functionModeMessage_ = "已选择：" + data_.playerFunctionHand[index].name;
}

void Game::PreviewFunctionCard(int index)
{
    if (index < 0 || index >= static_cast<int>(data_.playerFunctionHand.size()))
    {
        DismissFunctionPreview();
        return;
    }
    previewFunctionCardIndex_ = index;
}

void Game::DismissFunctionPreview()
{
    previewFunctionCardIndex_ = -1;
}

void Game::ConfirmFunctionCard()
{
    if (data_.advancedPhase != AdvancedPhase::PlayerFunction)
    {
        functionModeMessage_ = "当前不是玩家功能牌阶段";
        return;
    }
    if (selectedFunctionCardIndex_ < 0 || selectedFunctionCardIndex_ >= static_cast<int>(data_.playerFunctionHand.size()))
    {
        functionModeMessage_ = "请先选择一张功能牌";
        return;
    }

    const FunctionCard usedCard = data_.playerFunctionHand[selectedFunctionCardIndex_];

    // 需要选目标的牌：拆迁喵、变小喵、变色喵（过河拆喵和顺手牵喵已改为无需目标）
    if (usedCard.type == FunctionCardType::Demolish
        || usedCard.type == FunctionCardType::Shrink
        || usedCard.type == FunctionCardType::Recolor)
    {
        waitingForFunctionTarget_ = true;
        // 拆迁喵和变小喵提示选择对方杯位
        if (usedCard.type == FunctionCardType::Demolish)
            functionModeMessage_ = usedCard.name + "：请选择对方一个已放置的喵";
        else if (usedCard.type == FunctionCardType::Shrink)
            functionModeMessage_ = usedCard.name + "：请选择对方一个已放置的喵";
        else
            functionModeMessage_ = usedCard.name + "：请选择一个格子";
        return;
    }

    // 即时牌：进入响应窗口
    waitingForFunctionTarget_ = false;
    BeginResponseWindow(selectedFunctionCardIndex_, -1);
}

void Game::CancelFunctionCard()
{
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    waitingForFunctionTarget_ = false;
    waitingForRecolorColor_ = false;
    recolorTargetCup_ = -1;
    chainState_ = ChainState::None;
    sabotageChoosingInspect_ = false;
    sabotageInspectedFunc_.clear();
    sabotageInspectedNum_.clear();
    functionModeMessage_ = "已取消选择";
}

// ============================================================================
// 功能牌目标选择
// ============================================================================

void Game::SelectFunctionTarget(sf::Vector2f position)
{
    if (!waitingForFunctionTarget_)
        return;
    if (selectedFunctionCardIndex_ < 0 || selectedFunctionCardIndex_ >= static_cast<int>(data_.playerFunctionHand.size()))
    {
        waitingForFunctionTarget_ = false;
        functionModeMessage_ = "功能牌选择已失效";
        return;
    }

    const FunctionCardType type = data_.playerFunctionHand[selectedFunctionCardIndex_].type;
    if (type != FunctionCardType::Demolish && type != FunctionCardType::Shrink
        && type != FunctionCardType::Recolor)
        return;

    int cupIndex = -1;

    // 变色喵：使用独立 hit-test，空格也允许
    if (type == FunctionCardType::Recolor)
        cupIndex = HitRecolorTargetCup(position);
    else
        cupIndex = HitFunctionTargetCup(position);

    if (cupIndex < 0)
    {
        functionModeMessage_ = (type == FunctionCardType::Recolor)
            ? "请选择一个可放置的格子" : "请选择一个对方已占用杯位";
        return;
    }

    // 拆迁喵/变小喵：限制只能选对方杯位
    if (type == FunctionCardType::Demolish || type == FunctionCardType::Shrink)
    {
        if (data_.cups[cupIndex].owner != TurnOwner::AI)
        {
            functionModeMessage_ = (type == FunctionCardType::Demolish ? "拆迁喵" : "变小喵") + std::string("只能选择对方的杯位");
            return;
        }
    }

    // 变色喵：选完杯位后进入颜色选择
    if (type == FunctionCardType::Recolor)
    {
        recolorTargetCup_ = cupIndex;
        waitingForFunctionTarget_ = false;
        waitingForRecolorColor_ = true;
        functionModeMessage_ = "请选择目标颜色";
        return;
    }

    // 目标已选择，进入响应窗口
    waitingForFunctionTarget_ = false;
    BeginResponseWindow(selectedFunctionCardIndex_, cupIndex);
}

int Game::HitFunctionTargetCup(sf::Vector2f position) const
{
    for (int index = 0; index < static_cast<int>(data_.cups.size()); ++index)
    {
        if (index == Constants::kDeckSlotIndex || !data_.cups[index].occupied)
            continue;

        const int row = index / Constants::kGridColumns;
        const int col = index % Constants::kGridColumns;
        const sf::FloatRect bounds(
            {Constants::kBoardStartX + col * Constants::kTileSize, Constants::kBoardStartY + row * Constants::kTileSize},
            {Constants::kTileSize, Constants::kTileSize});
        if (bounds.contains(position))
            return index;
    }
    return -1;
}

// 变色喵专用：允许选择任意非中心格（包含空格）
int Game::HitRecolorTargetCup(sf::Vector2f position) const
{
    for (int index = 0; index < static_cast<int>(data_.cups.size()); ++index)
    {
        if (index == Constants::kDeckSlotIndex)
            continue;

        const int row = index / Constants::kGridColumns;
        const int col = index % Constants::kGridColumns;
        const sf::FloatRect bounds(
            {Constants::kBoardStartX + col * Constants::kTileSize, Constants::kBoardStartY + row * Constants::kTileSize},
            {Constants::kTileSize, Constants::kTileSize});
        if (bounds.contains(position))
            return index;
    }
    return -1;
}

// ============================================================================
// 阶段切换
// ============================================================================

void Game::EndFunctionPhase()
{
    if (data_.advancedPhase == AdvancedPhase::AIFunction)
    {
        selectedFunctionCardIndex_ = -1;
        DismissFunctionPreview();
        waitingForFunctionTarget_ = false;
        waitingForRecolorColor_ = false;
        recolorTargetCup_ = -1;
        BeginAdvancedPhase(AdvancedPhase::AINumber);
        return;
    }

    if (data_.advancedPhase == AdvancedPhase::PlayerFunction)
    {
        selectedFunctionCardIndex_ = -1;
        DismissFunctionPreview();
        waitingForFunctionTarget_ = false;
        waitingForRecolorColor_ = false;
        recolorTargetCup_ = -1;
        return;
    }
}

void Game::EndAdvancedNumberPhase()
{
    selectedCardIndex_ = -1;
    dragPosition_.reset();

    // 先检查是否满盘结算（优先级高于额外出牌——最后一张不能因为兴奋喵而不结算）
    if (IsRoundOver())
    {
        SettleRound();
        return;
    }

    // 兴奋喵：玩家数字牌阶段如果还有额外出牌次数，消耗一次并继续本阶段
    // AI 数字牌阶段由 RunAdvancedAINumberTurn 的 while 循环独立处理
    if (data_.advancedPhase == AdvancedPhase::PlayerNumber && data_.player.extraNumberPlaysThisTurn > 0)
    {
        --data_.player.extraNumberPlaysThisTurn;
        functionModeMessage_ = "兴奋喵效果：还可打出 " + std::to_string(data_.player.extraNumberPlaysThisTurn) + " 张数字牌";
        return; // 不切换阶段，玩家可继续出牌
    }

    if (data_.advancedPhase == AdvancedPhase::PlayerNumber)
        BeginAdvancedPhase(AdvancedPhase::AIFunction);
    else if (data_.advancedPhase == AdvancedPhase::AINumber)
        BeginAdvancedPhase(AdvancedPhase::PlayerFunction);
}

void Game::BeginAdvancedPhase(AdvancedPhase phase)
{
    data_.advancedPhase = phase;
    data_.currentTurn = (phase == AdvancedPhase::PlayerFunction || phase == AdvancedPhase::PlayerNumber)
        ? TurnOwner::Player : TurnOwner::AI;
    selectedCardIndex_ = -1;
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    waitingForFunctionTarget_ = false;
    waitingForRecolorColor_ = false;
    recolorTargetCup_ = -1;
    dragPosition_.reset();
    chainState_ = ChainState::None;
    sabotageChoosingInspect_ = false;
    sabotageInspectedFunc_.clear();
    sabotageInspectedNum_.clear();
    playerFunctionDrawnThisPhase_ = false;
    aiFunctionDrawnThisPhase_ = false;
    aiClock_.restart();

    switch (phase)
    {
    case AdvancedPhase::PlayerFunction:
        // 先检查跳过标志——如果被冰冻喵跳过，不自动获得功能牌
        if (data_.playerSkipNextFunctionTurn)
        {
            data_.playerSkipNextFunctionTurn = false;
            functionModeMessage_ = "玩家功能牌阶段被跳过（冰冻喵），请进行数字牌行动";
            BeginAdvancedPhase(AdvancedPhase::PlayerNumber);
            return;
        }
        if (data_.functionDeck.HasCards())
        {
            DrawFunctionCard(data_.playerFunctionHand);
            playerFunctionDrawnThisPhase_ = true;
            functionModeMessage_ = "获得 1 张功能牌 - 玩家功能牌阶段";
        }
        else
            functionModeMessage_ = "功能牌牌堆已空 - 玩家功能牌阶段";
        break;

    case AdvancedPhase::PlayerNumber:
        // 先检查是否被跳过喵标记跳过
        if (data_.playerSkipNextNumberTurn)
        {
            data_.playerSkipNextNumberTurn = false;
            functionModeMessage_ = "玩家数字牌阶段被跳过（跳过喵），进入 AI 功能牌阶段";
            BeginAdvancedPhase(AdvancedPhase::AIFunction);
            return;
        }
        functionModeMessage_ = "玩家数字牌阶段：放置数字牌或摸牌";
        break;

    case AdvancedPhase::AIFunction:
        // 先检查跳过标志——如果被冰冻喵跳过，不自动获得功能牌
        if (data_.aiSkipNextFunctionTurn)
        {
            data_.aiSkipNextFunctionTurn = false;
            functionModeMessage_ = "AI 功能牌阶段被跳过（冰冻喵），进入 AI 数字牌阶段";
            BeginAdvancedPhase(AdvancedPhase::AINumber);
            return;
        }
        if (data_.functionDeck.HasCards())
        {
            DrawFunctionCard(data_.aiFunctionHand);
            aiFunctionDrawnThisPhase_ = true;
            functionModeMessage_ = "AI 获得 1 张功能牌 - AI 功能牌阶段";
        }
        else
            functionModeMessage_ = "AI 功能牌阶段";
        break;

    case AdvancedPhase::AINumber:
        // 先检查跳过标志
        if (data_.aiSkipNextNumberTurn)
        {
            data_.aiSkipNextNumberTurn = false;
            functionModeMessage_ = "AI 数字牌阶段被跳过（跳过喵），进入玩家功能牌阶段";
            BeginAdvancedPhase(AdvancedPhase::PlayerFunction);
            return;
        }
        functionModeMessage_ = "AI 数字牌阶段";
        break;
    }
}

bool Game::IsAdvancedFunctionPhase() const
{
    return data_.advancedPhase == AdvancedPhase::PlayerFunction || data_.advancedPhase == AdvancedPhase::AIFunction;
}

bool Game::IsAdvancedPlayerNumberPhase() const
{
    return data_.advancedPhase == AdvancedPhase::PlayerNumber && data_.currentTurn == TurnOwner::Player;
}
