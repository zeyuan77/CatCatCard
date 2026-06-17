#include "gameplay/Deck.h"

#include "core/GameConstants.h"

#include <algorithm>
#include <array>
#include <chrono>

Deck::Deck()
    : random_(static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count()))
{
    Reset();
}

void Deck::Reset()
{
    cards_.clear();

    const std::array<CardColor, 4> colors = {
        CardColor::Pink,
        CardColor::Green,
        CardColor::Purple,
        CardColor::Brown,
    };

    for (CardColor color : colors)
    {
        for (int value = Constants::kCardMinValue; value <= Constants::kCardMaxValue; ++value)
        {
            for (int count = 0; count < Constants::kCardCopies; ++count)
                cards_.push_back({color, value});
        }
    }

    std::shuffle(cards_.begin(), cards_.end(), random_);
}

bool Deck::HasCards() const
{
    return !cards_.empty();
}

std::optional<NumberCard> Deck::Draw()
{
    if (cards_.empty())
        return std::nullopt;

    NumberCard card = cards_.back();
    cards_.pop_back();
    return card;
}

int Deck::Count() const
{
    return static_cast<int>(cards_.size());
}
