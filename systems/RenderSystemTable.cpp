#include "systems/RenderSystem.h"
#include "core/AssetPath.h"
#include "core/Constants.h"
#include "gameplay/Card.h"

#include <algorithm>

void RenderSystem::DrawTable(sf::RenderWindow& window, const RenderParams& params, bool drawStatusText) const
{
    if (resources_.GetTexture(*params.backgroundTexture))
        DrawBackground(window, *params.backgroundTexture);
    else
    {
        sf::RectangleShape background({static_cast<float>(Constants::kWindowWidth), static_cast<float>(Constants::kWindowHeight)});
        background.setFillColor(sf::Color(241, 221, 194));
        window.draw(background);
    }

    const sf::Vector2u windowSize = window.getSize();

    sf::RectangleShape glow({static_cast<float>(windowSize.x), 138.f});
    glow.setPosition({0.f, 0.f});
    glow.setFillColor(sf::Color(248, 239, 213, 118));
    window.draw(glow);

    sf::RectangleShape topZone({static_cast<float>(windowSize.x), 126.f});
    topZone.setPosition({0.f, 0.f});
    topZone.setFillColor(params.currentTurn == TurnOwner::AI ? sf::Color(204, 190, 224, 86) : sf::Color(242, 232, 212, 70));
    window.draw(topZone);

    sf::RectangleShape table({Constants::kTileSize * Constants::kGridColumns + 36.f,
                              Constants::kTileSize * Constants::kGridColumns + 36.f});
    table.setPosition({Constants::kBoardStartX - 18.f, Constants::kBoardStartY - 18.f});
    table.setFillColor(sf::Color(238, 195, 163, 78));
    table.setOutlineThickness(6.f);
    table.setOutlineColor(sf::Color(236, 213, 184, 190));
    window.draw(table);

    sf::RectangleShape bottomZone({static_cast<float>(windowSize.x), 156.f});
    bottomZone.setPosition({0.f, 630.f});
    bottomZone.setFillColor(params.currentTurn == TurnOwner::Player ? sf::Color(226, 154, 144, 92) : sf::Color(242, 232, 212, 68));
    window.draw(bottomZone);

    const sf::Color settledColor = params.roundState == RoundState::Settled ? sf::Color(245, 199, 76) : sf::Color(226, 232, 222);
    DrawNumberSprites(window, params.aiScore, {64.f, 86.f}, 0.36f, settledColor, -6.f);
    DrawNumberSprites(window, params.playerScore, {996.f, 654.f}, 0.36f, settledColor, -6.f);
    if (drawStatusText)
        DrawText(window, StatusText(params.currentTurn, params.roundState, params.playerScore, params.aiScore), {378.f, 118.f}, 24, sf::Color(108, 82, 82));
    DrawText(window, "AI", {68.f, 62.f}, 22, sf::Color(108, 82, 82));
    DrawText(window, "我", {1000.f, 628.f}, 22, sf::Color(108, 82, 82));
    DrawText(window, "胜场 " + std::to_string(params.aiRoundsWon), {112.f, 62.f}, 20, sf::Color(108, 82, 82));
    DrawText(window, "胜场 " + std::to_string(params.playerRoundsWon), {1044.f, 628.f}, 20, sf::Color(108, 82, 82));
    const sf::Vector2f deckLabelPosition = {Constants::kBoardStartX + Constants::kTileSize + 45.f,
                                            Constants::kBoardStartY + Constants::kTileSize + 48.f};
    DrawText(window, "牌堆", deckLabelPosition, 18, sf::Color(108, 82, 82));
    DrawNumberSprites(window, params.deckCount, deckLabelPosition + sf::Vector2f(50.f, -10.f), 0.22f, sf::Color(108, 82, 82), -5.f);
}

void RenderSystem::DrawCups(sf::RenderWindow& window,
                            const std::vector<Cup>& cups,
                            int deckCount,
                            bool draggingCard,
                            std::optional<sf::Vector2f> mousePosition,
                            bool drawDeckSlot) const
{
    for (int index = 0; index < static_cast<int>(cups.size()); ++index)
        DrawCup(window, cups[index], index, deckCount, draggingCard, mousePosition, drawDeckSlot);
}

