#pragma once
#include <algorithm>
#include <cmath>
#include <string>
namespace LocomotionRig
{
constexpr float Pi = 3.14159265359f;
constexpr float WalkStride = 1.75f, RunStride = 2.6f;
struct Foot
{
    float forward = 0, lift = 0;
    bool contact = true;
};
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
inline Foot FootAt(float cycle, float run)
{
    const float t = cycle - std::floor(cycle);
    const float duty = .62f - .18f * run;
    const float stride = WalkStride + (RunStride - WalkStride) * run;
    const float front = duty * stride * .5f;
    if (t < duty)
        return {front - stride * t, 0, true};
    const float u = (t - duty) / (1 - duty), u2 = u * u, u3 = u2 * u;
    const float velocity = -stride * (1 - duty);
    const float forward = (2 * u3 - 3 * u2 + 1) * (-front) + (u3 - 2 * u2 + u) * velocity +
                          (-2 * u3 + 3 * u2) * front + (u3 - u2) * velocity;
    const float lift = (5.f + 12.f * run) * std::pow(std::sin(Pi * u), 2.f);
    return {forward, lift, false};
}
inline bool RunTests(std::string &report)
{
    for (float run : {0.f, 1.f})
    {
        bool leftLeads = false, rightLeads = false, flight = false;
        for (int sample = 0; sample < 1000; ++sample)
        {
            const float phase = sample / 1000.f;
            const auto left = FootAt(phase, run), right = FootAt(phase + .5f, run);
            leftLeads |= left.forward > right.forward + .2f;
            rightLeads |= right.forward > left.forward + .2f;
            flight |= !left.contact && !right.contact;
            if (!run && !left.contact && !right.contact)
                return false;
            if ((left.contact && left.lift != 0) || (right.contact && right.lift != 0))
                return false;
        }
        if (!leftLeads || !rightLeads || (run && !flight))
            return false;
        const float stride = WalkStride + (RunStride - WalkStride) * run;
        if (std::abs(FootAt(.101f, run).forward - FootAt(.1f, run).forward + stride * .001f) > .00001f)
            return false;
        const auto end = FootAt(.99999f, run), start = FootAt(0, run);
        if (std::abs(end.forward - start.forward) > .001f || end.lift > .001f)
            return false;
    }
    State state;
    for (int i = 0; i < 60; ++i)
        state.Update(1.f / 60, 5.f / 60, true);
    if (state.runWeight < .99f || state.moveWeight < .99f)
        return false;
    const float before = state.cycle;
    for (int i = 0; i < 60; ++i)
        state.Update(1.f / 60, 0, false);
    if (state.cycle != before || state.runWeight > .001f || state.moveWeight > .001f)
        return false;
    report += "PASS: independent left/right legs alternate leads, stance cancels root travel, run has flight "
              "and higher lift, sprint phase remains continuous.\n";
    return true;
}
} // namespace LocomotionRig
