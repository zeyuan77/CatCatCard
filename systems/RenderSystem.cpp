#include "systems/RenderSystem.h"
#include "core/AssetPath.h"
#include "core/Constants.h"

#include <algorithm>
#include <array>

namespace
{
std::string AdvancedPhaseText(AdvancedPhase phase)
{
    switch (phase)
    {
    case AdvancedPhase::PlayerFunction:
        return "玩家功能牌阶段";
    case AdvancedPhase::PlayerNumber:
        return "玩家数字牌阶段";
    case AdvancedPhase::AIFunction:
        return "AI 功能牌阶段";
    case AdvancedPhase::AINumber:
        return "AI 数字牌阶段";
    }
    return "高级模式";
}

bool IsFunctionPhase(AdvancedPhase phase)
{
    return phase == AdvancedPhase::PlayerFunction || phase == AdvancedPhase::AIFunction;
}
}

RenderSystem::RenderSystem(const ResourceManager& resources)
    : resources_(resources)
{
}

void RenderSystem::DrawFunctionMode(sf::RenderWindow& window, const RenderParams& params) const
{
    const bool functionPhase = IsFunctionPhase(params.advancedPhase);
    DrawTable(window, params, false);
    DrawCharacters(window, *params.playerTexture);
    DrawCups(window, *params.cups, functionPhase ? params.functionDeckCount : params.deckCount, params.selectedCardIndex >= 0, params.mousePosition, !functionPhase);
    DrawAiSideHands(window, params);
    DrawFunctionModeHands(window, params);
    DrawCardAnimations(window, *params.cardAnimations);
    DrawGameplayControls(window, params.mousePosition, params.paused);
    DrawFunctionPhaseBanner(window, params);

    if (params.playerSkipNextFunctionTurn)
        DrawText(window, "玩家功能待跳过", {160.f, 82.f}, 18, sf::Color(231, 84, 90));
    if (params.aiSkipNextFunctionTurn)
        DrawText(window, "AI 功能待跳过", {830.f, 82.f}, 18, sf::Color(231, 84, 90));
    if (params.playerSkipNextNumberTurn)
        DrawText(window, "玩家数字待跳过", {160.f, 104.f}, 16, sf::Color(100, 180, 230));
    if (params.aiSkipNextNumberTurn)
        DrawText(window, "AI 数字待跳过", {830.f, 104.f}, 16, sf::Color(100, 180, 230));

    if (params.waitingForFunctionTarget)
    {
        FunctionCardType selectedTargetType = FunctionCardType::Demolish;
        if (params.playerFunctionHand && params.selectedFunctionCardIndex >= 0
            && params.selectedFunctionCardIndex < static_cast<int>(params.playerFunctionHand->size()))
        {
            selectedTargetType = (*params.playerFunctionHand)[params.selectedFunctionCardIndex].type;
        }

        for (int index = 0; index < static_cast<int>(params.cups->size()); ++index)
        {
            if (index == Constants::kDeckSlotIndex)
                continue;

            const Cup& cup = (*params.cups)[index];
            const bool selectable = selectedTargetType == FunctionCardType::Recolor
                ? true
                : (cup.occupied && cup.owner == TurnOwner::AI);
            if (!selectable)
                continue;

            const sf::FloatRect bounds = CupBounds(index);
            sf::RectangleShape outline(bounds.size);
            outline.setPosition(bounds.position);
            outline.setFillColor(sf::Color(255, 230, 92, 46));
            outline.setOutlineThickness(5.f);
            outline.setOutlineColor(sf::Color(255, 222, 80, 235));
            window.draw(outline);
        }
    }

    // 变色喵调色板（5 色：粉/绿/紫/棕/白）
    if (params.waitingForRecolorColor)
    {
        constexpr std::array<CardColor, 5> colors = {CardColor::Pink, CardColor::Green, CardColor::Purple, CardColor::Brown, CardColor::White};
        constexpr const char* labels[] = {"粉", "绿", "紫", "棕", "白"};
        const std::optional<CardColor> currentColor =
            params.recolorTargetCup >= 0 && params.recolorTargetCup < static_cast<int>(params.cups->size())
                ? std::optional<CardColor>((*params.cups)[params.recolorTargetCup].color)
                : std::nullopt;
        for (int i = 0; i < 5; ++i)
        {
            const sf::FloatRect bounds(
                {Constants::kRecolorPaletteStartX + i * Constants::kRecolorPaletteGap, Constants::kRecolorPaletteY},
                {Constants::kRecolorSwatchW, Constants::kRecolorSwatchH});
            const bool disabled = currentColor && *currentColor == colors[i];
            sf::RectangleShape swatch(bounds.size);
            swatch.setPosition(bounds.position);
            sf::Color fill = ToSfColor(colors[i]);
            if (disabled)
                fill.a = 115;
            swatch.setFillColor(fill);
            swatch.setOutlineThickness(3.f);
            swatch.setOutlineColor(disabled ? sf::Color(120, 120, 120, 210) : sf::Color(100, 100, 100, 200));
            window.draw(swatch);
            if (disabled)
            {
                sf::VertexArray slash(sf::PrimitiveType::Lines, 2);
                slash[0].position = bounds.position + sf::Vector2f(10.f, 10.f);
                slash[1].position = bounds.position + bounds.size - sf::Vector2f(10.f, 10.f);
                slash[0].color = sf::Color(120, 80, 80, 220);
                slash[1].color = sf::Color(120, 80, 80, 220);
                window.draw(slash);
            }
            DrawText(window, labels[i],
                    {bounds.position.x + (Constants::kRecolorSwatchW - 20.f) / 2.f,
                     bounds.position.y + (Constants::kRecolorSwatchH - 20.f) / 2.f},
                    20, disabled ? sf::Color(95, 95, 95) : (colors[i] == CardColor::White ? sf::Color(80, 80, 80) : sf::Color::White));
        }
    }

    // 玩家响应 AI 功能牌时的「不响应」按钮
    if (params.isPlayerResponseActive)
    {
        const sf::FloatRect declineBounds({Constants::kDeclineResponseX, Constants::kDeclineResponseY},
                                           {Constants::kDeclineResponseW, Constants::kDeclineResponseH});
        const bool declineHovered = params.mousePosition && declineBounds.contains(*params.mousePosition);
        DrawControlButton(window, declineBounds, "放弃响应", declineHovered, true);
    }

    if (functionPhase)
    {
        const sf::FloatRect functionDeckBounds({Constants::kFunctionDeckX, Constants::kFunctionDeckY},
                                               {Constants::kFunctionDeckW, Constants::kFunctionDeckH});
        const bool deckHovered = params.mousePosition && functionDeckBounds.contains(*params.mousePosition);
        if (deckHovered)
        {
            sf::RectangleShape deckHighlight(functionDeckBounds.size);
            deckHighlight.setPosition(functionDeckBounds.position);
            deckHighlight.setFillColor(sf::Color(255, 230, 92, 42));
            deckHighlight.setOutlineThickness(4.f);
            deckHighlight.setOutlineColor(sf::Color(255, 222, 80, 235));
            window.draw(deckHighlight);
        }
        DrawText(window, "功能牌牌堆", {Constants::kFunctionDeckX + 26.f, Constants::kFunctionDeckY + 24.f}, 20, sf::Color(124, 72, 92));
        DrawFunctionCardBack(window, {Constants::kFunctionDeckX + 42.f, Constants::kFunctionDeckY + 42.f});
        DrawText(window, "剩余", {Constants::kFunctionDeckX + 96.f, Constants::kFunctionDeckY + 72.f}, 18, sf::Color(116, 83, 72));
        DrawNumberSprites(window, params.functionDeckCount, {Constants::kFunctionDeckX + 92.f, Constants::kFunctionDeckY + 90.f}, 0.24f, sf::Color(255, 255, 255), -5.f);
        DrawFunctionCardInspector(window, *params.playerFunctionHand, params.selectedFunctionCardIndex, params.functionModeMessage, params.mousePosition);

        // 跳过按钮：仅玩家功能牌阶段显示
        if (!params.waitingForFunctionTarget && params.advancedPhase == AdvancedPhase::PlayerFunction)
        {
            const sf::FloatRect skipBounds({Constants::kFunctionSkipX, Constants::kFunctionSkipY},
                                            {Constants::kFunctionActionW, Constants::kFunctionActionH});
            const bool skipHovered = params.mousePosition && skipBounds.contains(*params.mousePosition);
            DrawControlButton(window, skipBounds, "跳过阶段", skipHovered, true);
        }

    }

    if (params.awaitingHandInspect)
        DrawSabotageInspectOverlay(window, params);

    if (params.roundState == RoundState::Settled || params.roundState == RoundState::MatchOver)
    {
        const bool hoveringNext = params.mousePosition && NextButtonBounds().contains(*params.mousePosition);
        DrawRoundResult(window, params.roundState, params.playerScore, params.aiScore, params.roundResultFade);
        DrawNextRoundButton(window, params.roundState, hoveringNext, params.roundResultFade);
    }
    if (params.previewFunctionCardIndex >= 0 && params.playerFunctionHand
        && params.previewFunctionCardIndex < static_cast<int>(params.playerFunctionHand->size()))
    {
        DrawFunctionCardPreview(window, (*params.playerFunctionHand)[params.previewFunctionCardIndex]);
    }
    if (params.paused)
        DrawPauseOverlay(window, params.mousePosition);
}

