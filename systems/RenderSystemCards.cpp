#include "systems/RenderSystem.h"
#include "core/AssetPath.h"
#include "core/Constants.h"
#include "core/HandLayout.h"

#include <algorithm>
#include <cmath>

void RenderSystem::DrawHands(sf::RenderWindow& window,
                             const Player& player,
                             const Player& aiPlayer,
                             int selectedCardIndex,
                             std::optional<sf::Vector2f> dragPosition) const
{
    for (int index = 0; index < static_cast<int>(aiPlayer.hand.size()); ++index)
        DrawCardBack(window, {Constants::kHandStartX + index * Constants::kHandGap, Constants::kAiHandY});

    for (int index = 0; index < static_cast<int>(player.hand.size()); ++index)
    {
        if (index == selectedCardIndex && dragPosition)
            continue;

        const bool selected = index == selectedCardIndex;
        sf::Vector2f position = {Constants::kHandStartX + index * Constants::kHandGap, Constants::kPlayerHandY};
        if (selected)
            position.y -= 16.f;
        DrawCard(window, player.hand[index], position, selected);
    }

    if (selectedCardIndex >= 0 && selectedCardIndex < static_cast<int>(player.hand.size()) && dragPosition)
        DrawCard(window, player.hand[selectedCardIndex], *dragPosition - sf::Vector2f(Constants::kCardWidth / 2.f, Constants::kCardHeight / 2.f), true);
}

void RenderSystem::DrawFunctionModeHands(sf::RenderWindow& window, const RenderParams& params) const
{
    const int numberCount = static_cast<int>(params.player->hand.size());
    const int functionCount = params.playerFunctionHand ? static_cast<int>(params.playerFunctionHand->size()) : 0;
    const int totalCards = numberCount + functionCount;

    DrawText(window, "我的手牌", {Constants::kUnifiedHandStartX, Constants::kUnifiedPlayerHandLabelY}, 20, sf::Color(108, 82, 82));

    for (int index = 0; index < numberCount; ++index)
    {
        if (index == params.selectedCardIndex && params.dragPosition)
            continue;

        sf::FloatRect bounds = UnifiedPlayerHandBounds(index, totalCards);
        const bool selected = index == params.selectedCardIndex;
        if (selected)
            bounds.position.y -= 14.f;
        DrawCard(window, params.player->hand[index], bounds, selected);
    }

    for (int index = 0; index < functionCount; ++index)
    {
        sf::FloatRect bounds = UnifiedPlayerHandBounds(numberCount + index, totalCards);
        const bool selected = index == params.selectedFunctionCardIndex;
        if (selected)
            bounds.position.y -= 14.f;

        const FunctionCard& functionCard = (*params.playerFunctionHand)[index];
        const bool canRespond = functionCard.type == FunctionCardType::Veto || functionCard.type == FunctionCardType::Skip;
        const float alpha = params.isPlayerResponseActive && !canRespond ? 105.f : 255.f;
        DrawFunctionCard(window, functionCard, bounds, selected, alpha);
    }

    if (params.selectedCardIndex >= 0 && params.selectedCardIndex < numberCount && params.dragPosition)
    {
        const sf::Vector2f position = *params.dragPosition - sf::Vector2f(Constants::kUnifiedHandCardWidth / 2.f, Constants::kUnifiedHandCardHeight / 2.f);
        const sf::FloatRect bounds(position, {Constants::kUnifiedHandCardWidth, Constants::kUnifiedHandCardHeight});
        DrawCard(window, params.player->hand[params.selectedCardIndex], bounds, true);
    }

}

