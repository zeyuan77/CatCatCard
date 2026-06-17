#pragma once

#include "core/GameState.h"
#include "gameplay/Cup.h"
#include "gameplay/FunctionCard.h"
#include "gameplay/Player.h"
#include "systems/ResourceManager.h"

#include <SFML/Graphics.hpp>

#include <optional>
#include <string>
#include <vector>

class Deck;

struct CardFlightAnimation
{
    NumberCard card;
    sf::Vector2f from{};
    sf::Vector2f to{};
    float progress = 0.f;
    bool faceUp = true;
};

// 渲染参数聚合结构体：替代 Draw / DrawFunctionMode 的长参数列表。
// 使用指针指向外部数据（不拥有所有权），未设置的字段取默认值。
struct RenderParams
{
    // 场景资源
    const std::string* backgroundTexture = nullptr;
    const std::string* playerTexture = nullptr;

    // 游戏状态
    const std::vector<Cup>* cups = nullptr;
    const Player* player = nullptr;
    const Player* aiPlayer = nullptr;
    int deckCount = 0;
    TurnOwner currentTurn = TurnOwner::Player;
    RoundState roundState = RoundState::Playing;
    int playerScore = 0;
    int aiScore = 0;
    int playerRoundsWon = 0;
    int aiRoundsWon = 0;

    // 交互态
    int selectedCardIndex = -1;
    std::optional<sf::Vector2f> dragPosition;
    std::optional<sf::Vector2f> mousePosition;

    // 动画
    const std::vector<CardFlightAnimation>* cardAnimations = nullptr;
    float roundResultFade = 0.f;
    bool paused = false;

    // 功能牌模式扩展（Draw 中忽略，DrawFunctionMode 使用）
    const std::vector<FunctionCard>* playerFunctionHand = nullptr;
    const std::vector<FunctionCard>* aiFunctionHand = nullptr;
    int functionDeckCount = 0;
    int selectedFunctionCardIndex = -1;
    int previewFunctionCardIndex = -1;
    std::string functionModeMessage;
    AdvancedPhase advancedPhase = AdvancedPhase::PlayerFunction;
    bool playerSkipNextFunctionTurn = false;
    bool aiSkipNextFunctionTurn = false;
    bool playerSkipNextNumberTurn = false;
    bool aiSkipNextNumberTurn = false;
    bool waitingForFunctionTarget = false;
    bool waitingForRecolorColor = false;
    int recolorTargetCup = -1;
    bool isPlayerResponseActive = false;
    bool awaitingHandInspect = false;
    bool sabotageChoosingInspect = false;
    TurnOwner sabotageTarget = TurnOwner::AI;
    const std::vector<int>* sabotageInspectedFunc = nullptr;
    const std::vector<int>* sabotageInspectedNum = nullptr;
};

class RenderSystem
{
public:
    explicit RenderSystem(const ResourceManager& resources);

    void DrawHome(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePosition) const;
    void DrawRules(sf::RenderWindow& window, RulesTab activeTab, int page, std::optional<sf::Vector2f> mousePosition) const;
    void DrawShop(sf::RenderWindow& window,
                  const std::vector<std::string>& characterSkins,
                  const std::vector<std::string>& backgroundSkins,
                  int previewCharacterIndex,
                  int selectedCharacterIndex,
                  int previewBackgroundIndex,
                  int selectedBackgroundIndex,
                  std::optional<sf::Vector2f> mousePosition) const;
    void DrawFunctionMode(sf::RenderWindow& window, const RenderParams& params) const;

    void Draw(sf::RenderWindow& window, const RenderParams& params) const;

