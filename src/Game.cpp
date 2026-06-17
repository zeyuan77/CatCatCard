#include "core/Game.h"

#include "core/Constants.h"
#include "core/HandLayout.h"

#include <algorithm>

// ============================================================================
// 构造 / 主循环
// ============================================================================

Game::Game()
    : resourceManager_(),
      window_(sf::VideoMode(resourceManager_.PreferredWindowSize()), "CatCatCard - SFML"),
      renderer_(resourceManager_)
{
    window_.setFramerateLimit(60);
    LoadSettings();
    characterSkins_ = {
        "images/characters/player.png",
        "images/characters/kitty.png",
        "images/characters/mermaid.png",
        "images/characters/cinderella.png",
        "images/characters/elsa.png",
        "images/characters/hero.png",
        "images/characters/belle.png",
        "images/characters/wild.png",
    };
    backgroundSkins_ = {
        "images/backgrounds/room.jpg",
        "images/backgrounds/rain.jpg",
        "images/backgrounds/night.jpg",
        "images/backgrounds/sunset.jpg",
        "images/backgrounds/christmas.jpg",
    };
    InitMatch();
}

void Game::Run()
{
    while (window_.isOpen())
    {
        ProcessEvents();
        Update();
        Render();
    }
}

// ============================================================================
// 事件处理
// ============================================================================

void Game::ProcessEvents()
{
    while (const std::optional event = window_.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window_.close();
            continue;
        }

        if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>())
        {
            mousePosition_ = sf::Vector2f(mouseMoved->position);
            if (selectedCardIndex_ >= 0)
                dragPosition_ = *mousePosition_;
            continue;
        }

        if (appState_ == AppState::Home)
            HandleCommand(input_.TranslateHomeEvent(*event));
        else if (appState_ == AppState::Shop)
            HandleCommand(input_.TranslateShopEvent(*event));
        else if (appState_ == AppState::Rules)
            HandleCommand(input_.TranslateRulesEvent(*event));
        else if (appState_ == AppState::FunctionMode)
        {
            const bool rightClick = event->is<sf::Event::MouseButtonPressed>()
                && event->getIf<sf::Event::MouseButtonPressed>()->button == sf::Mouse::Button::Right;
            const bool useNumberInput = !rightClick && data_.roundState != RoundState::Playing;
            if (useNumberInput)
                HandleCommand(input_.TranslateEvent(*event, static_cast<int>(data_.player.hand.size()), paused_));
            else
            {
                FunctionInputContext fctx;
                fctx.waitingForResponse = (chainState_ == ChainState::AwaitingPlayerResponse);
                fctx.waitingForFunctionTarget = waitingForFunctionTarget_;
                fctx.waitingForRecolorColor = waitingForRecolorColor_;
                fctx.awaitingDiscard = (chainState_ == ChainState::AwaitingDiscard);
                fctx.awaitingHandInspect = (chainState_ == ChainState::AwaitingHandInspect);
                HandleCommand(input_.TranslateFunctionModeEvent(*event,
                    static_cast<int>(data_.playerFunctionHand.size()),
                    static_cast<int>(data_.player.hand.size()),
                    paused_, fctx));
            }
        }
        else if (appState_ == AppState::Playing)
            HandleCommand(input_.TranslateEvent(*event, static_cast<int>(data_.player.hand.size()), paused_));
    }
}

// ============================================================================
// 帧更新
// ============================================================================

void Game::Update()
{
    const float deltaSeconds = frameClock_.restart().asSeconds();
    if (paused_)
        return;

    if (appState_ == AppState::FunctionMode)
    {
        UpdateAnimations(deltaSeconds);
        if (data_.roundState != RoundState::Playing)
            return;

        // 响应连锁：AI 在响应窗口内决策
        if (chainState_ == ChainState::AwaitingResponse)
        {
            if (aiClock_.getElapsedTime().asSeconds() >= Constants::kAiDelaySeconds)
                RunAIResponse();
            return;
        }

        // 玩家响应窗口：等待玩家输入，不自动推进
        if (chainState_ == ChainState::AwaitingPlayerResponse)
            return;

        if (data_.advancedPhase == AdvancedPhase::AIFunction)
            RunFunctionAITurn();
        else if (data_.advancedPhase == AdvancedPhase::AINumber)
            RunAdvancedAINumberTurn();
        return;
    }

    if (appState_ != AppState::Playing)
        return;

    UpdateAnimations(deltaSeconds);

    if (data_.roundState == RoundState::Playing && data_.currentTurn == TurnOwner::AI)
        RunAITurn();
}

