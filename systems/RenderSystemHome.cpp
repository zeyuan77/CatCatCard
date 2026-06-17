#include "systems/RenderSystem.h"
#include "core/AssetPath.h"
#include "core/Constants.h"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace
{
constexpr std::array<RulesTab, 4> kRulesTabs = {
    RulesTab::Basic,
    RulesTab::Scoring,
    RulesTab::FunctionMode,
    RulesTab::FunctionCards,
};

const char* RulesTabTitle(RulesTab tab)
{
    switch (tab)
    {
    case RulesTab::Basic: return "基础规则";
    case RulesTab::Scoring: return "得分规则";
    case RulesTab::FunctionMode: return "功能牌模式";
    case RulesTab::FunctionCards: return "功能牌图鉴";
    }
    return "基础规则";
}

}

void RenderSystem::DrawHome(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePosition) const
{
    DrawBackground(window, "images/ui/home/background.jpg");
    DrawTexturedRect(window, "images/ui/home/title.png", {{221.f, 84.f}, {736.f, 309.f}});

    const auto hovered = [&](sf::FloatRect bounds) {
        return mousePosition && bounds.contains(*mousePosition);
    };

    DrawHomeButton(window,
                   "images/ui/home/button_normal_mode.png",
                   {{Constants::kHomeNormalModeX, Constants::kHomeNormalModeY}, {Constants::kHomeNormalModeW, Constants::kHomeNormalModeH}},
                   hovered({{Constants::kHomeNormalModeX, Constants::kHomeNormalModeY}, {Constants::kHomeNormalModeW, Constants::kHomeNormalModeH}}));
    DrawHomeButton(window,
                   "images/ui/home/button_function_mode.png",
                   {{Constants::kHomeFunctionModeX, Constants::kHomeFunctionModeY}, {Constants::kHomeFunctionModeW, Constants::kHomeFunctionModeH}},
                   hovered({{Constants::kHomeFunctionModeX, Constants::kHomeFunctionModeY}, {Constants::kHomeFunctionModeW, Constants::kHomeFunctionModeH}}));
    DrawHomeButton(window,
                   "images/ui/home/button_shop.png",
                   {{Constants::kHomeShopX, Constants::kHomeShopY}, {Constants::kHomeShopW, Constants::kHomeShopH}},
                   hovered({{Constants::kHomeShopX, Constants::kHomeShopY}, {Constants::kHomeShopW, Constants::kHomeShopH}}));
    DrawHomeButton(window,
                   "images/ui/home/button_settings.png",
                   {{Constants::kHomeSettingsX, Constants::kHomeSettingsY}, {Constants::kHomeSettingsW, Constants::kHomeSettingsH}},
                   hovered({{Constants::kHomeSettingsX, Constants::kHomeSettingsY}, {Constants::kHomeSettingsW, Constants::kHomeSettingsH}}));
    DrawHomeButton(window,
                   "images/ui/home/button_music.png",
                   {{Constants::kHomeMusicX, Constants::kHomeMusicY}, {Constants::kHomeMusicW, Constants::kHomeMusicH}},
                   hovered({{Constants::kHomeMusicX, Constants::kHomeMusicY}, {Constants::kHomeMusicW, Constants::kHomeMusicH}}));
    DrawHomeButton(window,
                   "images/ui/home/button_rules.png",
                   {{Constants::kHomeRulesX, Constants::kHomeRulesY}, {Constants::kHomeRulesW, Constants::kHomeRulesH}},
                   hovered({{Constants::kHomeRulesX, Constants::kHomeRulesY}, {Constants::kHomeRulesW, Constants::kHomeRulesH}}));
}

void RenderSystem::DrawHomeButton(sf::RenderWindow& window, const std::string& relativePath, sf::FloatRect bounds, bool hovered) const
{
    if (hovered)
    {
        sf::RectangleShape glow(bounds.size + sf::Vector2f(10.f, 10.f));
        glow.setPosition(bounds.position - sf::Vector2f(5.f, 5.f));
        glow.setFillColor(sf::Color(255, 243, 176, 72));
        window.draw(glow);
    }

    DrawTexturedRect(window, relativePath, bounds, hovered ? sf::Color(255, 255, 255, 255) : sf::Color(255, 255, 255, 238));
}