void RenderSystem::DrawFunctionPhaseBanner(sf::RenderWindow& window, const RenderParams& params) const
{
    const sf::FloatRect bounds({Constants::kPhaseBannerX, Constants::kPhaseBannerY},
                               {Constants::kPhaseBannerW, Constants::kPhaseBannerH});
    if (resources_.GetTexture(AssetPath::kPhaseStatusBanner))
    {
        DrawTexturedRect(window, AssetPath::kPhaseStatusBanner, bounds);
    }
    else
    {
        sf::RectangleShape fallback(bounds.size);
        fallback.setPosition(bounds.position);
        fallback.setFillColor(sf::Color(255, 246, 236, 205));
        fallback.setOutlineThickness(2.f);
        fallback.setOutlineColor(sf::Color(216, 142, 146, 170));
        window.draw(fallback);
    }

    DrawText(window, "功能牌模式", {bounds.position.x + 186.f, bounds.position.y + 18.f}, 24, sf::Color(124, 72, 92));
    DrawText(window, AdvancedPhaseText(params.advancedPhase), {bounds.position.x + 184.f, bounds.position.y + 48.f}, 16, sf::Color(104, 78, 82));

    const sf::FloatRect messageBounds({bounds.position.x + 56.f, bounds.position.y + 66.f},
                                      {bounds.size.x - 112.f, 22.f});
    sf::RectangleShape messagePanel(messageBounds.size);
    messagePanel.setPosition(messageBounds.position);
    messagePanel.setFillColor(sf::Color(255, 246, 236, 182));
    messagePanel.setOutlineThickness(1.f);
    messagePanel.setOutlineColor(sf::Color(216, 142, 146, 112));
    window.draw(messagePanel);
    DrawTextWrapped(window,
                    params.functionModeMessage,
                    {messageBounds.position.x + 14.f, messageBounds.position.y + 2.f},
                    15,
                    sf::Color(124, 72, 92),
                    messageBounds.size.x - 28.f,
                    17.f);

    constexpr std::array<AdvancedPhase, 4> phases = {
        AdvancedPhase::PlayerFunction,
        AdvancedPhase::PlayerNumber,
        AdvancedPhase::AIFunction,
        AdvancedPhase::AINumber,
    };
    constexpr std::array<float, 4> progressCentersX = {168.f, 229.f, 289.f, 350.f};
    constexpr float progressCenterY = 98.f;
    for (int index = 0; index < 4; ++index)
    {
        if (params.advancedPhase != phases[index])
            continue;

        constexpr float radius = 5.f;
        sf::CircleShape dot(radius);
        dot.setPosition({bounds.position.x + progressCentersX[index] - radius,
                         bounds.position.y + progressCenterY - radius});
        dot.setFillColor(sf::Color(216, 104, 138, 245));
        dot.setOutlineThickness(2.f);
        dot.setOutlineColor(sf::Color(255, 240, 246, 230));
        window.draw(dot);
    }
}

