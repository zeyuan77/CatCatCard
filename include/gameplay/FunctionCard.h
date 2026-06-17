#pragma once

#include <optional>
#include <random>
#include <string>
#include <vector>

enum class FunctionCardType
{
    Excite,
    Freeze,
    Fortune,
    Shrink,
    Recolor,
    Veto,
    Demolish,
    Bankrupt,
    Greed,
    Skip,
    Sabotage,
    Steal
};

enum class FunctionEffectTiming
{
    Immediate,
    RequiresTarget,
    Reaction
};

struct FunctionCard
{
    FunctionCardType type;
    FunctionEffectTiming timing;
    std::string name;
    std::string description;
    std::string texturePath;
};

class FunctionDeck
{
public:
    FunctionDeck();

    void Reset();
    bool HasCards() const;
    std::optional<FunctionCard> Draw();
    std::optional<FunctionCard> Take(FunctionCardType type);
    int Count() const;

private:
    std::vector<FunctionCard> cards_;
    std::mt19937 random_;
};

const FunctionCard& FunctionCardDefinition(FunctionCardType type);
std::vector<FunctionCardType> AllFunctionCardTypes();