void RenderSystem::DrawRules(sf::RenderWindow& window, RulesTab activeTab, int page, std::optional<sf::Vector2f> mousePosition) const
{
    const sf::Vector2f windowSize(static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y));
    sf::RectangleShape rulesBase(windowSize);
    rulesBase.setFillColor(sf::Color(255, 247, 247));
    window.draw(rulesBase);
    DrawTexturedRect(window, AssetPath::kRulesBackground, {{0.f, 0.f}, windowSize});

    DrawText(window, "规则说明", {Constants::kRulesTitleX, Constants::kRulesTitleY}, 32, sf::Color(130, 70, 96));

    auto hovered = [&](sf::FloatRect bounds) {
        return mousePosition && bounds.contains(*mousePosition);
    };

    for (int index = 0; index < static_cast<int>(kRulesTabs.size()); ++index)
    {
        const sf::FloatRect tabBounds(
            {Constants::kRulesTabX, Constants::kRulesTabY + index * (Constants::kRulesTabH + Constants::kRulesTabGap)},
            {Constants::kRulesTabW, Constants::kRulesTabH});
        const bool active = activeTab == kRulesTabs[index];
        DrawText(window,
                 RulesTabTitle(kRulesTabs[index]),
                 tabBounds.position + sf::Vector2f(56.f, 18.f),
                 21,
                 active ? sf::Color(76, 122, 82) : hovered(tabBounds) ? sf::Color(160, 88, 112) : sf::Color(112, 74, 70));
    }

    const sf::FloatRect content({Constants::kRulesContentX, Constants::kRulesContentY},
                                {Constants::kRulesContentW, Constants::kRulesContentH});

    const float leftX = content.position.x + 32.f;
    const float textW = content.size.x - 64.f;
    float y = content.position.y + 26.f;
    auto section = [&](const std::string& title) {
        DrawText(window, title, {leftX, y}, 24, sf::Color(130, 70, 96));
        y += 32.f;
    };
    auto body = [&](const std::string& text, float extra = 8.f, unsigned int size = 18, float lineHeight = 25.f) {
        DrawTextWrapped(window, text, {leftX, y}, size, sf::Color(84, 60, 60), textW, lineHeight);
        y += lineHeight * (1.f + static_cast<float>(text.size()) / 52.f) + extra;
    };

    if (activeTab == RulesTab::Basic)
    {
        section("游戏目标");
        body("与 AI 轮流将数字猫牌放入桌面杯位。所有杯位放满后结算分数，分数高者赢得本局。三局两胜，先赢两局者获胜。");
        section("回合行动");
        body("数字牌阶段可以拖动一张数字牌到空杯位，也可以点击中心牌堆摸一张数字牌。AI 会根据局面自动选择出牌或摸牌。");
        section("操作");
        body("拖动手牌出牌，点击中心牌堆摸牌。右键功能牌可以放大查看详情。ESC 或 P 暂停，R 重新开始。");
    }
    else if (activeTab == RulesTab::Scoring)
    {
        section("得分图例");
        struct ScoreExample
        {
            const char* title;
            CardColor cupColor;
            CardColor cardColor;
            int value;
            int score;
            const char* rule;
        };
        const std::array<ScoreExample, 3> examples = {{
            {"白杯", CardColor::White, CardColor::Green, 4, 4, "牌面点数"},
            {"同色", CardColor::Green, CardColor::Green, 4, 8, "点数 x2"},
            {"异色", CardColor::Purple, CardColor::Green, 4, 0, "得 0 分"},
        }};
        for (int index = 0; index < static_cast<int>(examples.size()); ++index)
        {
            const ScoreExample& example = examples[index];
            const sf::FloatRect cardPanel({leftX + index * 246.f, y}, {226.f, 196.f});
            if (resources_.GetTexture(AssetPath::kRulesContentCard))
                DrawTexturedRect(window, AssetPath::kRulesContentCard, cardPanel, sf::Color(255, 255, 255, 232));
            else
            {
                sf::RectangleShape box(cardPanel.size);
                box.setPosition(cardPanel.position);
                box.setFillColor(sf::Color(255, 255, 255, 112));
                box.setOutlineThickness(2.f);
                box.setOutlineColor(sf::Color(216, 142, 146, 120));
                window.draw(box);
            }
            DrawText(window, example.title, cardPanel.position + sf::Vector2f(88.f, 13.f), 23, sf::Color(130, 70, 96));
            DrawCard(window, NumberCard{example.cardColor, example.value}, {cardPanel.position + sf::Vector2f(32.f, 55.f), {48.f, 68.f}}, false);
            DrawText(window, "+", cardPanel.position + sf::Vector2f(92.f, 78.f), 24, sf::Color(130, 70, 96));
            DrawTexturedFit(window, AssetPath::CupFile(example.cupColor), {cardPanel.position + sf::Vector2f(120.f, 60.f), {66.f, 56.f}});
            DrawText(window, "=", cardPanel.position + sf::Vector2f(68.f, 132.f), 21, sf::Color(130, 70, 96));
            DrawNumberSprites(window, example.score, cardPanel.position + sf::Vector2f(102.f, 113.f), 0.26f, sf::Color(255, 255, 255), -6.f);
            DrawText(window, example.rule, cardPanel.position + sf::Vector2f(56.f, 158.f), 18, sf::Color(84, 60, 60));
        }
        y += 224.f;
        section("特殊状态");
        body("被变小喵影响的杯位会把放入的数字牌按 1 点计算，杯位颜色倍率仍然生效。");
    }
    else if (activeTab == RulesTab::FunctionMode)
    {
        section("阶段流程");
        body("功能牌模式按 玩家功能牌 -> 玩家数字牌 -> AI 功能牌 -> AI 数字牌 循环进行。", 0.f, 17, 21.f);
        section("功能牌阶段");
        body("玩家功能牌阶段开始时自动获得 1 张功能牌。可以使用功能牌，也可以点击跳过阶段，把功能牌留到后续回合。", 0.f, 17, 21.f);
        section("响应");
        body("当 AI 使用可响应功能牌时，玩家可以使用否决喵或跳过喵反制，也可以点击放弃响应，让 AI 功能牌正常生效。", 0.f, 17, 21.f);
        section("数字牌阶段");
        body("数字牌阶段仍然负责主要得分。部分功能牌会跳过、强化或改变数字牌阶段，例如跳过喵、兴奋喵、变小喵。", 0.f, 17, 21.f);
    }
    else
    {
        section("功能牌图鉴");
        const std::vector<FunctionCardType> types = AllFunctionCardTypes();
        const int totalPages = static_cast<int>(types.size());
        const int guidePage = std::clamp(page, 0, std::max(0, totalPages - 1));
        const FunctionCard& card = FunctionCardDefinition(types[guidePage]);

        const char* groupTitle = "立即型";
        if (card.timing == FunctionEffectTiming::Reaction)
            groupTitle = "响应型";
        else if (card.timing == FunctionEffectTiming::RequiresTarget)
            groupTitle = "目标型";

        const sf::FloatRect typeTag({leftX + 144.f, content.position.y + 13.f}, {126.f, 40.f});
        DrawTexturedRect(window, AssetPath::kRulesTabNormal, typeTag, sf::Color(255, 255, 255, 226));
        DrawText(window, groupTitle, typeTag.position + sf::Vector2f(34.f, 9.f), 18, sf::Color(104, 78, 82));

        const sf::FloatRect cardArea(
            {leftX + 56.f, y + 12.f},
            {textW - 112.f, Constants::kRulesPageButtonY - y - 34.f});
        const sf::Vector2f cardSize(220.f, 312.f);
        const sf::FloatRect cardPreview(
            {cardArea.position.x + (cardArea.size.x - cardSize.x) / 2.f,
             cardArea.position.y + (cardArea.size.y - cardSize.y) / 2.f},
            cardSize);
        DrawFunctionCard(window, card, cardPreview, false);

        const sf::FloatRect prevBtn({Constants::kRulesPagePrevX, Constants::kRulesPageButtonY},
                                    {Constants::kRulesPageButtonW, Constants::kRulesPageButtonH});
        const sf::FloatRect nextBtn({Constants::kRulesPageNextX, Constants::kRulesPageButtonY},
                                    {Constants::kRulesPageButtonW, Constants::kRulesPageButtonH});
        DrawControlButton(window, prevBtn, "上一页", hovered(prevBtn), guidePage > 0);
        DrawControlButton(window, nextBtn, "下一页", hovered(nextBtn), guidePage + 1 < totalPages);
        DrawText(window,
                 std::to_string(guidePage + 1) + " / " + std::to_string(totalPages),
                 {Constants::kRulesPageNextX + Constants::kRulesPageButtonW + 24.f, Constants::kRulesPageButtonY + 8.f},
                 17,
                 sf::Color(104, 78, 82));
    }

    const sf::FloatRect backBtn({Constants::kRulesBackX, Constants::kRulesBackY},
                                {Constants::kRulesBackW, Constants::kRulesBackH});
    const bool backHovered = mousePosition && backBtn.contains(*mousePosition);
    DrawText(window,
             "返回",
             backBtn.position + sf::Vector2f(backHovered ? 55.f : 56.f, -18.f),
             22,
             backHovered ? sf::Color(160, 88, 112) : sf::Color(112, 74, 70));
}