// ============================================================================
// 渲染
// ============================================================================

void Game::Render()
{
    window_.clear(sf::Color(33, 39, 45));
    if (appState_ == AppState::Home)
    {
        renderer_.DrawHome(window_, mousePosition_);
        window_.display();
        return;
    }
    if (appState_ == AppState::Rules)
    {
        renderer_.DrawRules(window_, rulesTab_, rulesPage_, mousePosition_);
        window_.display();
        return;
    }
    if (appState_ == AppState::Shop)
    {
        renderer_.DrawShop(window_,
                           characterSkins_,
                           backgroundSkins_,
                           previewCharacterIndex_,
                           selectedCharacterIndex_,
                           previewBackgroundIndex_,
                           selectedBackgroundIndex_,
                           mousePosition_);
        window_.display();
        return;
    }
    if (appState_ == AppState::FunctionMode)
    {
        renderer_.DrawFunctionMode(window_, MakeFunctionRenderParams());
        window_.display();
        return;
    }

    renderer_.Draw(window_, MakeRenderParams());
    window_.display();
}

// ============================================================================
// 命令路由
// ============================================================================

void Game::HandleCommand(const InputCommand& command)
{
    if (command.action == InputAction::Quit)
    {
        SaveSettings();
        window_.close();
        return;
    }

    if (command.action == InputAction::Restart)
    {
        if (appState_ == AppState::FunctionMode)
            InitFunctionMode();
        else
        {
            InitMatch();
            appState_ = AppState::Playing;
        }
        paused_ = false;
        return;
    }

    mousePosition_ = command.position;

    switch (appState_)
    {
    case AppState::Home:
        HandleHomeCommand(command);
        break;
    case AppState::Shop:
        HandleShopCommand(command);
        break;
    case AppState::Rules:
        HandleRulesCommand(command);
        break;
    case AppState::FunctionMode:
        HandleFunctionCommand(command);
        break;
    case AppState::Playing:
        HandlePlayingCommand(command);
        break;
    }
}

bool Game::HandleGlobalCommand(const InputCommand& command)
{
    if (command.action == InputAction::TogglePause)
    {
        TogglePause();
        return true;
    }
    if (command.action == InputAction::BackHome)
    {
        ReturnToHome();
        return true;
    }
    return false;
}

void Game::HandleHomeCommand(const InputCommand& command)
{
    if (command.action == InputAction::StartGame)
        StartGame();
    else if (command.action == InputAction::StartFunctionMode)
        StartFunctionMode();
    else if (command.action == InputAction::OpenShop)
        OpenShop();
    else if (command.action == InputAction::OpenRules)
        OpenRules();
}

void Game::HandleShopCommand(const InputCommand& command)
{
    switch (command.action)
    {
    case InputAction::BackHome:
        BackHome();
        break;
    case InputAction::PreviousCharacter:
        MoveCharacterPreview(-1);
        break;
    case InputAction::NextCharacter:
        MoveCharacterPreview(1);
        break;
    case InputAction::SelectCharacter:
        SelectPreviewCharacter();
        break;
    case InputAction::PreviousBackground:
        MoveBackgroundPreview(-1);
        break;
    case InputAction::NextBackground:
        MoveBackgroundPreview(1);
        break;
    case InputAction::SelectBackground:
        SelectPreviewBackground();
        break;
    default:
        break;
    }
}

// ============================================================================
// 应用导航（Start / Shop / Pause / Home）
// ============================================================================

void Game::StartGame()
{
    appState_ = AppState::Playing;
    paused_ = false;
    InitMatch();
}

