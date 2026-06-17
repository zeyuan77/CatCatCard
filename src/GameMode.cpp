#include "core/Game.h"

#include "core/Constants.h"
#include "gameplay/Rules.h"

#include <algorithm>

// ============================================================================
// 普通模式：玩家操作命令处理
// ============================================================================

void Game::HandlePlayingCommand(const InputCommand& command)
{
    if (command.action == InputAction::NextRound && data_.roundState == RoundState::Settled)
    {
        InitRound();
        paused_ = false;
        return;
    }

    if ((command.action == InputAction::NextRound || command.action == InputAction::RestartMatch) &&
        data_.roundState == RoundState::MatchOver)
    {
        InitMatch();
        paused_ = false;
        return;
    }

    if (HandleGlobalCommand(command))
        return;

    if (paused_)
        return;

    if (data_.roundState != RoundState::Playing || data_.currentTurn != TurnOwner::Player)
        return;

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
                EndTurn();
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
            EndTurn();
        }
        break;
    default:
        break;
    }
}

// ============================================================================
// 对局初始化
// ============================================================================

void Game::InitMatch()
{
    data_.player.roundsWon = 0;
    data_.aiPlayer.roundsWon = 0;
    InitRound();
}

void Game::InitRound()
{
    data_.deck.Reset();
    data_.player.hand.clear();
    data_.aiPlayer.hand.clear();
    InitCups();
    DealInitialCards();
    data_.currentTurn = TurnOwner::Player;
    data_.roundState = RoundState::Playing;
    selectedCardIndex_ = -1;
    paused_ = false;
    dragPosition_.reset();
    cardAnimations_.clear();
    eventQueue_.clear();
    roundResultFade_ = 0.f;
    aiClock_.restart();
    frameClock_.restart();
}

void Game::InitCups()
{
    data_.cups.clear();
    auto addCup = [this](CardColor color) {
        Cup cup;
        cup.color = color;
        data_.cups.push_back(cup);
    };

    addCup(CardColor::White);
    addCup(CardColor::Pink);
    addCup(CardColor::Green);
    addCup(CardColor::Purple);
    Cup deckSlot;
    deckSlot.occupied = true;
    data_.cups.push_back(deckSlot);
    addCup(CardColor::White);
    addCup(CardColor::Pink);
    addCup(CardColor::Green);
    addCup(CardColor::Purple);
}

void Game::DealInitialCards()
{
    for (int i = 0; i < Constants::kInitialFirstHand; ++i)
        DrawNumberCard(data_.player);
    for (int i = 0; i < Constants::kInitialSecondHand; ++i)
        DrawNumberCard(data_.aiPlayer);
}

std::optional<NumberCard> Game::DrawNumberCard(Player& player)
{
    if (const std::optional<NumberCard> card = data_.deck.Draw())
    {
        player.hand.push_back(*card);
        return card;
    }
    return std::nullopt;
}

// ============================================================================
// 出牌 / 计分
// ============================================================================

bool Game::PlaceCardToCup(TurnOwner owner, int cardIndex, int cupIndex)
{
    Player& actor = owner == TurnOwner::Player ? data_.player : data_.aiPlayer;
    if (cardIndex < 0 || cardIndex >= static_cast<int>(actor.hand.size()))
        return false;
    if (cupIndex < 0 || cupIndex >= static_cast<int>(data_.cups.size()) || data_.cups[cupIndex].occupied)
        return false;

    NumberCard card = actor.hand[cardIndex];
    data_.cups[cupIndex].occupied = true;
    data_.cups[cupIndex].placedCard = card;
    data_.cups[cupIndex].owner = owner;
    data_.cups[cupIndex].score = CalculateScore(card, data_.cups[cupIndex]);

    // 兴奋喵：额外出牌次数在 EndAdvancedNumberPhase 中处理
    // 不在这里扣减，由 EndAdvancedNumberPhase 决定是否结束阶段

    actor.hand.erase(actor.hand.begin() + cardIndex);
    return true;
}

int Game::CalculateScore(const NumberCard& card, const Cup& cup) const
{
    return Rules::CalculateScore(card, cup);
}

int Game::CalculateTotalScore(TurnOwner owner) const
{
    int total = 0;
    for (const Cup& cup : data_.cups)
    {
        if (cup.owner == owner)
            total += cup.score;
    }
    // 加上功能牌提供的额外分数（如发财喵）
    const Player& player = (owner == TurnOwner::Player) ? data_.player : data_.aiPlayer;
    total += player.functionBonusScore;
    return total;
}

// ============================================================================
// 回合控制 / 结算
// ============================================================================

bool Game::IsRoundOver() const
{
    return std::all_of(data_.cups.begin(), data_.cups.end(), [](const Cup& cup) { return cup.occupied; });
}

void Game::SettleRound()
{
    const int playerScore = CalculateTotalScore(TurnOwner::Player);
    const int aiScore = CalculateTotalScore(TurnOwner::AI);
    if (playerScore > aiScore)
        ++data_.player.roundsWon;
    else if (aiScore > playerScore)
        ++data_.aiPlayer.roundsWon;

    data_.roundState = IsMatchOver() ? RoundState::MatchOver : RoundState::Settled;
    roundResultFade_ = 0.f;
}

bool Game::IsMatchOver() const
{
    return data_.player.roundsWon >= 2 || data_.aiPlayer.roundsWon >= 2;
}

void Game::EndTurn()
{
    if (IsRoundOver())
    {
        SettleRound();
        return;
    }

    data_.currentTurn = data_.currentTurn == TurnOwner::Player ? TurnOwner::AI : TurnOwner::Player;
    aiClock_.restart();
}

void Game::RunAITurn()
{
    if (aiClock_.getElapsedTime().asSeconds() < Constants::kAiDelaySeconds)
        return;

    const AIMove move = ai_.ChooseMove(data_.aiPlayer.hand, data_.cups, data_.deck.HasCards());
    if (move.drawCard)
    {
        const int targetIndex = static_cast<int>(data_.aiPlayer.hand.size());
        if (const std::optional<NumberCard> card = DrawNumberCard(data_.aiPlayer))
            AddCardFlight(*card, DeckCardPosition(), HandCardPosition(TurnOwner::AI, targetIndex), false);
    }
    else
    {
        const bool validCardIndex = move.cardIndex >= 0 && move.cardIndex < static_cast<int>(data_.aiPlayer.hand.size());
        const bool validCupIndex = move.cupIndex >= 0 && move.cupIndex < static_cast<int>(data_.cups.size());
        if (validCardIndex && validCupIndex)
        {
            const NumberCard animatedCard = data_.aiPlayer.hand[move.cardIndex];
            const sf::Vector2f from = HandCardPosition(TurnOwner::AI, move.cardIndex);
            if (PlaceCardToCup(TurnOwner::AI, move.cardIndex, move.cupIndex))
                AddCardFlight(animatedCard, from, CupCardPosition(move.cupIndex), true);
        }
        else if (data_.deck.HasCards())
        {
            const int targetIndex = static_cast<int>(data_.aiPlayer.hand.size());
            if (const std::optional<NumberCard> card = DrawNumberCard(data_.aiPlayer))
                AddCardFlight(*card, DeckCardPosition(), HandCardPosition(TurnOwner::AI, targetIndex), false);
        }
    }

    EndTurn();
}