void RenderSystem::DrawAiSideHands(sf::RenderWindow& window, const RenderParams& params) const
{
    if (!params.aiPlayer || !params.aiFunctionHand)
        return;

    auto drawCompactRow = [&](const std::string& label, int count, sf::Vector2f labelPosition, sf::Vector2f cardPosition, bool functionCards) {
        DrawText(window, label, labelPosition, 18, sf::Color(108, 82, 82));

        const int visibleCards = std::min(count, Constants::kAiSideHandVisibleCards);
        for (int index = 0; index < visibleCards; ++index)
        {
            const sf::Vector2f position = cardPosition + sf::Vector2f(index * Constants::kAiSideHandGap, 0.f);
            if (functionCards)
                DrawFunctionCardBack(window, position, 226.f);
            else
                DrawCardBack(window, position);
        }

        const float countX = Constants::kAiSideHandStartX + 128.f;
        DrawText(window, "x", {countX, cardPosition.y + 42.f}, 18, sf::Color(116, 83, 72));
        DrawNumberSprites(window, count, {countX + 18.f, cardPosition.y + 27.f}, 0.22f, sf::Color(255, 255, 255), -6.f);
    };

    drawCompactRow("AI 普通牌",
                   static_cast<int>(params.aiPlayer->hand.size()),
                   {Constants::kAiSideHandStartX, Constants::kAiNumberSideHandY - 26.f},
                   {Constants::kAiSideHandStartX, Constants::kAiNumberSideHandY},
                   false);
    drawCompactRow("AI 功能牌",
                   static_cast<int>(params.aiFunctionHand->size()),
                   {Constants::kAiSideHandStartX, Constants::kAiFunctionSideHandY - 26.f},
                   {Constants::kAiSideHandStartX, Constants::kAiFunctionSideHandY},
                   true);
}

sf::FloatRect RenderSystem::UnifiedPlayerHandBounds(int combinedIndex, int totalCards) const
{
    return HandLayout::UnifiedPlayerHandBounds(combinedIndex, totalCards);
}

void RenderSystem::DrawCard(sf::RenderWindow& window, const NumberCard& card, sf::FloatRect bounds, bool selected, float alpha) const
{
    const std::string texturePath = AssetPath::CardFile(card.color, card.value);
    if (resources_.GetTexture(texturePath))
    {
        DrawTexturedRect(window, texturePath, bounds, sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha)));
    }
    else
    {
        sf::Color fill = ToSfColor(card.color);
        fill.a = static_cast<std::uint8_t>(alpha);
        sf::RectangleShape cardShape(bounds.size);
        cardShape.setPosition(bounds.position);
        cardShape.setFillColor(fill);
        window.draw(cardShape);

        DrawNumber(window,
                   card.value,
                   bounds.position + sf::Vector2f(bounds.size.x * 0.38f, bounds.size.y * 0.66f),
                   bounds.size.x / Constants::kCardWidth * 0.75f,
                   sf::Color(33, 36, 39, static_cast<std::uint8_t>(alpha)));
    }

    if (selected)
    {
        sf::RectangleShape outline(bounds.size);
        outline.setPosition(bounds.position);
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(4.f);
        outline.setOutlineColor(sf::Color(255, 228, 108));
        window.draw(outline);
    }
}

void RenderSystem::DrawCard(sf::RenderWindow& window, const NumberCard& card, sf::Vector2f position, bool selected, float alpha) const
{
    sf::RectangleShape shadow({Constants::kCardWidth, Constants::kCardHeight});
    shadow.setPosition(position + sf::Vector2f(2.f, 3.f));
    shadow.setFillColor(sf::Color(76, 48, 54, static_cast<std::uint8_t>(alpha * 0.12f)));
    window.draw(shadow);

    const std::string texturePath = AssetPath::CardFile(card.color, card.value);
    if (resources_.GetTexture(texturePath))
    {
        DrawTexturedRect(window,
                         texturePath,
                         {position, {Constants::kCardWidth, Constants::kCardHeight}},
                         sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha)));
        if (selected)
        {
            sf::RectangleShape outline({Constants::kCardWidth, Constants::kCardHeight});
            outline.setPosition(position);
            outline.setFillColor(sf::Color::Transparent);
            outline.setOutlineThickness(4.f);
            outline.setOutlineColor(sf::Color(255, 228, 108));
            window.draw(outline);
        }
        return;
    }

    sf::Color fill = ToSfColor(card.color);
    fill.a = static_cast<std::uint8_t>(alpha);
    sf::RectangleShape cardShape({Constants::kCardWidth, Constants::kCardHeight});
    cardShape.setPosition(position);
    cardShape.setFillColor(fill);
    cardShape.setOutlineThickness(selected ? 4.f : 2.f);
    cardShape.setOutlineColor(selected ? sf::Color(255, 228, 108) : sf::Color(238, 235, 222));
    window.draw(cardShape);

    sf::CircleShape head(18.f);
    head.setPosition(position + sf::Vector2f(17.f, 22.f));
    head.setFillColor(sf::Color(255, 245, 225, static_cast<std::uint8_t>(alpha)));
    window.draw(head);

    DrawNumber(window, card.value, position + sf::Vector2f(25.f, 62.f), 0.75f, sf::Color(33, 36, 39, static_cast<std::uint8_t>(alpha)));
}