void RenderSystem::DrawCup(sf::RenderWindow& window,
                           const Cup& cup,
                           int index,
                           int deckCount,
                           bool draggingCard,
                           std::optional<sf::Vector2f> mousePosition,
                           bool drawDeckSlot) const
{
    const sf::FloatRect bounds = CupBounds(index);
    const sf::Vector2f tilePosition = bounds.position;
    const bool hovered = mousePosition && bounds.contains(*mousePosition);
    const bool dropTarget = draggingCard && hovered && !cup.occupied;

    DrawTexturedRect(window, TileTexture(cup, index), bounds, hovered ? sf::Color(255, 255, 255, 245) : sf::Color(255, 255, 255, 210));

    if (index == Constants::kDeckSlotIndex)
    {
        if (drawDeckSlot)
            DrawDeckSlot(window, bounds, deckCount, hovered);
        return;
    }

    const sf::FloatRect cupBounds(
        tilePosition + sf::Vector2f((Constants::kTileSize - Constants::kCupWidth) / 2.f, 42.f),
        {Constants::kCupWidth, Constants::kCupHeight});
    const std::string placementTexture = cup.placedCard ? PlacementTexture(*cup.placedCard, cup) : "";
    const bool hasPlacementArt = !placementTexture.empty() && resources_.GetTexture(placementTexture);
    const bool shrinkAffected = cup.forcedCardValue.has_value();

    if (hasPlacementArt)
    {
        const sf::FloatRect placementBounds(
            tilePosition + sf::Vector2f(8.f, 0.f),
            {Constants::kTileSize - 16.f, Constants::kTileSize - 4.f});
        const sf::FloatRect drawnPlacementBounds = shrinkAffected
            ? sf::FloatRect(placementBounds.position + sf::Vector2f(4.f, 4.f), placementBounds.size * 0.94f)
            : placementBounds;
        DrawTexturedFit(window,
                        placementTexture,
                        drawnPlacementBounds);
    }
    else if (resources_.GetTexture(CupTexture(cup.color)))
    {
        DrawTexturedRect(window, CupTexture(cup.color), cupBounds);
    }
    else
    {
        sf::RectangleShape body({Constants::kCupWidth, Constants::kCupHeight});
        body.setPosition(cupBounds.position);
        body.setFillColor(ToSfColor(cup.color));
        window.draw(body);
    }

    sf::RectangleShape activeRing({Constants::kCupWidth + 18.f, 8.f});
    activeRing.setPosition(cupBounds.position + sf::Vector2f(-9.f, Constants::kCupHeight - 10.f));
    sf::Color ringColor = sf::Color(255, 255, 255, 95);
    if (cup.owner == TurnOwner::Player)
        ringColor = sf::Color(238, 108, 108, 145);
    else if (cup.owner == TurnOwner::AI)
        ringColor = sf::Color(95, 132, 198, 145);
    else if (dropTarget)
        ringColor = sf::Color(255, 220, 92, 210);
    activeRing.setFillColor(ringColor);
    window.draw(activeRing);

    if (dropTarget)
    {
        sf::RectangleShape highlight(bounds.size);
        highlight.setPosition(bounds.position);
        highlight.setFillColor(sf::Color(255, 225, 92, 54));
        highlight.setOutlineThickness(4.f);
        highlight.setOutlineColor(sf::Color(255, 229, 105, 220));
        window.draw(highlight);
    }

    if (cup.placedCard)
    {
        if (!hasPlacementArt)
        {
            const std::string catTexture = CatTexture(*cup.placedCard);
            if (resources_.GetTexture(catTexture))
            {
                const sf::FloatRect catBounds(
                    cupBounds.position + (shrinkAffected ? sf::Vector2f(24.f, -24.f) : sf::Vector2f(22.f, -28.f)),
                    shrinkAffected ? sf::Vector2f(76.f, 76.f) : sf::Vector2f(82.f, 82.f));
                DrawTexturedFit(window, catTexture, catBounds);
            }
            else
            {
                sf::CircleShape catHead(34.f);
                catHead.setPosition(cupBounds.position + sf::Vector2f(28.f, -22.f));
                catHead.setFillColor(sf::Color(255, 244, 230, 245));
                window.draw(catHead);
            }

            DrawNumber(window, cup.placedCard->value, cupBounds.position + sf::Vector2f(48.f, 50.f), 0.8f, sf::Color(116, 83, 72));
        }
        DrawNumberSprites(window, cup.score, cupBounds.position + sf::Vector2f(86.f, 61.f), 0.19f, sf::Color(255, 255, 255), -6.f);
        DrawOwnerBadge(window, *cup.owner, cupBounds.position + sf::Vector2f(-10.f, 66.f), 34.f);
        if (shrinkAffected)
            DrawShrinkEffect(window, cupBounds, true);
    }
    else
    {
        DrawColorBadge(window, cup.color, tilePosition + sf::Vector2f(58.f, 58.f), 34.f);
    }
}

