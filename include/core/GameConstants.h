#pragma once

// 游戏逻辑常量：与像素坐标无关的规则参数。
// gameplay/ 模块和测试只需包含本文件，无需引入任何 UI 坐标。
namespace Constants
{
constexpr int kCupCount = 9;
constexpr int kGridColumns = 3;
constexpr int kDeckSlotIndex = 4;
constexpr int kInitialFirstHand = 2;
constexpr int kInitialSecondHand = 3;
constexpr int kCardMinValue = 1;
constexpr int kCardMaxValue = 6;
constexpr int kCardCopies = 2;
constexpr float kAiDelaySeconds = 0.55f;
}