void RenderSystem::DrawCardBack(sf::RenderWindow& window, sf::Vector2f position) const
{
    if (resources_.GetTexture(AssetPath::kCardBack))
    {
        DrawTexturedRect(window, AssetPath::kCardBack, {position, {Constants::kCardWidth, Constants::kCardHeight}});
        return;
    }

    sf::RectangleShape cardShape({Constants::kCardWidth, Constants::kCardHeight});
    cardShape.setPosition(position);
    cardShape.setFillColor(sf::Color(76, 90, 114));
    cardShape.setOutlineThickness(2.f);
    cardShape.setOutlineColor(sf::Color(226, 232, 222));
    window.draw(cardShape);

    sf::RectangleShape stripe({Constants::kCardWidth - 18.f, Constants::kCardHeight - 18.f});
    stripe.setPosition(position + sf::Vector2f(9.f, 9.f));
    stripe.setFillColor(sf::Color(96, 115, 144));
    window.draw(stripe);
}

void RenderSystem::DrawFunctionCard(sf::RenderWindow& window, const FunctionCard& card, sf::FloatRect bounds, bool selected, float alpha) const
{
    if (resources_.GetTexture(card.texturePath))
    {
        DrawTexturedRect(window,
                         card.texturePath,
                         bounds,
                         sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha)));
    }
    else
    {
        sf::RectangleShape cardShape(bounds.size);
        cardShape.setPosition(bounds.position);
        cardShape.setFillColor(sf::Color(220, 148, 178, static_cast<std::uint8_t>(alpha)));
        window.draw(cardShape);
    }

    sf::RectangleShape typeOutline(bounds.size);
    typeOutline.setPosition(bounds.position);
    typeOutline.setFillColor(sf::Color::Transparent);
    typeOutline.setOutlineThickness(2.f);
    typeOutline.setOutlineColor(sf::Color(214, 116, 146, static_cast<std::uint8_t>(alpha * 0.82f)));
    window.draw(typeOutline);

    if (selected)
    {
        sf::RectangleShape outline(bounds.size);
        outline.setPosition(bounds.position);
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(4.f);
        outline.setOutlineColor(sf::Color(255, 228, 108));
        window.draw(outline);
    }
}

void RenderSystem::DrawFunctionCard(sf::RenderWindow& window, const FunctionCard& card, sf::Vector2f position, bool selected, float alpha) const
{
    sf::RectangleShape shadow({Constants::kFunctionCardWidth, Constants::kFunctionCardHeight});
    shadow.setPosition(position + sf::Vector2f(2.f, 3.f));
    shadow.setFillColor(sf::Color(76, 48, 54, static_cast<std::uint8_t>(alpha * 0.12f)));
    window.draw(shadow);

    if (resources_.GetTexture(card.texturePath))
    {
        DrawTexturedRect(window,
                         card.texturePath,
                         {position, {Constants::kFunctionCardWidth, Constants::kFunctionCardHeight}},
                         sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha)));
    }
    else
    {
        sf::RectangleShape cardShape({Constants::kFunctionCardWidth, Constants::kFunctionCardHeight});
        cardShape.setPosition(position);
        cardShape.setFillColor(sf::Color(220, 148, 178, static_cast<std::uint8_t>(alpha)));
        window.draw(cardShape);
    }

    if (selected)
    {
        sf::RectangleShape outline({Constants::kFunctionCardWidth, Constants::kFunctionCardHeight});
        outline.setPosition(position);
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(4.f);
        outline.setOutlineColor(sf::Color(255, 228, 108));
        window.draw(outline);
    }
}