void RenderSystem::Draw(sf::RenderWindow& window, const RenderParams& params) const
{
    DrawTable(window, params);
    DrawCharacters(window, *params.playerTexture);
    DrawCups(window, *params.cups, params.deckCount, params.selectedCardIndex >= 0, params.mousePosition);
    DrawHands(window, *params.player, *params.aiPlayer, params.selectedCardIndex, params.dragPosition);
    DrawCardAnimations(window, *params.cardAnimations);
    DrawGameplayControls(window, params.mousePosition, params.paused);
    if (params.roundState == RoundState::Settled || params.roundState == RoundState::MatchOver)
    {
        const bool hoveringNext = params.mousePosition && NextButtonBounds().contains(*params.mousePosition);
        DrawRoundResult(window, params.roundState, params.playerScore, params.aiScore, params.roundResultFade);
        DrawNextRoundButton(window, params.roundState, hoveringNext, params.roundResultFade);
    }
    if (params.paused)
        DrawPauseOverlay(window, params.mousePosition);
}

int RenderSystem::HitCup(sf::Vector2f position, const std::vector<Cup>& cups) const
{
    for (int index = 0; index < static_cast<int>(cups.size()); ++index)
    {
        if (!cups[index].occupied && CupBounds(index).contains(position))
            return index;
    }
    return -1;
}

void RenderSystem::DrawCharacters(sf::RenderWindow& window, const std::string& playerTexture) const
{
    DrawTexturedFit(window, AssetPath::kOpponent, {{50.f, 132.f}, {196.f, 236.f}});
    DrawTexturedFit(window, playerTexture, {{920.f, 394.f}, {218.f, 270.f}});
}