void RenderSystem::DrawShrinkEffect(sf::RenderWindow& window, sf::FloatRect cupBounds, bool hasPlacedCard) const
{
    sf::CircleShape aura(46.f);
    aura.setPosition(cupBounds.position + sf::Vector2f(34.f, -8.f));
    aura.setScale({1.18f, 0.76f});
    aura.setFillColor(sf::Color(156, 104, 214, hasPlacedCard ? 36 : 48));
    window.draw(aura);

    const std::array<sf::Vector2f, 5> sparkles = {{
        {cupBounds.position.x + 88.f, cupBounds.position.y - 4.f},
        {cupBounds.position.x + 106.f, cupBounds.position.y + 18.f},
        {cupBounds.position.x + 96.f, cupBounds.position.y + 42.f},
        {cupBounds.position.x + 70.f, cupBounds.position.y + 8.f},
        {cupBounds.position.x + 116.f, cupBounds.position.y + 48.f},
    }};
    const std::array<float, 5> sizes = {{4.f, 3.f, 5.f, 2.8f, 3.5f}};
    for (std::size_t i = 0; i < sparkles.size(); ++i)
    {
        sf::CircleShape sparkle(sizes[i]);
        sparkle.setPosition(sparkles[i]);
        sparkle.setFillColor(sf::Color(180, 126, 226, 118));
        window.draw(sparkle);
    }

    const sf::Vector2f badgePosition = cupBounds.position + sf::Vector2f(90.f, -8.f);
    sf::CircleShape badge(16.f);
    badge.setPosition(badgePosition);
    badge.setFillColor(sf::Color(167, 106, 216, 220));
    badge.setOutlineThickness(2.f);
    badge.setOutlineColor(sf::Color(248, 233, 255, 235));
    window.draw(badge);
    DrawNumberSprites(window, 1, badgePosition + sf::Vector2f(6.f, 0.f), 0.18f, sf::Color(255, 255, 255), -6.f);
}

void RenderSystem::DrawDeckSlot(sf::RenderWindow& window, sf::FloatRect bounds, int deckCount, bool hovered) const
{
    sf::RectangleShape lace({bounds.size.x * 0.72f, bounds.size.y * 0.72f});
    lace.setPosition(bounds.position + sf::Vector2f(bounds.size.x * 0.14f, bounds.size.y * 0.14f));
    lace.setFillColor(hovered ? sf::Color(255, 250, 237, 225) : sf::Color(255, 250, 237, 180));
    lace.setOutlineThickness(3.f);
    lace.setOutlineColor(hovered ? sf::Color(255, 224, 106, 230) : sf::Color(224, 204, 184, 180));
    window.draw(lace);

    sf::RectangleShape pile({72.f, 92.f});
    pile.setPosition(bounds.position + sf::Vector2f(44.f, 34.f));
    pile.setFillColor(sf::Color(91, 119, 137));
    pile.setOutlineThickness(4.f);
    pile.setOutlineColor(sf::Color(246, 238, 220));
    if (resources_.GetTexture(AssetPath::kCardBack))
        DrawTexturedFit(window, AssetPath::kCardBack, {{bounds.position.x + 44.f, bounds.position.y + 34.f}, {72.f, 92.f}});
    else
    {
        window.draw(pile);

        sf::CircleShape paw(13.f);
        paw.setPosition(bounds.position + sf::Vector2f(68.f, 62.f));
        paw.setFillColor(sf::Color(230, 236, 232, 210));
        window.draw(paw);
    }

    DrawNumberSprites(window, deckCount, bounds.position + sf::Vector2f(91.f, 91.f), 0.22f, sf::Color(116, 83, 72), -5.f);
}

