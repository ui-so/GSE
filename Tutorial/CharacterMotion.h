#pragma once
#include <algorithm>
#include <cmath>
#include <string>
namespace CharacterMotion
{
inline int Facing(float worldX, float worldY, int previous)
{
    const float x = worldX - worldY, y = worldX + worldY;
    if (std::abs(x) + std::abs(y) < .015f)
        return previous;
    const bool horizontal = previous == 1 || previous == 2;
    // Hold the current axis near a diagonal rather than alternate every pathfinding step.
    const bool useX = horizontal ? std::abs(x) * 1.22f >= std::abs(y) : std::abs(x) > std::abs(y) * 1.22f;
    return useX ? (x < 0 ? 1 : 2) : (y < 0 ? 3 : 0);
}
struct Gait
{
    float distance = 0, weight = 0, stopDistance = 0;
    bool moving = false;
    void Update(float dt, float traveled, float stride, float neutral = .25f)
    {
        if (traveled > .00001f)
        {
            distance += traveled;
            moving = true;
            weight += (1 - weight) * (1 - std::exp(-dt * 16));
        }
        else
        {
            if (moving)
            {
                stopDistance = (std::ceil((distance / stride - neutral) * 2) * .5f + neutral) * stride;
                moving = false;
            }
            distance = std::min(stopDistance, distance + dt * stride * 2.8f);
            if (distance >= stopDistance - .00001f)
                weight *= std::exp(-dt * 18);
        }
    }
};
inline bool RunTests(std::string &report)
{
    Gait gait;
    for (int i = 0; i < 60; ++i)
        gait.Update(1.f / 60, 3.1f / 60, 1.6f);
    if (std::abs(gait.distance - 3.1f) > .001f || gait.weight < .99f)
        return false;
    float before = gait.distance;
    for (int i = 0; i < 90; ++i)
        gait.Update(1.f / 60, 0, 1.6f);
    float phase = gait.distance / 1.6f;
    if (gait.distance < before || gait.distance > before + .8f || gait.weight > .001f ||
        std::abs(std::remainder(phase - .25f, .5f)) > .001f || Facing(1, .01f, 0) != 0 ||
        Facing(.01f, 1, 1) != 1 || Facing(-1, 1, 0) != 1)
        return false;
    report += "PASS: distance-driven gait settles at a passing pose; facing hysteresis holds diagonals.\n";
    return true;
}
} // namespace CharacterMotion
