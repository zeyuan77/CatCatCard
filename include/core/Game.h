#pragma once

#include "core/GameData.h"
#include "core/GameEvent.h"
#include "core/GameState.h"
#include "core/SimpleConfig.h"
#include "gameplay/AI.h"
#include "gameplay/Cup.h"
#include "gameplay/Deck.h"
#include "gameplay/FunctionCard.h"
#include "gameplay/Player.h"
#include "systems/InputSystem.h"
#include "systems/ResourceManager.h"
#include "systems/RenderSystem.h"

#include <SFML/Graphics.hpp>

#include <optional>
#include <string>
#include <vector>

class Game
{
public:
    Game();
    void Run();

private:
    void ProcessEvents();
    void Update();
    void Render();
    void HandleCommand(const InputCommand& command);
    void HandleHomeCommand(const InputCommand& command);
    void HandleShopCommand(const InputCommand& command);
    void HandleRulesCommand(const InputCommand& command);
    void HandlePlayingCommand(const InputCommand& command);
    void HandleFunctionCommand(const InputCommand& command);
    bool HandleGlobalCommand(const InputCommand& command);

    void StartGame();
    void StartFunctionMode();
    void OpenShop();
    void OpenRules();
    void BackHome();
    void MoveCharacterPreview(int direction);
    void MoveBackgroundPreview(int direction);
    void SelectPreviewCharacter();
    void SelectPreviewBackground();
    const std::string& SelectedCharacterTexture() const;
    const std::string& SelectedBackgroundTexture() const;
    void TogglePause();
    void ReturnToHome();
    void SaveSettings();
    void LoadSettings();
    void InitMatch();
    void InitFunctionMode();
    void InitAdvancedRound();
    void DealInitialFunctionCards();
    std::optional<FunctionCard> DrawFunctionCard(std::vector<FunctionCard>& hand);
    void DrawPlayerFunctionCard();
    void SelectFunctionCard(int index);
    void PreviewFunctionCard(int index);
    void DismissFunctionPreview();
    void ConfirmFunctionCard();
    void CancelFunctionCard();
    void SelectFunctionTarget(sf::Vector2f position);
    int HitFunctionTargetCup(sf::Vector2f position) const;
    int HitRecolorTargetCup(sf::Vector2f position) const;
    void EndFunctionPhase();
    void EndAdvancedNumberPhase();
    void BeginAdvancedPhase(AdvancedPhase phase);
    void RunFunctionAITurn();
    void RunAdvancedAINumberTurn();
    bool IsAdvancedFunctionPhase() const;
    bool IsAdvancedPlayerNumberPhase() const;

    // 响应连锁：功能牌出牌时的对方响应窗口
    void BeginResponseWindow(int cardIndex, int cupTarget);
    void RunAIResponse();
    void ResolveFunctionChain();

    // 双向响应连锁：AI 出牌 → 玩家响应
    void AITryPlayFunctionCard();
    void BeginPlayerResponseWindow(int aiCardIndex, int cupTarget);
    void ResolveAIFunctionChain();

    // 功能牌历史追踪
    void RecordFunctionCardToHistory(const FunctionCard& card);

    // 贪心喵：丢弃选择
    void BeginDiscardAfterGreed();
    void AiChooseGreedDiscard();
    void CompleteGreedDiscard(int handIndex, bool isFunctionCard);

    // 过河拆喵：手牌查看
    void BeginHandInspect(TurnOwner target);
    void AiChooseSabotageTarget();
    void CompleteSabotage(int handIndex, bool isFunctionCard);
    bool HitSabotageCandidateCard(sf::Vector2f position, int& handIndex, bool& isFunctionCard) const;
    bool HitSabotageInspectCard(sf::Vector2f position, int& handIndex, bool& isFunctionCard) const;
    int SabotageInspectLimit() const;
    int SabotageSelectedCount() const;

    // 发财喵/贪心喵摸牌辅助
    void DrawNumberCardToHand(Player& player, int count);

