#pragma once
#include <algorithm>
#include <cmath>
#include <string>
namespace SpriteMotion
{
constexpr float WalkStride = 1.75f, RunStride = 2.6f;
struct State
{
    float cycle = 0, runWeight = 0, moveWeight = 0;
    void Update(float dt, float traveled, bool sprint)
    {
        const float target = sprint && traveled > .00001f ? 1.f : 0.f;
        runWeight += (target - runWeight) * (1 - std::exp(-dt * 12));
        if (traveled > .00001f)
        {
            cycle += traveled / (WalkStride + (RunStride - WalkStride) * runWeight);
            moveWeight = std::min(1.f, moveWeight + dt * 18);
        }
        else
            moveWeight *= std::exp(-dt * 18);
        if (cycle > 4096)
            cycle -= 4096;
    }
};
inline int Frame(float cycle)
{
    const float phase = cycle - std::floor(cycle);
    return std::clamp(int(phase * 4), 0, 3);
}
inline bool RunTests(std::string &report)
{
    if (Frame(0) != 0 || Frame(.25f) != 1 || Frame(.5f) != 2 || Frame(.75f) != 3 || Frame(1) != 0)
        return false;
    State state;
    for (int i = 0; i < 60; ++i)
        state.Update(1.f / 60, 5.f / 60, true);
    if (state.runWeight < .99f || state.moveWeight < .99f)
        return false;
    const float phase = state.cycle;
    for (int i = 0; i < 60; ++i)
        state.Update(1.f / 60, 0, false);
    if (state.cycle != phase || state.runWeight > .001f || state.moveWeight > .001f)
        return false;
    report += "PASS: full-body sprite contact/pass/contact/pass sequence and continuous walk/run phase.\n";
    return true;
}
} // namespace SpriteMotion
