#include "systems/InputSystem.h"

#include "core/Constants.h"
#include "core/HandLayout.h"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <algorithm>

InputCommand InputSystem::TranslateRulesEvent(const sf::Event& event) const
{
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
            return {InputAction::BackHome};
        if (keyPressed->scancode == sf::Keyboard::Scancode::Left
            || keyPressed->scancode == sf::Keyboard::Scancode::A)
            return {InputAction::PreviousRulesTab};
        if (keyPressed->scancode == sf::Keyboard::Scancode::Right
            || keyPressed->scancode == sf::Keyboard::Scancode::D)
            return {InputAction::NextRulesTab};
        if (keyPressed->scancode == sf::Keyboard::Scancode::PageUp
            || keyPressed->scancode == sf::Keyboard::Scancode::Q)
            return {InputAction::PreviousRulesPage};
        if (keyPressed->scancode == sf::Keyboard::Scancode::PageDown
            || keyPressed->scancode == sf::Keyboard::Scancode::E)
            return {InputAction::NextRulesPage};
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mousePressed->button != sf::Mouse::Button::Left)
            return {};

        const sf::Vector2f position = sf::Vector2f(mousePressed->position);
        for (int index = 0; index < 4; ++index)
        {
            const sf::FloatRect tabBounds(
                {Constants::kRulesTabX, Constants::kRulesTabY + index * (Constants::kRulesTabH + Constants::kRulesTabGap)},
                {Constants::kRulesTabW, Constants::kRulesTabH});
            if (HitRect(position, tabBounds))
                return {InputAction::SelectRulesTab, position, index};
        }

        const sf::FloatRect prevBtn({Constants::kRulesPagePrevX, Constants::kRulesPageButtonY},
                                    {Constants::kRulesPageButtonW, Constants::kRulesPageButtonH});
        if (HitRect(position, prevBtn))
            return {InputAction::PreviousRulesPage, position};

        const sf::FloatRect nextBtn({Constants::kRulesPageNextX, Constants::kRulesPageButtonY},
                                    {Constants::kRulesPageButtonW, Constants::kRulesPageButtonH});
        if (HitRect(position, nextBtn))
            return {InputAction::NextRulesPage, position};

        const sf::FloatRect backBtn({Constants::kRulesBackX, Constants::kRulesBackY},
                                    {Constants::kRulesBackW, Constants::kRulesBackH});
        if (HitRect(position, backBtn))
            return {InputAction::BackHome, position};
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
        return {InputAction::None, sf::Vector2f(mouseMoved->position)};

    return {};
}

InputCommand InputSystem::TranslateHomeEvent(const sf::Event& event) const
{
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
            return {InputAction::Quit};
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mousePressed->button != sf::Mouse::Button::Left)
            return {};

        const sf::Vector2f position = sf::Vector2f(mousePressed->position);
        if (HitRect(position, {{Constants::kHomeNormalModeX, Constants::kHomeNormalModeY}, {Constants::kHomeNormalModeW, Constants::kHomeNormalModeH}}))
            return {InputAction::StartGame, position};
        if (HitRect(position, {{Constants::kHomeFunctionModeX, Constants::kHomeFunctionModeY}, {Constants::kHomeFunctionModeW, Constants::kHomeFunctionModeH}}))
            return {InputAction::StartFunctionMode, position};
        if (HitRect(position, {{Constants::kHomeShopX, Constants::kHomeShopY}, {Constants::kHomeShopW, Constants::kHomeShopH}}))
            return {InputAction::OpenShop, position};
        if (HitRect(position, {{Constants::kHomeSettingsX, Constants::kHomeSettingsY}, {Constants::kHomeSettingsW, Constants::kHomeSettingsH}}))
            return {InputAction::OpenSettings, position};
        if (HitRect(position, {{Constants::kHomeMusicX, Constants::kHomeMusicY}, {Constants::kHomeMusicW, Constants::kHomeMusicH}}))
            return {InputAction::ToggleMusic, position};
        if (HitRect(position, {{Constants::kHomeRulesX, Constants::kHomeRulesY}, {Constants::kHomeRulesW, Constants::kHomeRulesH}}))
            return {InputAction::OpenRules, position};
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
        return {InputAction::None, sf::Vector2f(mouseMoved->position)};

    return {};
}

