#pragma once

#include "gameplay/Card.h"
#include "gameplay/Cup.h"

#include <string>

// 资产路径集中管理：所有图片、字体、音效的路径定义在此。
// 渲染代码统一引用本文件，避免路径字符串散落在多个 .cpp 中。
namespace AssetPath
{

// ---- 目录 ----
inline constexpr auto kFonts = "fonts/";
inline constexpr auto kCards = "images/cards/";
inline constexpr auto kCups = "images/cups/";
inline constexpr auto kCats = "images/cats/";
inline constexpr auto kPlacements = "images/placements/";
inline constexpr auto kCharacters = "images/characters/";
inline constexpr auto kBackgrounds = "images/backgrounds/";
inline constexpr auto kFunctionCards = "images/function_cards/";
inline constexpr auto kBadges = "images/ui/badges/";
inline constexpr auto kNumbers = "images/ui/numbers/";

namespace UI
{
inline constexpr auto kHome = "images/ui/home/";
inline constexpr auto kShop = "images/ui/shop/";
inline constexpr auto kCommon = "images/ui/common/";
}

// ---- 字体 ----
inline constexpr auto kMainFont = "fonts/main.ttc";

// ---- 固定图片 ----
inline constexpr auto kCardBack = "images/cards/back.png";
inline constexpr auto kFunctionCardBack = "images/function_cards/back.jpg";
inline constexpr auto kOpponent = "images/characters/opponent.png";
inline constexpr auto kPhaseStatusBanner = "images/ui/common/phase_status_banner.png";
inline constexpr auto kRulesBackground = "images/ui/background_rule_clean.png";
inline constexpr auto kRulesPanel = "images/ui/rules/rules_panel.png";
inline constexpr auto kRulesContentCard = "images/ui/rules/rules_content_card.png";
inline constexpr auto kRulesTabNormal = "images/ui/rules/rules_tab_normal.png";
inline constexpr auto kRulesTabActive = "images/ui/rules/rules_tab_active.png";

// ---- 颜色 → 资产子文件夹名 ----
inline const char* CardColorAssetDir(CardColor color)
{
    switch (color)
    {
    case CardColor::Pink:   return "red";
    case CardColor::Green:  return "green";
    case CardColor::Purple: return "purple";
    case CardColor::Brown:  return "brown";
    case CardColor::White:  break;
    }
    return "red";
}

inline const char* PlacementColorAssetDir(CardColor color)
{
    switch (color)
    {
    case CardColor::Pink:   return "red";
    case CardColor::Green:  return "green";
    case CardColor::Purple: return "blue";
    case CardColor::Brown:  return "brown";
    case CardColor::White:  return "white";
    }
    return "red";
}

// ---- 动态路径生成 ----
inline std::string CardFile(CardColor color, int value)
{
    return std::string(kCards) + CardColorAssetDir(color) + "_" + std::to_string(value) + ".png";
}

inline std::string CatFile(CardColor color)
{
    return std::string(kCats) + CardColorAssetDir(color) + ".png";
}

inline std::string CupFile(CardColor color)
{
    switch (color)
    {
    case CardColor::Pink:   return std::string(kCups) + "cup_red.png";
    case CardColor::Green:  return std::string(kCups) + "cup_green.png";
    case CardColor::Purple: return std::string(kCups) + "cup_purple.png";
    case CardColor::Brown:  return std::string(kCups) + "cup_brown.png";
    case CardColor::White:  return std::string(kCups) + "cup_white.png";
    }
    return std::string(kCups) + "cup_white.png";
}

inline std::string CupTileFile(bool aiOwned, bool playerOwned)
{
    if (aiOwned)     return std::string(kCups) + "tile_blue.png";
    if (playerOwned) return std::string(kCups) + "tile_red.png";
    return std::string(kCups) + "tile_white.png";
}

inline std::string PlacementFile(CardColor cupColor, CardColor cardColor)
{
    // Placement assets are named as card-color_cup-color, e.g. green_white.png.
    return std::string(kPlacements) + PlacementColorAssetDir(cardColor) + "_" + PlacementColorAssetDir(cupColor) + ".png";
}

inline std::string OwnerBadgeFile(TurnOwner owner)
{
    return std::string(kBadges) + (owner == TurnOwner::Player ? "owner_player.png" : "owner_ai.png");
}

inline std::string ColorBadgeFile(CardColor color)
{
    switch (color)
    {
    case CardColor::Pink:   return std::string(kBadges) + "color_pink.png";
    case CardColor::Green:  return std::string(kBadges) + "color_green.png";
    case CardColor::Purple: return std::string(kBadges) + "color_purple.png";
    case CardColor::Brown:  return std::string(kBadges) + "color_brown.png";
    case CardColor::White:  return std::string(kBadges) + "color_white.png";
    }
    return std::string(kBadges) + "color_white.png";
}

inline std::string NumberFile(int digit)
{
    return std::string(kNumbers) + "score_" + std::to_string(digit) + ".png";
}

} // namespace AssetPath