void RenderSystem::DrawFunctionCardBack(sf::RenderWindow& window, sf::Vector2f position, float alpha) const
{
    if (resources_.GetTexture(AssetPath::kFunctionCardBack))
    {
        DrawTexturedRect(window,
                         AssetPath::kFunctionCardBack,
                         {position, {Constants::kFunctionCardWidth, Constants::kFunctionCardHeight}},
                         sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha)));
        return;
    }

    sf::RectangleShape cardShape({Constants::kFunctionCardWidth, Constants::kFunctionCardHeight});
    cardShape.setPosition(position);
    cardShape.setFillColor(sf::Color(153, 84, 118, static_cast<std::uint8_t>(alpha)));
    cardShape.setOutlineThickness(2.f);
    cardShape.setOutlineColor(sf::Color(255, 239, 221, static_cast<std::uint8_t>(alpha)));
    window.draw(cardShape);
}

void RenderSystem::DrawFunctionCardInspector(sf::RenderWindow& window,
                                             const std::vector<FunctionCard>& playerHand,
                                             int selectedFunctionCardIndex,
                                             const std::string& functionModeMessage,
                                             std::optional<sf::Vector2f> mousePosition) const
{
    const bool hasSelection = selectedFunctionCardIndex >= 0 && selectedFunctionCardIndex < static_cast<int>(playerHand.size());
    const FunctionCard* selectedCard = hasSelection ? &playerHand[selectedFunctionCardIndex] : nullptr;

    sf::RectangleShape panel({Constants::kFunctionInspectorW, Constants::kFunctionInspectorH});
    panel.setPosition({Constants::kFunctionInspectorX, Constants::kFunctionInspectorY});
    panel.setFillColor(sf::Color(255, 251, 242, 218));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(hasSelection ? sf::Color(216, 126, 148, 230) : sf::Color(208, 170, 150, 180));
    window.draw(panel);

    if (selectedCard)
    {
        DrawText(window, selectedCard->name, {Constants::kFunctionInspectorX + 24.f, Constants::kFunctionInspectorY + 18.f}, 25, sf::Color(130, 70, 96));
        DrawTextWrapped(window,
                        selectedCard->description,
                        {Constants::kFunctionInspectorX + 24.f, Constants::kFunctionInspectorY + 58.f},
                        17,
                        sf::Color(104, 78, 82),
                        Constants::kFunctionInspectorW - 48.f,
                        24.f);

        std::string timing = "时机：立即";
        if (selectedCard->timing == FunctionEffectTiming::RequiresTarget)
            timing = "时机：选择目标";
        else if (selectedCard->timing == FunctionEffectTiming::Reaction)
            timing = "时机：响应";
        DrawText(window, timing, {Constants::kFunctionInspectorX + 24.f, Constants::kFunctionInspectorY + 134.f}, 18, sf::Color(104, 78, 82));
    }
    else
    {
        DrawText(window, "选择功能牌", {Constants::kFunctionInspectorX + 24.f, Constants::kFunctionInspectorY + 22.f}, 25, sf::Color(130, 70, 96));
        DrawTextWrapped(window,
                        functionModeMessage,
                        {Constants::kFunctionInspectorX + 24.f, Constants::kFunctionInspectorY + 66.f},
                        17,
                        sf::Color(104, 78, 82),
                        Constants::kFunctionInspectorW - 48.f,
                        24.f);
    }

    auto hovered = [&](sf::FloatRect bounds) {
        return mousePosition && bounds.contains(*mousePosition);
    };
    const sf::FloatRect confirmBounds({Constants::kFunctionConfirmX, Constants::kFunctionConfirmY},
                                      {Constants::kFunctionActionW, Constants::kFunctionActionH});
    const sf::FloatRect cancelBounds({Constants::kFunctionCancelX, Constants::kFunctionCancelY},
                                     {Constants::kFunctionActionW, Constants::kFunctionActionH});

    DrawControlButton(window, confirmBounds, "确认使用", hovered(confirmBounds), hasSelection);
    DrawControlButton(window, cancelBounds, "取消", hovered(cancelBounds), false);
}

