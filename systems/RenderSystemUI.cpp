#include "systems/RenderSystem.h"
#include "core/AssetPath.h"
#include "core/Constants.h"

#include <algorithm>
#include <array>

namespace
{
std::string ControlButtonTexturePath(sf::Vector2f size, bool hovered, bool active)
{
    const float aspect = size.y > 0.f ? size.x / size.y : 1.f;
    const std::string family = aspect > 3.35f ? "wide" : "small";
    const std::string state = active ? "active" : hovered ? "hover" : "normal";
    return std::string(AssetPath::UI::kCommon) + "button_" + family + "_" + state + ".png";
}
}

void RenderSystem::DrawGameplayControls(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePosition, bool paused) const
{
    auto hovered = [&](sf::FloatRect bounds) {
        return mousePosition && bounds.contains(*mousePosition);
    };

    const sf::FloatRect homeBounds({Constants::kHomeControlX, Constants::kControlButtonY},
                                   {Constants::kControlButtonW, Constants::kControlButtonH});
    const sf::FloatRect pauseBounds({Constants::kPauseControlX, Constants::kControlButtonY},
                                    {Constants::kControlButtonW, Constants::kControlButtonH});
    const sf::FloatRect quitBounds({Constants::kQuitControlX, Constants::kControlButtonY},
                                   {Constants::kControlButtonW, Constants::kControlButtonH});

    DrawControlButton(window, homeBounds, "返回", hovered(homeBounds), false);
    DrawControlButton(window, pauseBounds, paused ? "继续" : "暂停", hovered(pauseBounds), paused);
    DrawControlButton(window, quitBounds, "退出", hovered(quitBounds), false);
}

void RenderSystem::DrawControlButton(sf::RenderWindow& window, sf::FloatRect bounds, const std::string& label, bool hovered, bool active) const
{
    const std::string texturePath = ControlButtonTexturePath(bounds.size, hovered, active);
    if (resources_.GetTexture(texturePath))
    {
        DrawTexturedRect(window, texturePath, bounds);
    }
    else
    {
        sf::RectangleShape shadow(bounds.size);
        shadow.setPosition(bounds.position + sf::Vector2f(2.f, 3.f));
        shadow.setFillColor(sf::Color(69, 48, 48, 80));
        window.draw(shadow);

        sf::RectangleShape button(bounds.size);
        button.setPosition(bounds.position);
        button.setFillColor(active ? sf::Color(162, 202, 142, 230)
                                   : hovered ? sf::Color(226, 128, 116, 235)
                                             : sf::Color(255, 247, 232, 205));
        button.setOutlineThickness(2.f);
        button.setOutlineColor(hovered || active ? sf::Color(255, 232, 140, 230) : sf::Color(172, 123, 109, 175));
        window.draw(button);
    }

    const sf::Font* font = resources_.GetFont();
    if (!font)
        return;

    const sf::String textString = sf::String::fromUtf8(label.begin(), label.end());
    sf::Text text(*font, textString, 20);
    const sf::FloatRect textBounds = text.getLocalBounds();
    text.setPosition({bounds.position.x + (bounds.size.x - textBounds.size.x) / 2.f - textBounds.position.x,
                      bounds.position.y + (bounds.size.y - textBounds.size.y) / 2.f - textBounds.position.y - 1.f});
    text.setFillColor(active ? sf::Color(70, 106, 70) : sf::Color(112, 74, 70));
    window.draw(text);
}

void RenderSystem::DrawPauseOverlay(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePosition) const
{
    sf::RectangleShape veil({static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y)});
    veil.setPosition({0.f, 0.f});
    veil.setFillColor(sf::Color(48, 38, 42, 128));
    window.draw(veil);

    sf::FloatRect panelBounds({Constants::kPausePanelX, Constants::kPausePanelY},
                              {Constants::kPausePanelW, Constants::kPausePanelH});
    sf::RectangleShape panel(panelBounds.size);
    panel.setPosition(panelBounds.position);
    panel.setFillColor(sf::Color(255, 247, 232, 238));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(sf::Color(208, 126, 119, 220));
    window.draw(panel);

    DrawText(window, "游戏暂停", panelBounds.position + sf::Vector2f(126.f, 30.f), 30, sf::Color(142, 78, 78));

    auto buttonBounds = [](int index) {
        return sf::FloatRect({Constants::kPausePanelX + (Constants::kPausePanelW - Constants::kPausePanelButtonW) / 2.f,
                              Constants::kPausePanelY + 92.f + index * 62.f},
                             {Constants::kPausePanelButtonW, Constants::kPausePanelButtonH});
    };
    auto hovered = [&](sf::FloatRect bounds) {
        return mousePosition && bounds.contains(*mousePosition);
    };

    DrawControlButton(window, buttonBounds(0), "继续游戏", hovered(buttonBounds(0)), true);
    DrawControlButton(window, buttonBounds(1), "返回首页", hovered(buttonBounds(1)), false);
    DrawControlButton(window, buttonBounds(2), "退出游戏", hovered(buttonBounds(2)), false);
}

