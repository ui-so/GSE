#pragma once
#include <algorithm>
#include <cmath>
#include <string>
namespace CharacterMotion
{
inline int Facing(float worldX, float worldY, int previous)
{
    constexpr float c = .70710678f;
    constexpr float dx[] = {c, -c, c, -c, 0, 1, -1, 0}, dy[] = {c, c, -c, -c, 1, 0, 0, -1};
    float length = std::hypot(worldX, worldY);
    if (length < .015f)
        return previous;
    worldX /= length;
    worldY /= length;
    int result = std::clamp(previous, 0, 7);
    float best = worldX * dx[result] + worldY * dy[result];
    for (int i = 0; i < 8; ++i)
    {
        float dot = worldX * dx[i] + worldY * dy[i];
        if (dot > best + .06f)
        {
            best = dot;
            result = i;
        }
    }
    return result;
}
// Contact poses hold slightly longer; passing poses flow through without a repeated end frame.
inline int WalkFrame(float distance, float stride, int frames)
{
    const float cycle = distance / stride - std::floor(distance / stride);
    constexpr float eight[] = {.16f, .28f, .39f, .50f, .66f, .78f, .89f, 1.f};
    constexpr float four[] = {.30f, .50f, .80f, 1.f};
    for (int frame = 0; frame < frames; ++frame)
        if (cycle < (frames == 8 ? eight[frame] : four[frame]))
            return frame;
    return frames - 1;
}
struct Foot
{
    float forward = 0, lift = 0;
    bool contact = true;
};
inline Foot FootAt(float cycle, float stride)
{
    float t = cycle - std::floor(cycle);
    if (t < .6f)
        return {stride * (.3f - t), 0, true};
    float u = (t - .6f) / .4f;
    return {stride * (-.3f + .6f * u * u * (3 - 2 * u)), .12f * std::sin(3.14159265f * u), false};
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
    if (WalkFrame(0, 1.6f, 8) != 0 || WalkFrame(.8f, 1.6f, 8) != 4 || WalkFrame(1.6f, 1.6f, 8) != 0 ||
        WalkFrame(.45f, .9f, 4) != 2)
        return false;
    for (int frame = 0; frame < 8; ++frame)
        if (WalkFrame((frame + .6f) * 1.6f / 8, 1.6f, 8) != frame)
            return false;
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
        std::abs(std::remainder(phase - .25f, .5f)) > .001f || Facing(1, .99f, 0) != 0 ||
        Facing(-.99f, 1, 1) != 1 || Facing(-1, 1, 0) != 1)
        return false;
    for (int i = 0; i <= 50; ++i)
    {
        float t = i * .01f;
        auto foot = FootAt(t, 1.6f);
        if (!foot.contact || std::abs(foot.forward + t * 1.6f - .48f) > .0001f)
            return false;
    }
    if (FootAt(.25f, 1.6f).lift != 0 || FootAt(.75f, 1.6f).lift <= 0)
        return false;
    report += "PASS: alternating left/right stance and swing; stance foot cancels root travel.\n";
    report += "PASS: distance-driven gait settles at a passing pose; facing hysteresis holds diagonals.\n";
    return true;
}
} // namespace CharacterMotion