InputCommand InputSystem::TranslateShopEvent(const sf::Event& event) const
{
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
            return {InputAction::BackHome};
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mousePressed->button != sf::Mouse::Button::Left)
            return {};

        const sf::Vector2f position = sf::Vector2f(mousePressed->position);
        if (HitRect(position, {{Constants::kShopExitX, Constants::kShopExitY}, {Constants::kShopExitW, Constants::kShopExitH}}))
            return {InputAction::BackHome, position};

        const sf::FloatRect characterPanel = ShopCharacterPanel();
        if (HitRect(position, ShopPreviousButton(characterPanel)))
            return {InputAction::PreviousCharacter, position};
        if (HitRect(position, ShopNextButton(characterPanel)))
            return {InputAction::NextCharacter, position};
        if (HitRect(position, ShopSelectButton(characterPanel)))
            return {InputAction::SelectCharacter, position};

        const sf::FloatRect backgroundPanel = ShopBackgroundPanel();
        if (HitRect(position, ShopPreviousButton(backgroundPanel)))
            return {InputAction::PreviousBackground, position};
        if (HitRect(position, ShopNextButton(backgroundPanel)))
            return {InputAction::NextBackground, position};
        if (HitRect(position, ShopSelectButton(backgroundPanel)))
            return {InputAction::SelectBackground, position};
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
        return {InputAction::None, sf::Vector2f(mouseMoved->position)};

    return {};
}

InputCommand InputSystem::TranslateEvent(const sf::Event& event, int playerHandSize, bool paused) const
{
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
            return {InputAction::TogglePause};
        if (keyPressed->scancode == sf::Keyboard::Scancode::P)
            return {InputAction::TogglePause};
        if (keyPressed->scancode == sf::Keyboard::Scancode::R)
            return {InputAction::Restart};
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const sf::Vector2f position = sf::Vector2f(mousePressed->position);
        if (mousePressed->button != sf::Mouse::Button::Left)
            return {};

        if (HitRect(position, HomeControlButton()))
            return {InputAction::BackHome, position};
        if (HitRect(position, PauseControlButton()))
            return {InputAction::TogglePause, position};
        if (HitRect(position, QuitControlButton()))
            return {InputAction::Quit, position};

        if (paused)
        {
            if (HitRect(position, PausePanelButton(0)))
                return {InputAction::TogglePause, position};
            if (HitRect(position, PausePanelButton(1)))
                return {InputAction::BackHome, position};
            if (HitRect(position, PausePanelButton(2)))
                return {InputAction::Quit, position};
            return {};
        }

        if (HitNextRoundButton(position))
            return {InputAction::NextRound, position};

        if (HitDrawButton(position))
            return {InputAction::DrawCard, position};

        const int cardIndex = HitPlayerCard(position, playerHandSize);
        if (cardIndex >= 0)
            return {InputAction::SelectCard, position, cardIndex};
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
        return {InputAction::None, sf::Vector2f(mouseMoved->position)};

    if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (mouseReleased->button == sf::Mouse::Button::Left)
            return {InputAction::ReleaseCard, sf::Vector2f(mouseReleased->position)};
    }

    return {};
}