void Game::StartFunctionMode()
{
    appState_ = AppState::FunctionMode;
    paused_ = false;
    InitFunctionMode();
}

void Game::OpenShop()
{
    appState_ = AppState::Shop;
    previewCharacterIndex_ = selectedCharacterIndex_;
    previewBackgroundIndex_ = selectedBackgroundIndex_;
    selectedCardIndex_ = -1;
    dragPosition_.reset();
}

void Game::OpenRules()
{
    appState_ = AppState::Rules;
    rulesTab_ = RulesTab::Basic;
    rulesPage_ = 0;
    mousePosition_.reset();
    selectedCardIndex_ = -1;
    dragPosition_.reset();
}

void Game::HandleRulesCommand(const InputCommand& command)
{
    if (command.action == InputAction::BackHome)
    {
        BackHome();
        return;
    }

    if (command.action == InputAction::SelectRulesTab && command.index >= 0 && command.index < 4)
    {
        rulesTab_ = static_cast<RulesTab>(command.index);
        rulesPage_ = 0;
        return;
    }

    if (command.action == InputAction::PreviousRulesTab)
    {
        const int index = static_cast<int>(rulesTab_);
        rulesTab_ = static_cast<RulesTab>((index + 3) % 4);
        rulesPage_ = 0;
        return;
    }

    if (command.action == InputAction::NextRulesTab)
    {
        const int index = static_cast<int>(rulesTab_);
        rulesTab_ = static_cast<RulesTab>((index + 1) % 4);
        rulesPage_ = 0;
        return;
    }

    if (rulesTab_ == RulesTab::FunctionCards && command.action == InputAction::PreviousRulesPage)
    {
        rulesPage_ = std::max(0, rulesPage_ - 1);
        return;
    }

    if (rulesTab_ == RulesTab::FunctionCards && command.action == InputAction::NextRulesPage)
    {
        rulesPage_ = std::min(static_cast<int>(AllFunctionCardTypes().size()) - 1, rulesPage_ + 1);
        return;
    }
}

void Game::BackHome()
{
    appState_ = AppState::Home;
    paused_ = false;
    selectedCardIndex_ = -1;
    dragPosition_.reset();
}

void Game::TogglePause()
{
    if (appState_ != AppState::Playing && appState_ != AppState::FunctionMode)
        return;

    paused_ = !paused_;
    selectedCardIndex_ = -1;
    dragPosition_.reset();
    DismissFunctionPreview();
    if (!paused_)
    {
        aiClock_.restart();
        frameClock_.restart();
    }
}

void Game::ReturnToHome()
{
    appState_ = AppState::Home;
    paused_ = false;
    selectedCardIndex_ = -1;
    selectedFunctionCardIndex_ = -1;
    DismissFunctionPreview();
    waitingForFunctionTarget_ = false;
    dragPosition_.reset();
    cardAnimations_.clear();
    eventQueue_.clear();
}

void Game::MoveCharacterPreview(int direction)
{
    if (characterSkins_.empty())
        return;

    previewCharacterIndex_ = (previewCharacterIndex_ + direction + static_cast<int>(characterSkins_.size())) %
                             static_cast<int>(characterSkins_.size());
}

void Game::MoveBackgroundPreview(int direction)
{
    if (backgroundSkins_.empty())
        return;

    previewBackgroundIndex_ = (previewBackgroundIndex_ + direction + static_cast<int>(backgroundSkins_.size())) %
                              static_cast<int>(backgroundSkins_.size());
}

void Game::SelectPreviewCharacter()
{
    selectedCharacterIndex_ = previewCharacterIndex_;
    SaveSettings();
}

void Game::SelectPreviewBackground()
{
    selectedBackgroundIndex_ = previewBackgroundIndex_;
    SaveSettings();
}

const std::string& Game::SelectedCharacterTexture() const
{
    static const std::string fallback = "images/characters/player.png";
    if (selectedCharacterIndex_ < 0 || selectedCharacterIndex_ >= static_cast<int>(characterSkins_.size()))
        return fallback;
    return characterSkins_[selectedCharacterIndex_];
}