void RenderSystem::DrawFunctionCardPreview(sf::RenderWindow& window, const FunctionCard& card) const
{
    sf::RectangleShape veil({static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y)});
    veil.setPosition({0.f, 0.f});
    veil.setFillColor(sf::Color(46, 34, 42, 150));
    window.draw(veil);

    const sf::FloatRect modalBounds({246.f, 82.f}, {686.f, 438.f});
    sf::RectangleShape modalShadow(modalBounds.size);
    modalShadow.setPosition(modalBounds.position + sf::Vector2f(8.f, 10.f));
    modalShadow.setFillColor(sf::Color(34, 24, 32, 92));
    window.draw(modalShadow);

    sf::RectangleShape modalPanel(modalBounds.size);
    modalPanel.setPosition(modalBounds.position);
    modalPanel.setFillColor(sf::Color(255, 250, 240, 238));
    modalPanel.setOutlineThickness(4.f);
    modalPanel.setOutlineColor(sf::Color(216, 126, 148, 235));
    window.draw(modalPanel);

    const sf::FloatRect cardBounds({300.f, 130.f}, {226.f, 322.f});
    sf::RectangleShape cardShadow(cardBounds.size);
    cardShadow.setPosition(cardBounds.position + sf::Vector2f(5.f, 7.f));
    cardShadow.setFillColor(sf::Color(34, 24, 32, 90));
    window.draw(cardShadow);

    if (resources_.GetTexture(card.texturePath))
        DrawTexturedRect(window, card.texturePath, cardBounds);
    else
    {
        sf::RectangleShape cardShape(cardBounds.size);
        cardShape.setPosition(cardBounds.position);
        cardShape.setFillColor(sf::Color(220, 148, 178));
        cardShape.setOutlineThickness(3.f);
        cardShape.setOutlineColor(sf::Color(255, 239, 221));
        window.draw(cardShape);
    }

    sf::RectangleShape cardFrame(cardBounds.size);
    cardFrame.setPosition(cardBounds.position);
    cardFrame.setFillColor(sf::Color::Transparent);
    cardFrame.setOutlineThickness(5.f);
    cardFrame.setOutlineColor(sf::Color(255, 231, 146, 240));
    window.draw(cardFrame);

    const sf::FloatRect infoBounds({572.f, 150.f}, {300.f, 250.f});
    sf::RectangleShape infoShadow(infoBounds.size);
    infoShadow.setPosition(infoBounds.position + sf::Vector2f(5.f, 7.f));
    infoShadow.setFillColor(sf::Color(34, 24, 32, 90));
    window.draw(infoShadow);

    sf::RectangleShape infoPanel(infoBounds.size);
    infoPanel.setPosition(infoBounds.position);
    infoPanel.setFillColor(sf::Color(255, 250, 240, 236));
    infoPanel.setOutlineThickness(3.f);
    infoPanel.setOutlineColor(sf::Color(216, 126, 148, 230));
    window.draw(infoPanel);

    DrawText(window, card.name, infoBounds.position + sf::Vector2f(24.f, 22.f), 30, sf::Color(130, 70, 96));
    DrawTextWrapped(window,
                    card.description,
                    infoBounds.position + sf::Vector2f(24.f, 76.f),
                    19,
                    sf::Color(104, 78, 82),
                    infoBounds.size.x - 48.f,
                    28.f);

    std::string timing = "时机：立即";
    if (card.timing == FunctionEffectTiming::RequiresTarget)
        timing = "时机：选择目标";
    else if (card.timing == FunctionEffectTiming::Reaction)
        timing = "时机：响应";
    DrawText(window, timing, infoBounds.position + sf::Vector2f(24.f, 190.f), 19, sf::Color(104, 78, 82));
}