InputCommand InputSystem::TranslateFunctionModeEvent(const sf::Event& event, int playerFunctionHandSize, int playerNumberHandSize, bool paused, const FunctionInputContext& fctx) const
{
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
            return {InputAction::TogglePause};
        if (keyPressed->scancode == sf::Keyboard::Scancode::P)
            return {InputAction::TogglePause};
        if (keyPressed->scancode == sf::Keyboard::Scancode::R)
            return {InputAction::Restart};
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const sf::Vector2f position = sf::Vector2f(mousePressed->position);

        // ---- 右键始终：功能牌预览 ----
        if (mousePressed->button == sf::Mouse::Button::Right)
        {
            const auto cardHit = HitUnifiedFunctionCard(position, playerFunctionHandSize, playerNumberHandSize);
            if (cardHit)
                return {InputAction::PreviewFunctionCard, position, cardHit->index};
            return {InputAction::DismissFunctionPreview, position};
        }

        if (mousePressed->button != sf::Mouse::Button::Left)
            return {};

        // ---- 全局控制按钮（始终生效）----
        if (HitRect(position, HomeControlButton()))
            return {InputAction::BackHome, position};
        if (HitRect(position, PauseControlButton()))
            return {InputAction::TogglePause, position};
        if (HitRect(position, QuitControlButton()))
            return {InputAction::Quit, position};

        if (paused)
        {
            if (HitRect(position, PausePanelButton(0)))
                return {InputAction::TogglePause, position};
            if (HitRect(position, PausePanelButton(1)))
                return {InputAction::BackHome, position};
            if (HitRect(position, PausePanelButton(2)))
                return {InputAction::Quit, position};
            return {};
        }

        // ======================================================
        // 状态优先路由：按当前状态分支处理点击
        // ======================================================

        // 1. 等待玩家响应 AI 功能牌
        if (fctx.waitingForResponse)
        {
            // 优先：可用的反制功能牌（否决喵/跳过喵）
            const auto respHit = HitUnifiedFunctionCard(position, playerFunctionHandSize, playerNumberHandSize);
            if (respHit)
                return {InputAction::SelectFunctionCard, position, respHit->index};
            // 放弃响应按钮
            if (HitRect(position, DeclineResponseButton()))
                return {InputAction::SelectFunctionTarget, position}; // 上层靠 HitTest 判定"不响应"
            return {};
        }

        // 2. 等待选颜色（变色喵第二步）
        if (fctx.waitingForRecolorColor)
        {
            const auto colorHit = HitRecolorColor(position);
            if (colorHit)
            {
                // 用 index 编码颜色：0=Pink,1=Green,2=Purple,3=Brown,4=White
                const std::array<CardColor, 5> colors = {
                    CardColor::Pink, CardColor::Green, CardColor::Purple,
                    CardColor::Brown, CardColor::White
                };
                for (int i = 0; i < 5; ++i)
                {
                    if (*colorHit == colors[i])
                        return {InputAction::SelectFunctionTarget, position, i};
                }
            }
            // 允许取消
            if (HitRect(position, FunctionCancelButton()))
                return {InputAction::CancelFunctionCard, position};
            return {};
        }

        // 3. 等待选目标（拆迁喵/变小喵/变色喵第一步）
        if (fctx.waitingForFunctionTarget)
        {
            // 点击杯位由 Game 层通过 SelectFunctionTarget 识别
            // 允许取消
            if (HitRect(position, FunctionCancelButton()))
                return {InputAction::CancelFunctionCard, position};
            return {InputAction::SelectFunctionTarget, position};
        }

        // 4. 等待手牌查看（过河拆喵）
        if (fctx.awaitingHandInspect)
        {
            // 玩家点击对手手牌区域完成丢弃——由 Game 层处理
            // 简化：通过 SelectFunctionTarget 确认
            return {InputAction::SelectFunctionTarget, position};
        }

        // 5. 贪心喵丢弃状态：数字牌和功能牌都可选
        if (fctx.awaitingDiscard)
        {
            const auto handHit = HitUnifiedPlayerHand(position, playerFunctionHandSize, playerNumberHandSize);
            if (handHit)
            {
                if (handHit->isFunctionCard)
                    return {InputAction::SelectFunctionCard, position, handHit->index};
                return {InputAction::SelectCard, position, handHit->index};
            }
            return {};
        }

        // ======================================================
        // 通用功能牌阶段操作
        // ======================================================
        if (HitRect(position, FunctionSkipButton()))
            return {InputAction::EndFunctionPhase, position};
        if (HitRect(position, FunctionConfirmButton()))
            return {InputAction::ConfirmFunctionCard, position};
        if (HitRect(position, FunctionCancelButton()))
            return {InputAction::CancelFunctionCard, position};
        if (HitRect(position, FunctionDeckButton()))
            return {InputAction::DrawCard, position};

        const auto handHit = HitUnifiedPlayerHand(position, playerFunctionHandSize, playerNumberHandSize);
        if (handHit)
        {
            if (handHit->isFunctionCard)
                return {InputAction::SelectFunctionCard, position, handHit->index};
            return {InputAction::SelectCard, position, handHit->index};
        }

        return {InputAction::SelectFunctionTarget, position};
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
        return {InputAction::None, sf::Vector2f(mouseMoved->position)};

    if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (mouseReleased->button == sf::Mouse::Button::Left)
            return {InputAction::ReleaseCard, sf::Vector2f(mouseReleased->position)};
    }

    return {};
}