    // 事件队列：发布事件并集中处理；反应型功能牌（如否决喵）在此插队。
    void PublishEvent(const GameEvent& event);
    void ProcessEventQueue();
    bool TryVetoEvent(GameEvent& event);
    void InitRound();
    void InitCups();
    void DealInitialCards();
    std::optional<NumberCard> DrawNumberCard(Player& player);
    bool PlaceCardToCup(TurnOwner owner, int cardIndex, int cupIndex);
    int CalculateScore(const NumberCard& card, const Cup& cup) const;
    int CalculateTotalScore(TurnOwner owner) const;
    bool IsRoundOver() const;
    void SettleRound();
    bool IsMatchOver() const;
    void EndTurn();
    void RunAITurn();
    void UpdateAnimations(float deltaSeconds);
    void AddCardFlight(const NumberCard& card, sf::Vector2f from, sf::Vector2f to, bool faceUp);
    RenderParams MakeRenderParams() const;
    RenderParams MakeFunctionRenderParams() const;
    sf::Vector2f HandCardPosition(TurnOwner owner, int index) const;
    sf::Vector2f DeckCardPosition() const;
    sf::Vector2f CupCardPosition(int cupIndex) const;
    Player& CurrentPlayer();

    ResourceManager resourceManager_;
    sf::RenderWindow window_;
    GameData data_;
    int selectedFunctionCardIndex_ = -1;
    int previewFunctionCardIndex_ = -1;
    std::string functionModeMessage_;
    bool waitingForFunctionTarget_ = false;
    bool playerFunctionDrawnThisPhase_ = false;
    bool aiFunctionDrawnThisPhase_ = false;

    // 变色喵多步选择状态
    bool waitingForRecolorColor_ = false;
    int recolorTargetCup_ = -1;      // 第一步选中的杯位索引
    CardColor recolorSelectedColor_ = CardColor::White; // 第二步选中的颜色

    std::vector<GameEvent> eventQueue_;

    // 响应连锁状态
    ChainState chainState_ = ChainState::None;
    int pendingCardIndex_ = -1;  // 被响应中的玩家功能牌在手牌中的索引
    int pendingTarget_ = -1;     // 目标杯位（-1 表示无目标）
    int aiPendingCardIndex_ = -1; // AI 打出的功能牌在 AI 手牌中的索引

    // 贪心喵丢弃状态
    std::vector<int> greedDiscardCandidates_;   // 候选丢弃牌索引
    bool greedDiscardingFunction_ = false;      // true=弃功能牌, false=弃数字牌

    // 过河拆喵手牌查看状态
    TurnOwner sabotageTarget_ = TurnOwner::Player;
    bool sabotageChoosingInspect_ = false;     // true=选择要查看的手牌，false=从已查看牌中选丢弃
    std::vector<int> sabotageInspectedFunc_;    // 已选查看的功能牌索引（最多3张）
    std::vector<int> sabotageInspectedNum_;     // 已选查看的数字牌索引（最多3张）
    std::string sabotageInspectMsg_;            // 查看结果的描述文本

    AI ai_;
    SimpleConfig config_;
    std::filesystem::path configPath_ = "settings.cfg";
    InputSystem input_;
    RenderSystem renderer_;
    AppState appState_ = AppState::Home;
    std::vector<std::string> characterSkins_;
    std::vector<std::string> backgroundSkins_;
    int previewCharacterIndex_ = 0;
    int selectedCharacterIndex_ = 0;
    int previewBackgroundIndex_ = 0;
    int selectedBackgroundIndex_ = 0;
    RulesTab rulesTab_ = RulesTab::Basic;
    int rulesPage_ = 0;
    int selectedCardIndex_ = -1;
    bool paused_ = false;
    std::vector<CardFlightAnimation> cardAnimations_;
    float roundResultFade_ = 0.f;
    std::optional<sf::Vector2f> dragPosition_;
    std::optional<sf::Vector2f> mousePosition_;
    sf::Clock aiClock_;
    sf::Clock frameClock_;
};