void RenderSystem::DrawRoundResult(sf::RenderWindow& window, RoundState roundState, int playerScore, int aiScore, float alpha) const
{
    const std::uint8_t panelAlpha = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 1.f) * 225.f);
    const std::uint8_t lineAlpha = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 1.f) * 210.f);
    const std::uint8_t textAlpha = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 1.f) * 255.f);

    sf::RectangleShape panel({360.f, 116.f});
    panel.setPosition({410.f, 300.f});
    panel.setFillColor(sf::Color(255, 247, 232, panelAlpha));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(sf::Color(208, 126, 119, lineAlpha));
    window.draw(panel);

    std::string result = "本局平局";
    if (roundState == RoundState::MatchOver)
        result = playerScore >= aiScore ? "整场胜利" : "AI 赢得整场";
    else if (playerScore > aiScore)
        result = "本局胜利";
    else if (aiScore > playerScore)
        result = "AI 获胜";

    DrawText(window, result, {522.f, 316.f}, 28, sf::Color(142, 78, 78, textAlpha));
    DrawText(window,
             roundState == RoundState::MatchOver ? "按 R 或点击重新开始" : "按 R 重开，或点击下一局",
             {466.f, 360.f},
             20,
             sf::Color(118, 92, 82, textAlpha));
}

void RenderSystem::DrawNextRoundButton(sf::RenderWindow& window, RoundState roundState, bool hovered, float alpha) const
{
    const std::uint8_t fillAlpha = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 1.f) * 255.f);
    const std::uint8_t lineAlpha = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 1.f) * 230.f);
    const sf::FloatRect bounds = NextButtonBounds();
    sf::RectangleShape button(bounds.size);
    button.setPosition(bounds.position);
    button.setFillColor(hovered ? sf::Color(224, 117, 107, fillAlpha) : sf::Color(202, 96, 92, fillAlpha));
    button.setOutlineThickness(2.f);
    button.setOutlineColor(sf::Color(255, 239, 221, lineAlpha));
    window.draw(button);

    DrawText(window,
             roundState == RoundState::MatchOver ? "重新开始" : "下一局",
             bounds.position + sf::Vector2f(roundState == RoundState::MatchOver ? 43.f : 56.f, 7.f),
             22,
             sf::Color(255, 248, 236, fillAlpha));
}

void RenderSystem::DrawText(sf::RenderWindow& window, const std::string& content, sf::Vector2f position, unsigned int size, sf::Color color) const
{
    const sf::Font* font = resources_.GetFont();
    if (!font)
        return;

    const sf::String textString = sf::String::fromUtf8(content.begin(), content.end());
    sf::Text text(*font, textString, size);
    text.setPosition(position);
    text.setFillColor(color);
    window.draw(text);
}

void RenderSystem::DrawTextWrapped(sf::RenderWindow& window,
                                   const std::string& content,
                                   sf::Vector2f position,
                                   unsigned int size,
                                   sf::Color color,
                                   float maxWidth,
                                   float lineHeight) const
{
    const sf::Font* font = resources_.GetFont();
    if (!font)
        return;

    const sf::String source = sf::String::fromUtf8(content.begin(), content.end());
    sf::String line;
    float y = position.y;

    auto drawLine = [&](const sf::String& textLine) {
        if (textLine.isEmpty())
            return;
        sf::Text text(*font, textLine, size);
        text.setPosition({position.x, y});
        text.setFillColor(color);
        window.draw(text);
        y += lineHeight;
    };

    for (std::size_t index = 0; index < source.getSize(); ++index)
    {
        const auto character = source[index];
        if (character == '\n')
        {
            drawLine(line);
            line.clear();
            continue;
        }

        sf::String candidate = line;
        candidate += character;
        sf::Text measured(*font, candidate, size);
        if (!line.isEmpty() && measured.getLocalBounds().size.x > maxWidth)
        {
            drawLine(line);
            line = character;
        }
        else
        {
            line = candidate;
        }
    }

    drawLine(line);
}