void RenderSystem::DrawBackground(sf::RenderWindow& window, const std::string& relativePath) const
{
    const sf::Texture* texture = resources_.GetTexture(relativePath);
    if (!texture)
        return;

    sf::Sprite sprite(*texture);
    const sf::Vector2u size = texture->getSize();
    unsigned int sourceY = 0;
    unsigned int sourceHeight = size.y;
    if (relativePath == "images/ui/home/background.jpg")
    {
        sourceY = 69;
        sourceHeight = 648;
    }
    else if (relativePath == "images/ui/shop/background.jpg")
    {
        sourceY = 64;
        sourceHeight = 658;
    }
    else if (relativePath.rfind("images/backgrounds/", 0) == 0)
    {
        sourceY = 61;
        sourceHeight = 664;
    }

    sprite.setTextureRect(sf::IntRect({0, static_cast<int>(sourceY)}, {static_cast<int>(size.x), static_cast<int>(sourceHeight)}));
    const sf::Vector2u windowSize = window.getSize();
    sprite.setPosition({0.f, 0.f});
    sprite.setScale({windowSize.x / static_cast<float>(size.x), windowSize.y / static_cast<float>(sourceHeight)});
    window.draw(sprite);
}

void RenderSystem::DrawCroppedFit(sf::RenderWindow& window,
                                  const std::string& relativePath,
                                  sf::FloatRect bounds,
                                  unsigned int sourceY,
                                  unsigned int sourceHeight,
                                  sf::Color tint) const
{
    const sf::Texture* texture = resources_.GetTexture(relativePath);
    if (!texture)
        return;

    const sf::Vector2u size = texture->getSize();
    sourceY = std::min(sourceY, size.y);
    sourceHeight = std::min(sourceHeight, size.y - sourceY);
    if (sourceHeight == 0)
        return;

    sf::Sprite sprite(*texture);
    sprite.setTextureRect(sf::IntRect({0, static_cast<int>(sourceY)}, {static_cast<int>(size.x), static_cast<int>(sourceHeight)}));
    const float scale = std::min(bounds.size.x / static_cast<float>(size.x), bounds.size.y / static_cast<float>(sourceHeight));
    const sf::Vector2f drawnSize(size.x * scale, sourceHeight * scale);
    sprite.setPosition(bounds.position + (bounds.size - drawnSize) / 2.f);
    sprite.setScale({scale, scale});
    sprite.setColor(tint);
    window.draw(sprite);
}

void RenderSystem::DrawTexturedRect(sf::RenderWindow& window, const std::string& relativePath, sf::FloatRect bounds, sf::Color tint) const
{
    const sf::Texture* texture = resources_.GetTexture(relativePath);
    if (!texture)
        return;

    sf::Sprite sprite(*texture);
    const sf::Vector2u size = texture->getSize();
    sprite.setPosition(bounds.position);
    sprite.setScale({bounds.size.x / static_cast<float>(size.x), bounds.size.y / static_cast<float>(size.y)});
    sprite.setColor(tint);
    window.draw(sprite);
}

void RenderSystem::DrawTexturedFit(sf::RenderWindow& window, const std::string& relativePath, sf::FloatRect bounds, sf::Color tint) const
{
    const sf::Texture* texture = resources_.GetTexture(relativePath);
    if (!texture)
        return;

    sf::Sprite sprite(*texture);
    const sf::Vector2u size = texture->getSize();
    const float scale = std::min(bounds.size.x / static_cast<float>(size.x), bounds.size.y / static_cast<float>(size.y));
    const sf::Vector2f drawnSize(size.x * scale, size.y * scale);
    sprite.setPosition(bounds.position + (bounds.size - drawnSize) / 2.f);
    sprite.setScale({scale, scale});
    sprite.setColor(tint);
    window.draw(sprite);
}

std::string RenderSystem::CupTexture(CardColor color) const
{
    return AssetPath::CupFile(color);
}

std::string RenderSystem::TileTexture(const Cup& cup, int index) const
{
    if (index == 4)
        return "images/cups/tile_white.png";

    return AssetPath::CupTileFile(cup.owner == TurnOwner::AI, cup.owner == TurnOwner::Player);
}

sf::FloatRect RenderSystem::CupBounds(int index) const
{
    const int row = index / Constants::kGridColumns;
    const int col = index % Constants::kGridColumns;
    return {{Constants::kBoardStartX + col * Constants::kTileSize, Constants::kBoardStartY + row * Constants::kTileSize},
            {Constants::kTileSize, Constants::kTileSize}};
}
