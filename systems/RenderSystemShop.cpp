#include "systems/RenderSystem.h"
#include "core/Constants.h"

#include <algorithm>

namespace
{
std::string AssetLabel(const std::string& relativePath)
{
    const std::size_t slash = relativePath.find_last_of("/\\");
    const std::string fileName = slash == std::string::npos ? relativePath : relativePath.substr(slash + 1);
    const std::size_t dot = fileName.find_last_of('.');
    return dot == std::string::npos ? fileName : fileName.substr(0, dot);
}
}

void RenderSystem::DrawShop(sf::RenderWindow& window,
                            const std::vector<std::string>& characterSkins,
                            const std::vector<std::string>& backgroundSkins,
                            int previewCharacterIndex,
                            int selectedCharacterIndex,
                            int previewBackgroundIndex,
                            int selectedBackgroundIndex,
                            std::optional<sf::Vector2f> mousePosition) const
{
    DrawBackground(window, "images/ui/shop/background.jpg");

    const sf::FloatRect exitBounds({Constants::kShopExitX, Constants::kShopExitY}, {Constants::kShopExitW, Constants::kShopExitH});
    const bool exitHovered = mousePosition && exitBounds.contains(*mousePosition);
    if (exitHovered)
    {
        sf::RectangleShape glow(exitBounds.size + sf::Vector2f(12.f, 8.f));
        glow.setPosition(exitBounds.position - sf::Vector2f(6.f, 4.f));
        glow.setFillColor(sf::Color(255, 245, 186, 70));
        window.draw(glow);
    }
    DrawTexturedFit(window, "images/ui/shop/exit.png", exitBounds);

    const sf::FloatRect characterPanel({Constants::kShopCharacterPanelX, Constants::kShopCharacterPanelY},
                                       {Constants::kShopCharacterPanelW, Constants::kShopCharacterPanelH});
    const sf::FloatRect backgroundPanel({Constants::kShopBackgroundPanelX, Constants::kShopBackgroundPanelY},
                                        {Constants::kShopBackgroundPanelW, Constants::kShopBackgroundPanelH});

    auto previousButton = [](sf::FloatRect panel) {
        return sf::FloatRect({panel.position.x + 34.f, panel.position.y + panel.size.y - 118.f},
                             {Constants::kShopArrowW, Constants::kShopArrowH});
    };
    auto nextButton = [](sf::FloatRect panel) {
        return sf::FloatRect({panel.position.x + panel.size.x - 92.f, panel.position.y + panel.size.y - 118.f},
                             {Constants::kShopArrowW, Constants::kShopArrowH});
    };
    auto selectButton = [](sf::FloatRect panel) {
        return sf::FloatRect({panel.position.x + (panel.size.x - Constants::kShopSelectW) / 2.f, panel.position.y + panel.size.y - 80.f},
                             {Constants::kShopSelectW, Constants::kShopSelectH});
    };
    auto hovered = [&](sf::FloatRect bounds) {
        return mousePosition && bounds.contains(*mousePosition);
    };

    const std::string characterTexture = characterSkins.empty() ? "" : characterSkins[std::clamp(previewCharacterIndex, 0, static_cast<int>(characterSkins.size()) - 1)];
    const std::string backgroundTexture = backgroundSkins.empty() ? "" : backgroundSkins[std::clamp(previewBackgroundIndex, 0, static_cast<int>(backgroundSkins.size()) - 1)];

    DrawShopPanel(window,
                  characterPanel,
                  "images/ui/shop/text_character_skin.png",
                  characterTexture,
                  AssetLabel(characterTexture),
                  previewCharacterIndex == selectedCharacterIndex,
                  hovered(previousButton(characterPanel)),
                  hovered(nextButton(characterPanel)),
                  hovered(selectButton(characterPanel)));

    DrawShopPanel(window,
                  backgroundPanel,
                  "images/ui/shop/text_background_skin.png",
                  backgroundTexture,
                  AssetLabel(backgroundTexture),
                  previewBackgroundIndex == selectedBackgroundIndex,
                  hovered(previousButton(backgroundPanel)),
                  hovered(nextButton(backgroundPanel)),
                  hovered(selectButton(backgroundPanel)));
}