sf::FloatRect InputSystem::ShopCharacterPanel() const
{
    return {{Constants::kShopCharacterPanelX, Constants::kShopCharacterPanelY},
            {Constants::kShopCharacterPanelW, Constants::kShopCharacterPanelH}};
}

sf::FloatRect InputSystem::ShopBackgroundPanel() const
{
    return {{Constants::kShopBackgroundPanelX, Constants::kShopBackgroundPanelY},
            {Constants::kShopBackgroundPanelW, Constants::kShopBackgroundPanelH}};
}

sf::FloatRect InputSystem::ShopPreviousButton(sf::FloatRect panel) const
{
    return {{panel.position.x + 34.f, panel.position.y + panel.size.y - 118.f},
            {Constants::kShopArrowW, Constants::kShopArrowH}};
}

sf::FloatRect InputSystem::ShopNextButton(sf::FloatRect panel) const
{
    return {{panel.position.x + panel.size.x - 92.f, panel.position.y + panel.size.y - 118.f},
            {Constants::kShopArrowW, Constants::kShopArrowH}};
}

sf::FloatRect InputSystem::ShopSelectButton(sf::FloatRect panel) const
{
    return {{panel.position.x + (panel.size.x - Constants::kShopSelectW) / 2.f, panel.position.y + panel.size.y - 80.f},
            {Constants::kShopSelectW, Constants::kShopSelectH}};
}

sf::FloatRect InputSystem::HomeControlButton() const
{
    return {{Constants::kHomeControlX, Constants::kControlButtonY},
            {Constants::kControlButtonW, Constants::kControlButtonH}};
}

sf::FloatRect InputSystem::PauseControlButton() const
{
    return {{Constants::kPauseControlX, Constants::kControlButtonY},
            {Constants::kControlButtonW, Constants::kControlButtonH}};
}

sf::FloatRect InputSystem::QuitControlButton() const
{
    return {{Constants::kQuitControlX, Constants::kControlButtonY},
            {Constants::kControlButtonW, Constants::kControlButtonH}};
}

sf::FloatRect InputSystem::PausePanelButton(int index) const
{
    return {{Constants::kPausePanelX + (Constants::kPausePanelW - Constants::kPausePanelButtonW) / 2.f,
             Constants::kPausePanelY + 92.f + index * 62.f},
            {Constants::kPausePanelButtonW, Constants::kPausePanelButtonH}};
}

sf::FloatRect InputSystem::FunctionCardButton(int index) const
{
    return {{Constants::kFunctionHandStartX + index * Constants::kFunctionHandGap, Constants::kFunctionPlayerHandY},
            {Constants::kFunctionCardWidth, Constants::kFunctionCardHeight}};
}

sf::FloatRect InputSystem::FunctionSkipButton() const
{
    return {{Constants::kFunctionSkipX, Constants::kFunctionSkipY},
            {Constants::kFunctionActionW, Constants::kFunctionActionH}};
}

sf::FloatRect InputSystem::FunctionConfirmButton() const
{
    return {{Constants::kFunctionConfirmX, Constants::kFunctionConfirmY},
            {Constants::kFunctionActionW, Constants::kFunctionActionH}};
}

sf::FloatRect InputSystem::FunctionCancelButton() const
{
    return {{Constants::kFunctionCancelX, Constants::kFunctionCancelY},
            {Constants::kFunctionActionW, Constants::kFunctionActionH}};
}

sf::FloatRect InputSystem::FunctionDeckButton() const
{
    return {{Constants::kFunctionDeckX, Constants::kFunctionDeckY},
            {Constants::kFunctionDeckW, Constants::kFunctionDeckH}};
}

