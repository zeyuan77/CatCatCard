#include "systems/ResourceManager.h"

#include "core/AssetPath.h"
#include "core/Constants.h"

#include <filesystem>

const sf::Texture* ResourceManager::GetTexture(const std::string& relativePath) const
{
    if (const auto found = textures_.find(relativePath); found != textures_.end())
        return &found->second;

    sf::Texture texture;
    const std::filesystem::path path = std::filesystem::path(CATCATCARD_ASSET_DIR) / relativePath;
    if (!texture.loadFromFile(path))
        return nullptr;

    texture.setSmooth(true);
    auto [inserted, _] = textures_.emplace(relativePath, std::move(texture));
    return &inserted->second;
}

const sf::Font* ResourceManager::GetFont() const
{
    if (font_)
        return &*font_;

    sf::Font font;
    const std::filesystem::path path = std::filesystem::path(CATCATCARD_ASSET_DIR) / AssetPath::kMainFont;
    if (!font.openFromFile(path))
        return nullptr;

    font_ = std::move(font);
    return &*font_;
}

sf::Vector2u ResourceManager::PreferredWindowSize() const
{
    if (const sf::Texture* background = GetTexture("images/backgrounds/room.jpg"))
        return background->getSize();

    return {Constants::kWindowWidth, Constants::kWindowHeight};
}