const std::string& Game::SelectedBackgroundTexture() const
{
    static const std::string fallback = "images/backgrounds/room.jpg";
    if (selectedBackgroundIndex_ < 0 || selectedBackgroundIndex_ >= static_cast<int>(backgroundSkins_.size()))
        return fallback;
    return backgroundSkins_[selectedBackgroundIndex_];
}

// ============================================================================
// 配置持久化
// ============================================================================

void Game::SaveSettings()
{
    config_.SetInt("character_index", selectedCharacterIndex_);
    config_.SetInt("background_index", selectedBackgroundIndex_);
    config_.Save(configPath_);
}

void Game::LoadSettings()
{
    if (!config_.Load(configPath_))
        return;

    if (const auto val = config_.GetInt("character_index"))
    {
        selectedCharacterIndex_ = *val;
        previewCharacterIndex_ = *val;
    }
    if (const auto val = config_.GetInt("background_index"))
    {
        selectedBackgroundIndex_ = *val;
        previewBackgroundIndex_ = *val;
    }
}

// ============================================================================
// 事件队列
// ============================================================================

void Game::PublishEvent(const GameEvent& event)
{
    eventQueue_.push_back(event);
}

void Game::ProcessEventQueue()
{
    while (!eventQueue_.empty())
    {
        GameEvent event = eventQueue_.front();
        eventQueue_.erase(eventQueue_.begin());

        if (event.type == GameEventType::FunctionCardUsed)
        {
            if (TryVetoEvent(event))
                continue;

            // 功能牌效果通过 EffectContext 直接结算，不再在事件队列中处理
            // 事件队列保留给未来可能的打断/连锁机制
        }
    }
}

bool Game::TryVetoEvent(GameEvent& event)
{
    if (event.type != GameEventType::FunctionCardUsed)
        return false;

    std::vector<FunctionCard>& reactorHand =
        event.source == TurnOwner::Player ? data_.aiFunctionHand : data_.playerFunctionHand;

    const auto veto = std::find_if(reactorHand.begin(), reactorHand.end(), [](const FunctionCard& card) {
        return card.type == FunctionCardType::Veto;
    });
    if (veto == reactorHand.end())
        return false;

    reactorHand.erase(veto);
    event.cancelled = true;
    functionModeMessage_ = event.source == TurnOwner::Player ? "AI 使用否决喵取消了你的功能牌" : "你使用否决喵取消了 AI 的功能牌";
    EndFunctionPhase();
    return true;
}

// ============================================================================
// 渲染参数构建
// ============================================================================

RenderParams Game::MakeRenderParams() const
{
    RenderParams p;
    p.backgroundTexture = &SelectedBackgroundTexture();
    p.playerTexture = &SelectedCharacterTexture();
    p.cups = &data_.cups;
    p.player = &data_.player;
    p.aiPlayer = &data_.aiPlayer;
    p.deckCount = data_.deck.Count();
    p.currentTurn = data_.currentTurn;
    p.roundState = data_.roundState;
    p.playerScore = CalculateTotalScore(TurnOwner::Player);
    p.aiScore = CalculateTotalScore(TurnOwner::AI);
    p.playerRoundsWon = data_.player.roundsWon;
    p.aiRoundsWon = data_.aiPlayer.roundsWon;
    p.selectedCardIndex = selectedCardIndex_;
    p.dragPosition = dragPosition_;
    p.mousePosition = mousePosition_;
    p.cardAnimations = &cardAnimations_;
    p.roundResultFade = roundResultFade_;
    p.paused = paused_;
    return p;
}

