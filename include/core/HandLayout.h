#pragma once

#include "core/Constants.h"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <algorithm>

namespace HandLayout
{

inline float UnifiedHandGap(int totalCards)
{
    if (totalCards <= 1)
        return Constants::kUnifiedHandPreferredGap;

    const float availableGap = (Constants::kUnifiedHandMaxRight - Constants::kUnifiedHandStartX - Constants::kUnifiedHandCardWidth)
        / static_cast<float>(totalCards - 1);
    return std::max(Constants::kUnifiedHandMinGap, std::min(Constants::kUnifiedHandPreferredGap, availableGap));
}

inline sf::FloatRect UnifiedPlayerHandBounds(int combinedIndex, int totalCards)
{
    const float gap = UnifiedHandGap(totalCards);
    const float totalWidth = Constants::kUnifiedHandCardWidth + std::max(0, totalCards - 1) * gap;
    const float availableWidth = Constants::kUnifiedHandMaxRight - Constants::kUnifiedHandStartX;
    const float startX = Constants::kUnifiedHandStartX + std::max(0.f, (availableWidth - totalWidth) / 2.f);
    return {{startX + combinedIndex * gap, Constants::kUnifiedPlayerHandY},
            {Constants::kUnifiedHandCardWidth, Constants::kUnifiedHandCardHeight}};
}

inline sf::Vector2f CenteredCardPosition(sf::FloatRect slot, sf::Vector2f cardSize)
{
    return {slot.position.x + (slot.size.x - cardSize.x) / 2.f,
            slot.position.y + (slot.size.y - cardSize.y) / 2.f};
}

} // namespace HandLayout
