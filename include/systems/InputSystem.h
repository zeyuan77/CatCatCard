#pragma once

#include "core/GameState.h"
#include "gameplay/Card.h"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>

#include <array>
#include <optional>

struct UnifiedHandHit
{
    bool isFunctionCard = false;
    int index = -1;
};

// 功能牌模式输入上下文：由游戏状态填充，指导输入层按当前状态优先路由点击
struct FunctionInputContext
{
    bool waitingForResponse = false;       // ChainState::AwaitingPlayerResponse
    bool waitingForFunctionTarget = false; // 等待选目标
    bool waitingForRecolorColor = false;   // 等待选颜色
    bool awaitingHandInspect = false;      // ChainState::AwaitingHandInspect
    bool awaitingDiscard = false;          // ChainState::AwaitingDiscard
};

enum class InputAction
{
    None,
    Quit,
    Restart,
    SelectCard,
    ReleaseCard,
    DrawCard,
    NextRound,
    RestartMatch,
    StartGame,
    StartFunctionMode,
    TogglePause,
    BackHome,
    OpenShop,
    OpenRules,
    ToggleMusic,
    OpenSettings,
    SelectRulesTab,
    PreviousRulesTab,
    NextRulesTab,
    PreviousRulesPage,
    NextRulesPage,
    PreviousCharacter,
    NextCharacter,
    SelectCharacter,
    PreviousBackground,
    NextBackground,
    SelectBackground,
    SelectFunctionCard,
    PreviewFunctionCard,
    DismissFunctionPreview,
    SelectFunctionTarget,
    ConfirmFunctionCard,
    CancelFunctionCard,
    EndFunctionPhase    // 跳过功能牌阶段，存牌进入数字牌阶段
};

struct InputCommand
{
    InputAction action = InputAction::None;
    sf::Vector2f position{};
    int index = -1;
};

class InputSystem
{
public:
    InputCommand TranslateHomeEvent(const sf::Event& event) const;
    InputCommand TranslateShopEvent(const sf::Event& event) const;
    InputCommand TranslateRulesEvent(const sf::Event& event) const;
    InputCommand TranslateEvent(const sf::Event& event, int playerHandSize, bool paused) const;
    InputCommand TranslateFunctionModeEvent(const sf::Event& event, int playerFunctionHandSize, int playerNumberHandSize, bool paused, const FunctionInputContext& ctx = {}) const;

private:
    sf::FloatRect ShopCharacterPanel() const;
    sf::FloatRect ShopBackgroundPanel() const;
    sf::FloatRect ShopPreviousButton(sf::FloatRect panel) const;
    sf::FloatRect ShopNextButton(sf::FloatRect panel) const;
    sf::FloatRect ShopSelectButton(sf::FloatRect panel) const;
    sf::FloatRect HomeControlButton() const;
    sf::FloatRect PauseControlButton() const;
    sf::FloatRect QuitControlButton() const;
    sf::FloatRect PausePanelButton(int index) const;
    sf::FloatRect FunctionCardButton(int index) const;
    sf::FloatRect FunctionConfirmButton() const;
    sf::FloatRect FunctionCancelButton() const;
    sf::FloatRect FunctionSkipButton() const;
    sf::FloatRect FunctionDeckButton() const;
    int HitPlayerCard(sf::Vector2f position, int playerHandSize) const;
    std::optional<UnifiedHandHit> HitUnifiedPlayerHand(sf::Vector2f position, int playerFunctionHandSize, int playerNumberHandSize) const;
    std::optional<UnifiedHandHit> HitUnifiedFunctionCard(sf::Vector2f position, int playerFunctionHandSize, int playerNumberHandSize) const;
    sf::FloatRect UnifiedPlayerHandButton(int combinedIndex, int totalCards) const;
    int HitFunctionCard(sf::Vector2f position, int playerFunctionHandSize) const;
    int HitFunctionCardReverse(sf::Vector2f position, int playerFunctionHandSize) const;
    std::optional<CardColor> HitRecolorColor(sf::Vector2f position) const;
    sf::FloatRect DeclineResponseButton() const;
    bool HitDrawButton(sf::Vector2f position) const;
    bool HitNextRoundButton(sf::Vector2f position) const;
    bool HitRect(sf::Vector2f position, sf::FloatRect bounds) const;
};
