#pragma once

#include "gameplay/Card.h"

#include <optional>
#include <random>
#include <vector>

class Deck
{
public:
    Deck();

    void Reset();
    bool HasCards() const;
    std::optional<NumberCard> Draw();
    int Count() const;

private:
    std::vector<NumberCard> cards_;
    std::mt19937 random_;
};