    int HitCup(sf::Vector2f position, const std::vector<Cup>& cups) const;

private:
    void DrawTable(sf::RenderWindow& window, const RenderParams& params, bool drawStatusText = true) const;
    void DrawFunctionPhaseBanner(sf::RenderWindow& window, const RenderParams& params) const;
    void DrawCharacters(sf::RenderWindow& window, const std::string& playerTexture) const;
    void DrawShopPanel(sf::RenderWindow& window,
                       sf::FloatRect panel,
                       const std::string& titleTexture,
                       const std::string& previewTexture,
                       const std::string& label,
                       bool selected,
                       bool previousHovered,
                       bool nextHovered,
                       bool selectHovered) const;
    void DrawCups(sf::RenderWindow& window,
                  const std::vector<Cup>& cups,
                  int deckCount,
                  bool draggingCard,
                  std::optional<sf::Vector2f> mousePosition,
                  bool drawDeckSlot = true) const;
    void DrawCup(sf::RenderWindow& window,
                 const Cup& cup,
                 int index,
                 int deckCount,
                 bool draggingCard,
                 std::optional<sf::Vector2f> mousePosition,
                 bool drawDeckSlot = true) const;
    void DrawShrinkEffect(sf::RenderWindow& window, sf::FloatRect cupBounds, bool hasPlacedCard) const;
    void DrawDeckSlot(sf::RenderWindow& window, sf::FloatRect bounds, int deckCount, bool hovered) const;
    void DrawBackground(sf::RenderWindow& window, const std::string& relativePath) const;
    void DrawCroppedFit(sf::RenderWindow& window,
                        const std::string& relativePath,
                        sf::FloatRect bounds,
                        unsigned int sourceY,
                        unsigned int sourceHeight,
                        sf::Color tint = sf::Color::White) const;
    void DrawTexturedRect(sf::RenderWindow& window, const std::string& relativePath, sf::FloatRect bounds, sf::Color tint = sf::Color::White) const;
    void DrawTexturedFit(sf::RenderWindow& window, const std::string& relativePath, sf::FloatRect bounds, sf::Color tint = sf::Color::White) const;
    void DrawHomeButton(sf::RenderWindow& window, const std::string& relativePath, sf::FloatRect bounds, bool hovered) const;
    void DrawHands(sf::RenderWindow& window,
                   const Player& player,
                   const Player& aiPlayer,
                   int selectedCardIndex,
                   std::optional<sf::Vector2f> dragPosition) const;
    void DrawFunctionModeHands(sf::RenderWindow& window, const RenderParams& params) const;
    void DrawAiSideHands(sf::RenderWindow& window, const RenderParams& params) const;
    sf::FloatRect UnifiedPlayerHandBounds(int combinedIndex, int totalCards) const;
    void DrawCard(sf::RenderWindow& window, const NumberCard& card, sf::FloatRect bounds, bool selected, float alpha = 255.f) const;
    void DrawCard(sf::RenderWindow& window, const NumberCard& card, sf::Vector2f position, bool selected, float alpha = 255.f) const;
    void DrawCardBack(sf::RenderWindow& window, sf::Vector2f position) const;
    void DrawFunctionCard(sf::RenderWindow& window, const FunctionCard& card, sf::FloatRect bounds, bool selected, float alpha = 255.f) const;
    void DrawFunctionCard(sf::RenderWindow& window, const FunctionCard& card, sf::Vector2f position, bool selected, float alpha = 255.f) const;
    void DrawFunctionCardBack(sf::RenderWindow& window, sf::Vector2f position, float alpha = 255.f) const;
    void DrawFunctionCardInspector(sf::RenderWindow& window,
                                   const std::vector<FunctionCard>& playerHand,
                                   int selectedFunctionCardIndex,
                                   const std::string& functionModeMessage,
                                   std::optional<sf::Vector2f> mousePosition) const;
    void DrawFunctionCardPreview(sf::RenderWindow& window, const FunctionCard& card) const;
    void DrawSabotageInspectOverlay(sf::RenderWindow& window, const RenderParams& params) const;
    void DrawDrawButton(sf::RenderWindow& window, int deckCount, bool enabled) const;
    void DrawCardAnimations(sf::RenderWindow& window, const std::vector<CardFlightAnimation>& cardAnimations) const;
    void DrawGameplayControls(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePosition, bool paused) const;
    void DrawControlButton(sf::RenderWindow& window, sf::FloatRect bounds, const std::string& label, bool hovered, bool active) const;
    void DrawPauseOverlay(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePosition) const;
    void DrawRoundResult(sf::RenderWindow& window, RoundState roundState, int playerScore, int aiScore, float alpha) const;
    void DrawNextRoundButton(sf::RenderWindow& window, RoundState roundState, bool hovered, float alpha) const;
    void DrawText(sf::RenderWindow& window, const std::string& content, sf::Vector2f position, unsigned int size, sf::Color color) const;
    void DrawTextWrapped(sf::RenderWindow& window,
                         const std::string& content,
                         sf::Vector2f position,
                         unsigned int size,
                         sf::Color color,
                         float maxWidth,
                         float lineHeight) const;
    void DrawDigit(sf::RenderWindow& window, int digit, sf::Vector2f origin, float scale, sf::Color color) const;
    void DrawNumber(sf::RenderWindow& window, int value, sf::Vector2f origin, float scale, sf::Color color) const;
    void DrawNumberSprites(sf::RenderWindow& window,
                           int value,
                           sf::Vector2f origin,
                           float scale,
                           sf::Color tint,
                           float digitGap = 2.f) const;
    void DrawLetter(sf::RenderWindow& window, const char* code, sf::Vector2f origin, sf::Color color) const;
    void DrawOwnerBadge(sf::RenderWindow& window, TurnOwner owner, sf::Vector2f origin, float size) const;
    void DrawColorBadge(sf::RenderWindow& window, CardColor color, sf::Vector2f origin, float size) const;
    std::string CupTexture(CardColor color) const;
    std::string TileTexture(const Cup& cup, int index) const;
    std::string CardTexture(const NumberCard& card) const;
    std::string PlacementTexture(const NumberCard& card, const Cup& cup) const;
    std::string CatTexture(const NumberCard& card) const;
    std::string CardAssetColor(CardColor color) const;
    std::string PlacementAssetColor(CardColor color) const;
    std::string StatusText(TurnOwner currentTurn, RoundState roundState, int playerScore, int aiScore) const;
    sf::FloatRect CardBounds(int index, float y) const;
    sf::FloatRect CupBounds(int index) const;
    sf::FloatRect NextButtonBounds() const;

    const ResourceManager& resources_;
};
