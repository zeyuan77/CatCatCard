#pragma once

#include <SFML/Graphics/Color.hpp>

#include <string>

enum class CardColor
{
    Pink,
    Green,
    Purple,
    Brown,
    White
};

struct NumberCard
{
    CardColor color = CardColor::Pink;
    int value = 1;
};

inline sf::Color ToSfColor(CardColor color)
{
    switch (color)
    {
    case CardColor::Pink:
        return {236, 120, 154};
    case CardColor::Green:
        return {92, 176, 116};
    case CardColor::Purple:
        return {139, 112, 196};
    case CardColor::Brown:
        return {148, 104, 70};
    case CardColor::White:
        return {236, 232, 220};
    }
    return sf::Color::White;
}

inline const char* ToColorCode(CardColor color)
{
    switch (color)
    {
    case CardColor::Pink:
        return "P";
    case CardColor::Green:
        return "G";
    case CardColor::Purple:
        return "U";
    case CardColor::Brown:
        return "B";
    case CardColor::White:
        return "W";
    }
    return "?";
}