void RenderSystem::DrawSabotageInspectOverlay(sf::RenderWindow& window, const RenderParams& params) const
{
    if (!params.sabotageInspectedFunc || !params.sabotageInspectedNum
        || !params.playerFunctionHand || !params.aiFunctionHand || !params.player || !params.aiPlayer)
        return;

    const std::vector<FunctionCard>& targetFunctionHand =
        params.sabotageTarget == TurnOwner::Player ? *params.playerFunctionHand : *params.aiFunctionHand;
    const Player& targetPlayer = params.sabotageTarget == TurnOwner::Player ? *params.player : *params.aiPlayer;

    const int funcCount = static_cast<int>(params.sabotageInspectedFunc->size());
    const int numCount = static_cast<int>(params.sabotageInspectedNum->size());
    const int total = funcCount + numCount;
    const int candidateTotal = static_cast<int>(targetFunctionHand.size() + targetPlayer.hand.size());
    if ((!params.sabotageChoosingInspect && total <= 0) || (params.sabotageChoosingInspect && candidateTotal <= 0))
        return;

    sf::RectangleShape veil({static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y)});
    veil.setPosition({0.f, 0.f});
    veil.setFillColor(sf::Color(46, 34, 42, 86));
    window.draw(veil);

    const sf::FloatRect panelBounds(
        {Constants::kSabotagePanelX, Constants::kSabotagePanelY},
        {Constants::kSabotagePanelW, Constants::kSabotagePanelH});
    sf::RectangleShape panelShadow(panelBounds.size);
    panelShadow.setPosition(panelBounds.position + sf::Vector2f(6.f, 8.f));
    panelShadow.setFillColor(sf::Color(34, 24, 32, 92));
    window.draw(panelShadow);

    sf::RectangleShape panel(panelBounds.size);
    panel.setPosition(panelBounds.position);
    panel.setFillColor(sf::Color(255, 250, 240, 238));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(sf::Color(216, 126, 148, 235));
    window.draw(panel);

    DrawText(window, "过河拆喵", panelBounds.position + sf::Vector2f(30.f, 22.f), 28, sf::Color(130, 70, 96));
    DrawText(window,
             params.sabotageChoosingInspect ? "选择要查看的 3 张手牌" : "选择其中一张手牌丢弃",
             panelBounds.position + sf::Vector2f(30.f, 60.f),
             19,
             sf::Color(104, 78, 82));

    auto hovered = [&](sf::FloatRect bounds) {
        return params.mousePosition && bounds.contains(*params.mousePosition);
    };

    if (params.sabotageChoosingInspect)
    {
        const int candidateFuncCount = static_cast<int>(targetFunctionHand.size());
        const float gap = candidateTotal > 1
            ? std::min(Constants::kSabotageCardGap, (Constants::kSabotagePanelW - Constants::kSabotageCardW) / static_cast<float>(candidateTotal - 1))
            : Constants::kSabotageCardGap;
        const float totalWidth = Constants::kSabotageCardW + std::max(0, candidateTotal - 1) * gap;
        const float startX = Constants::kSabotagePanelX + (Constants::kSabotagePanelW - totalWidth) / 2.f;

        auto isSelected = [&](int handIndex, bool isFunctionCard) {
            const std::vector<int>& selected = isFunctionCard ? *params.sabotageInspectedFunc : *params.sabotageInspectedNum;
            return std::find(selected.begin(), selected.end(), handIndex) != selected.end();
        };

        for (int visualIndex = 0; visualIndex < candidateTotal; ++visualIndex)
        {
            sf::FloatRect bounds(
                {startX + visualIndex * gap, Constants::kSabotageCardY},
                {Constants::kSabotageCardW, Constants::kSabotageCardH});
            const bool isFunctionCard = visualIndex < candidateFuncCount;
            const int handIndex = isFunctionCard ? visualIndex : visualIndex - candidateFuncCount;
            const bool selected = isSelected(handIndex, isFunctionCard);
            const bool isHovered = hovered(bounds);
            if (isHovered || selected)
                bounds.position.y -= selected ? 10.f : 6.f;

            if (isFunctionCard)
                DrawTexturedRect(window, AssetPath::kFunctionCardBack, bounds, sf::Color(255, 255, 255, 238));
            else
                DrawTexturedRect(window, AssetPath::kCardBack, bounds, sf::Color(255, 255, 255, 238));

            if (isHovered || selected)
            {
                sf::RectangleShape outline(bounds.size);
                outline.setPosition(bounds.position);
                outline.setFillColor(sf::Color::Transparent);
                outline.setOutlineThickness(selected ? 5.f : 3.f);
                outline.setOutlineColor(selected ? sf::Color(255, 228, 108, 245) : sf::Color(255, 245, 180, 210));
                window.draw(outline);
            }
        }
        return;
    }

    const float totalWidth = total * Constants::kSabotageCardW + (total - 1) * Constants::kSabotageCardGap;
    const float startX = Constants::kSabotagePanelX + (Constants::kSabotagePanelW - totalWidth) / 2.f;

    for (int visualIndex = 0; visualIndex < total; ++visualIndex)
    {
        sf::FloatRect bounds(
            {startX + visualIndex * (Constants::kSabotageCardW + Constants::kSabotageCardGap), Constants::kSabotageCardY},
            {Constants::kSabotageCardW, Constants::kSabotageCardH});
        const bool isHovered = hovered(bounds);
        if (isHovered)
            bounds.position.y -= 8.f;

        if (visualIndex < funcCount)
        {
            const int handIndex = (*params.sabotageInspectedFunc)[visualIndex];
            if (handIndex >= 0 && handIndex < static_cast<int>(targetFunctionHand.size()))
                DrawFunctionCard(window, targetFunctionHand[handIndex], bounds, isHovered);
        }
        else
        {
            const int handIndex = (*params.sabotageInspectedNum)[visualIndex - funcCount];
            if (handIndex >= 0 && handIndex < static_cast<int>(targetPlayer.hand.size()))
                DrawCard(window, targetPlayer.hand[handIndex], bounds, isHovered);
        }
    }
}