void RenderSystem::DrawShopPanel(sf::RenderWindow& window,
                                 sf::FloatRect panel,
                                 const std::string& titleTexture,
                                 const std::string& previewTexture,
                                 const std::string& label,
                                 bool selected,
                                 bool previousHovered,
                                 bool nextHovered,
                                 bool selectHovered) const
{
    sf::RectangleShape panelShape(panel.size);
    panelShape.setPosition(panel.position);
    panelShape.setFillColor(sf::Color(255, 247, 241, 210));
    panelShape.setOutlineThickness(3.f);
    panelShape.setOutlineColor(sf::Color(222, 165, 145, 210));
    window.draw(panelShape);

    sf::RectangleShape previewSurface({panel.size.x - 86.f, 260.f});
    previewSurface.setPosition(panel.position + sf::Vector2f(43.f, 82.f));
    previewSurface.setFillColor(sf::Color(255, 252, 248, 190));
    previewSurface.setOutlineThickness(2.f);
    previewSurface.setOutlineColor(sf::Color(236, 190, 174, 170));
    window.draw(previewSurface);

    const bool characterPanel = titleTexture.find("character") != std::string::npos;
    DrawText(window,
             characterPanel ? "人物皮肤" : "背景皮肤",
             {panel.position.x + 116.f, panel.position.y + 32.f},
             30,
             sf::Color(116, 70, 86));

    const sf::FloatRect previewBounds({panel.position.x + 58.f, panel.position.y + 94.f}, {panel.size.x - 116.f, 236.f});
    if (!previewTexture.empty() && previewTexture.rfind("images/backgrounds/", 0) == 0)
        DrawCroppedFit(window, previewTexture, previewBounds, 61, 664);
    else if (!previewTexture.empty())
        DrawTexturedFit(window, previewTexture, previewBounds);

    DrawText(window, label, {panel.position.x + 122.f, panel.position.y + 344.f}, 22, sf::Color(116, 83, 72));

    const sf::FloatRect previousBounds({panel.position.x + 34.f, panel.position.y + panel.size.y - 118.f},
                                       {Constants::kShopArrowW, Constants::kShopArrowH});
    const sf::FloatRect nextBounds({panel.position.x + panel.size.x - 92.f, panel.position.y + panel.size.y - 118.f},
                                   {Constants::kShopArrowW, Constants::kShopArrowH});
    if (previousHovered)
    {
        sf::CircleShape glow(34.f);
        glow.setPosition(previousBounds.position - sf::Vector2f(5.f, 5.f));
        glow.setFillColor(sf::Color(255, 245, 186, 82));
        window.draw(glow);
    }
    if (nextHovered)
    {
        sf::CircleShape glow(34.f);
        glow.setPosition(nextBounds.position - sf::Vector2f(5.f, 5.f));
        glow.setFillColor(sf::Color(255, 245, 186, 82));
        window.draw(glow);
    }
    DrawTexturedFit(window, "images/ui/shop/arrow_left.png", previousBounds);
    DrawTexturedFit(window, "images/ui/shop/arrow_right.png", nextBounds);

    const sf::FloatRect selectBounds({panel.position.x + (panel.size.x - Constants::kShopSelectW) / 2.f, panel.position.y + panel.size.y - 80.f},
                                     {Constants::kShopSelectW, Constants::kShopSelectH});
    sf::RectangleShape selectButton(selectBounds.size);
    selectButton.setPosition(selectBounds.position);
    selectButton.setFillColor(selected ? sf::Color(162, 202, 142, 224)
                                       : selectHovered ? sf::Color(218, 120, 111, 235)
                                                       : sf::Color(197, 92, 91, 222));
    selectButton.setOutlineThickness(2.f);
    selectButton.setOutlineColor(sf::Color(255, 244, 224, 230));
    window.draw(selectButton);

    DrawText(window, selected ? "已选择" : "选择", selectBounds.position + sf::Vector2f(selected ? 42.f : 58.f, 9.f), 22, sf::Color(255, 248, 236));
}