RenderParams Game::MakeFunctionRenderParams() const
{
    RenderParams p = MakeRenderParams();
    p.playerFunctionHand = &data_.playerFunctionHand;
    p.aiFunctionHand = &data_.aiFunctionHand;
    p.functionDeckCount = data_.functionDeck.Count();
    p.selectedFunctionCardIndex = selectedFunctionCardIndex_;
    p.previewFunctionCardIndex = previewFunctionCardIndex_;
    p.functionModeMessage = functionModeMessage_;
    p.advancedPhase = data_.advancedPhase;
    p.playerSkipNextFunctionTurn = data_.playerSkipNextFunctionTurn;
    p.aiSkipNextFunctionTurn = data_.aiSkipNextFunctionTurn;
    p.playerSkipNextNumberTurn = data_.playerSkipNextNumberTurn;
    p.aiSkipNextNumberTurn = data_.aiSkipNextNumberTurn;
    p.waitingForFunctionTarget = waitingForFunctionTarget_;
    p.waitingForRecolorColor = waitingForRecolorColor_;
    p.recolorTargetCup = recolorTargetCup_;
    p.isPlayerResponseActive = chainState_ == ChainState::AwaitingPlayerResponse;
    p.awaitingHandInspect = chainState_ == ChainState::AwaitingHandInspect;
    p.sabotageChoosingInspect = sabotageChoosingInspect_;
    p.sabotageTarget = sabotageTarget_;
    p.sabotageInspectedFunc = &sabotageInspectedFunc_;
    p.sabotageInspectedNum = &sabotageInspectedNum_;
    return p;
}

// ============================================================================
// 动画
// ============================================================================

void Game::UpdateAnimations(float deltaSeconds)
{
    constexpr float kCardFlightDuration = 0.28f;
    for (CardFlightAnimation& animation : cardAnimations_)
        animation.progress = std::min(1.f, animation.progress + deltaSeconds / kCardFlightDuration);

    cardAnimations_.erase(std::remove_if(cardAnimations_.begin(),
                                         cardAnimations_.end(),
                                         [](const CardFlightAnimation& animation) { return animation.progress >= 1.f; }),
                          cardAnimations_.end());

    if (data_.roundState == RoundState::Settled || data_.roundState == RoundState::MatchOver)
        roundResultFade_ = std::min(1.f, roundResultFade_ + deltaSeconds / 0.32f);
    else
        roundResultFade_ = 0.f;
}

void Game::AddCardFlight(const NumberCard& card, sf::Vector2f from, sf::Vector2f to, bool faceUp)
{
    CardFlightAnimation animation;
    animation.card = card;
    animation.from = from;
    animation.to = to;
    animation.faceUp = faceUp;
    cardAnimations_.push_back(animation);
}

// ============================================================================
// 坐标辅助
// ============================================================================

sf::Vector2f Game::HandCardPosition(TurnOwner owner, int index) const
{
    if (appState_ == AppState::FunctionMode && owner == TurnOwner::Player)
    {
        const int totalCards = static_cast<int>(data_.player.hand.size() + data_.playerFunctionHand.size());
        return HandLayout::CenteredCardPosition(
            HandLayout::UnifiedPlayerHandBounds(index, totalCards),
            {Constants::kCardWidth, Constants::kCardHeight});
    }

    const float y = owner == TurnOwner::Player ? Constants::kPlayerHandY : Constants::kAiHandY;
    return {Constants::kHandStartX + index * Constants::kHandGap, y};
}

sf::Vector2f Game::DeckCardPosition() const
{
    const int row = Constants::kDeckSlotIndex / Constants::kGridColumns;
    const int col = Constants::kDeckSlotIndex % Constants::kGridColumns;
    return {Constants::kBoardStartX + col * Constants::kTileSize + 44.f,
            Constants::kBoardStartY + row * Constants::kTileSize + 34.f};
}

sf::Vector2f Game::CupCardPosition(int cupIndex) const
{
    const int row = cupIndex / Constants::kGridColumns;
    const int col = cupIndex % Constants::kGridColumns;
    return {Constants::kBoardStartX + col * Constants::kTileSize + (Constants::kTileSize - Constants::kCardWidth) / 2.f,
            Constants::kBoardStartY + row * Constants::kTileSize + 30.f};
}

Player& Game::CurrentPlayer()
{
    return data_.currentTurn == TurnOwner::Player ? data_.player : data_.aiPlayer;
}