void RenderSystem::DrawDrawButton(sf::RenderWindow& window, int deckCount, bool enabled) const
{
    sf::RectangleShape button({Constants::kDrawButtonW, Constants::kDrawButtonH});
    button.setPosition({Constants::kDrawButtonX, Constants::kDrawButtonY});
    button.setFillColor(enabled ? sf::Color(215, 178, 85) : sf::Color(91, 91, 91));
    button.setOutlineThickness(3.f);
    button.setOutlineColor(sf::Color(238, 235, 222));
    window.draw(button);

    sf::RectangleShape deckIcon({34.f, 46.f});
    deckIcon.setPosition({Constants::kDrawButtonX + 18.f, Constants::kDrawButtonY + 12.f});
    deckIcon.setFillColor(sf::Color(70, 84, 111));
    deckIcon.setOutlineThickness(2.f);
    deckIcon.setOutlineColor(sf::Color(238, 235, 222));
    window.draw(deckIcon);

    DrawNumber(window, deckCount, {Constants::kDrawButtonX + 68.f, Constants::kDrawButtonY + 22.f}, 0.78f, sf::Color(35, 38, 40));
}

void RenderSystem::DrawCardAnimations(sf::RenderWindow& window, const std::vector<CardFlightAnimation>& cardAnimations) const
{
    for (const CardFlightAnimation& animation : cardAnimations)
    {
        const float t = std::clamp(animation.progress, 0.f, 1.f);
        const float eased = 1.f - (1.f - t) * (1.f - t);
        const sf::Vector2f position = animation.from + (animation.to - animation.from) * eased;
        const float lift = 18.f * std::sin(t * 3.1415926f);
        if (animation.faceUp)
            DrawCard(window, animation.card, position - sf::Vector2f(0.f, lift), false, 235.f);
        else
            DrawCardBack(window, position - sf::Vector2f(0.f, lift));
    }
}

std::string RenderSystem::CardTexture(const NumberCard& card) const
{
    return AssetPath::CardFile(card.color, card.value);
}

std::string RenderSystem::PlacementTexture(const NumberCard& card, const Cup& cup) const
{
    return AssetPath::PlacementFile(cup.color, card.color);
}

std::string RenderSystem::CatTexture(const NumberCard& card) const
{
    return AssetPath::CatFile(card.color);
}

std::string RenderSystem::CardAssetColor(CardColor color) const
{
    return AssetPath::CardColorAssetDir(color);
}

std::string RenderSystem::PlacementAssetColor(CardColor color) const
{
    return AssetPath::PlacementColorAssetDir(color);
}

sf::FloatRect RenderSystem::CardBounds(int index, float y) const
{
    return {{Constants::kHandStartX + index * Constants::kHandGap, y}, {Constants::kCardWidth, Constants::kCardHeight}};
}