void RenderSystem::DrawDigit(sf::RenderWindow& window, int digit, sf::Vector2f origin, float scale, sf::Color color) const
{
    static const std::array<std::array<bool, 7>, 10> segments = {{
        {{true, true, true, true, true, true, false}},
        {{false, true, true, false, false, false, false}},
        {{true, true, false, true, true, false, true}},
        {{true, true, true, true, false, false, true}},
        {{false, true, true, false, false, true, true}},
        {{true, false, true, true, false, true, true}},
        {{true, false, true, true, true, true, true}},
        {{true, true, true, false, false, false, false}},
        {{true, true, true, true, true, true, true}},
        {{true, true, true, true, false, true, true}},
    }};

    const float thickness = 4.f * scale;
    const float width = 20.f * scale;
    const float height = 34.f * scale;
    const auto& s = segments[std::clamp(digit, 0, 9)];

    auto drawSegment = [&](sf::Vector2f position, sf::Vector2f size) {
        sf::RectangleShape segment(size);
        segment.setPosition(origin + position);
        segment.setFillColor(color);
        window.draw(segment);
    };

    if (s[0])
        drawSegment({thickness, 0.f}, {width - 2.f * thickness, thickness});
    if (s[1])
        drawSegment({width - thickness, thickness}, {thickness, height / 2.f - thickness});
    if (s[2])
        drawSegment({width - thickness, height / 2.f}, {thickness, height / 2.f - thickness});
    if (s[3])
        drawSegment({thickness, height - thickness}, {width - 2.f * thickness, thickness});
    if (s[4])
        drawSegment({0.f, height / 2.f}, {thickness, height / 2.f - thickness});
    if (s[5])
        drawSegment({0.f, thickness}, {thickness, height / 2.f - thickness});
    if (s[6])
        drawSegment({thickness, height / 2.f - thickness / 2.f}, {width - 2.f * thickness, thickness});
}

void RenderSystem::DrawNumber(sf::RenderWindow& window, int value, sf::Vector2f origin, float scale, sf::Color color) const
{
    if (value < 0)
        value = 0;

    if (value >= 10)
        DrawDigit(window, (value / 10) % 10, origin, scale, color);
    DrawDigit(window, value % 10, origin + sf::Vector2f(value >= 10 ? 24.f * scale : 0.f, 0.f), scale, color);
}

void RenderSystem::DrawNumberSprites(sf::RenderWindow& window,
                                     int value,
                                     sf::Vector2f origin,
                                     float scale,
                                     sf::Color tint,
                                     float digitGap) const
{
    if (value < 0)
        value = 0;

    const std::string text = std::to_string(value);
    const float digitWidth = 96.f * scale;
    const float digitHeight = 128.f * scale;
    for (char character : text)
    {
        const std::string texturePath = AssetPath::NumberFile(character - '0');
        if (!resources_.GetTexture(texturePath))
        {
            DrawNumber(window, value, origin, scale * 2.7f, tint);
            return;
        }
    }

    sf::Vector2f position = origin;
    for (char character : text)
    {
        const std::string texturePath = AssetPath::NumberFile(character - '0');
        DrawTexturedFit(window, texturePath, {position, {digitWidth, digitHeight}}, tint);
        position.x += digitWidth + digitGap;
    }
}

void RenderSystem::DrawLetter(sf::RenderWindow& window, const char* code, sf::Vector2f origin, sf::Color color) const
{
    sf::RectangleShape box({28.f, 28.f});
    box.setPosition(origin);
    box.setFillColor(sf::Color(255, 255, 255, 75));
    window.draw(box);

    const char c = code[0];
    if (c == 'P' || c == 'A')
        DrawDigit(window, c == 'P' ? 9 : 4, origin + sf::Vector2f(5.f, 3.f), 0.55f, color);
    else
        DrawDigit(window, c == 'W' ? 0 : c == 'G' ? 6 : c == 'U' ? 8 : c == 'B' ? 3 : 2, origin + sf::Vector2f(5.f, 3.f), 0.55f, color);
}

void RenderSystem::DrawOwnerBadge(sf::RenderWindow& window, TurnOwner owner, sf::Vector2f origin, float size) const
{
    const std::string texturePath = AssetPath::OwnerBadgeFile(owner);
    if (resources_.GetTexture(texturePath))
    {
        DrawTexturedFit(window, texturePath, {origin, {size, size}});
        return;
    }

    DrawLetter(window, owner == TurnOwner::Player ? "P" : "A", origin, sf::Color(116, 83, 72));
}

void RenderSystem::DrawColorBadge(sf::RenderWindow& window, CardColor color, sf::Vector2f origin, float size) const
{
    const std::string texturePath = AssetPath::ColorBadgeFile(color);

    if (resources_.GetTexture(texturePath))
    {
        DrawTexturedFit(window, texturePath, {origin, {size, size}});
        return;
    }

    DrawLetter(window, ToColorCode(color), origin, sf::Color(116, 83, 72));
}

std::string RenderSystem::StatusText(TurnOwner currentTurn, RoundState roundState, int playerScore, int aiScore) const
{
    if (roundState == RoundState::Settled)
    {
        if (playerScore > aiScore)
            return "本局结算：玩家胜利";
        if (aiScore > playerScore)
            return "本局结算：AI 胜利";
        return "本局结算：平局";
    }
    if (roundState == RoundState::MatchOver)
        return "整场结束";

    return currentTurn == TurnOwner::Player ? "玩家回合：拖动手牌到空杯，或点击中心牌堆"
                                            : "AI 回合：正在思考";
}

sf::FloatRect RenderSystem::NextButtonBounds() const
{
    return {{Constants::kNextButtonX, Constants::kNextButtonY}, {Constants::kNextButtonW, Constants::kNextButtonH}};
}