// 响应放弃按钮
sf::FloatRect InputSystem::DeclineResponseButton() const
{
    return {{Constants::kDeclineResponseX, Constants::kDeclineResponseY},
            {Constants::kDeclineResponseW, Constants::kDeclineResponseH}};
}

// 变色喵调色板点击检测
std::optional<CardColor> InputSystem::HitRecolorColor(sf::Vector2f position) const
{
    constexpr std::array<CardColor, 5> colors = {
        CardColor::Pink, CardColor::Green, CardColor::Purple,
        CardColor::Brown, CardColor::White
    };
    for (int i = 0; i < 5; ++i)
    {
        const sf::FloatRect btn(
            {Constants::kRecolorPaletteStartX + i * Constants::kRecolorPaletteGap, Constants::kRecolorPaletteY},
            {Constants::kRecolorSwatchW, Constants::kRecolorSwatchH});
        if (btn.contains(position))
            return colors[i];
    }
    return std::nullopt;
}

// 反向命中：从右往左扫，视觉上层优先
int InputSystem::HitFunctionCardReverse(sf::Vector2f position, int playerFunctionHandSize) const
{
    for (int index = playerFunctionHandSize - 1; index >= 0; --index)
    {
        if (FunctionCardButton(index).contains(position))
            return index;
    }
    return -1;
}

int InputSystem::HitPlayerCard(sf::Vector2f position, int playerHandSize) const
{
    for (int index = 0; index < playerHandSize; ++index)
    {
        const sf::FloatRect bounds(
            {Constants::kHandStartX + index * Constants::kHandGap, Constants::kPlayerHandY},
            {Constants::kCardWidth, Constants::kCardHeight});
        if (bounds.contains(position))
            return index;
    }
    return -1;
}

std::optional<UnifiedHandHit> InputSystem::HitUnifiedPlayerHand(sf::Vector2f position, int playerFunctionHandSize, int playerNumberHandSize) const
{
    const int totalCards = playerNumberHandSize + playerFunctionHandSize;
    for (int combinedIndex = totalCards - 1; combinedIndex >= 0; --combinedIndex)
    {
        if (!UnifiedPlayerHandButton(combinedIndex, totalCards).contains(position))
            continue;

        if (combinedIndex >= playerNumberHandSize)
            return UnifiedHandHit{true, combinedIndex - playerNumberHandSize};
        return UnifiedHandHit{false, combinedIndex};
    }
    return std::nullopt;
}

std::optional<UnifiedHandHit> InputSystem::HitUnifiedFunctionCard(sf::Vector2f position, int playerFunctionHandSize, int playerNumberHandSize) const
{
    const std::optional<UnifiedHandHit> hit = HitUnifiedPlayerHand(position, playerFunctionHandSize, playerNumberHandSize);
    if (hit && hit->isFunctionCard)
        return hit;
    return std::nullopt;
}

sf::FloatRect InputSystem::UnifiedPlayerHandButton(int combinedIndex, int totalCards) const
{
    return HandLayout::UnifiedPlayerHandBounds(combinedIndex, totalCards);
}

int InputSystem::HitFunctionCard(sf::Vector2f position, int playerFunctionHandSize) const
{
    for (int index = 0; index < playerFunctionHandSize; ++index)
    {
        if (FunctionCardButton(index).contains(position))
            return index;
    }
    return -1;
}

bool InputSystem::HitDrawButton(sf::Vector2f position) const
{
    const int row = Constants::kDeckSlotIndex / Constants::kGridColumns;
    const int col = Constants::kDeckSlotIndex % Constants::kGridColumns;
    const sf::FloatRect deckSlot(
        {Constants::kBoardStartX + col * Constants::kTileSize, Constants::kBoardStartY + row * Constants::kTileSize},
        {Constants::kTileSize, Constants::kTileSize});
    return deckSlot.contains(position);
}

bool InputSystem::HitNextRoundButton(sf::Vector2f position) const
{
    const sf::FloatRect bounds(
        {Constants::kNextButtonX, Constants::kNextButtonY},
        {Constants::kNextButtonW, Constants::kNextButtonH});
    return bounds.contains(position);
}

bool InputSystem::HitRect(sf::Vector2f position, sf::FloatRect bounds) const
{
    return bounds.contains(position);
}
