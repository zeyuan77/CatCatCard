#pragma once

#include <SFML/Graphics.hpp>

#include <optional>
#include <string>
#include <unordered_map>

class ResourceManager
{
public:
    const sf::Texture* GetTexture(const std::string& relativePath) const;
    const sf::Font* GetFont() const;
    sf::Vector2u PreferredWindowSize() const;

private:
    mutable std::unordered_map<std::string, sf::Texture> textures_;
    mutable std::optional<sf::Font> font_;
};
