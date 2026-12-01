#pragma once
#include "WorldLayout.h"
#include <algorithm>
#include <cmath>
#include <string>
namespace SurfaceTransitions
{
inline float Smooth(float low, float high, float value)
{
    float t = std::clamp((value - low) / (high - low), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
inline float EdgeNoise(float x, float y)
{
    return std::sin(x * .19f + std::sin(y * .13f)) * 1.5f + std::sin(y * .27f + x * .09f);
}
struct Sample
{
    float snow = 0, canyon = 0, forest = 0, paving = 0, path = 0, vegetation = 1;
};
inline Sample At(Scene::Position p)
{
    Sample result;
    for (int i = 0; i < WorldLayout::VillageCount; ++i)
    {
        auto base = WorldLayout::Settlements()[i].center;
        float dx = p.x - base.x, dy = p.y - base.y;
        float radius = std::hypot(dx, dy * .86f) + EdgeNoise(p.x, p.y);
        float influence = 1 - Smooth(17, 40, radius);
        if (i == 4)
            result.snow = influence;
        if (i == 3)
            result.canyon = influence;
        if (i == 2)
            result.forest = influence;
        float plaza = std::hypot(dx + 2, dy - 2) + EdgeNoise(p.x, p.y) * .35f;
        result.paving = std::max(result.paving, 1 - Smooth(6.5f, 11.5f, plaza));
        result.vegetation = std::min(result.vegetation, Smooth(19, 34, radius));
    }
    float road = std::min(WorldLayout::RoadDistance(p), WorldLayout::LocalRoadDistance(p));
    // The original lake approach remains connected, with a feathered verge.
    float lx = std::clamp(p.x, 0.f, 14.f);
    road = std::min(road, std::hypot(p.x - lx, p.y + 5));
    result.path = 1 - Smooth(1.0f, 2.5f, road + EdgeNoise(p.x, p.y) * .15f);
    return result;
}
inline bool RunTests(std::string &report)
{
    int blended = 0;
    for (int x = int(WorldLayout::MinX) + 2; x <= int(WorldLayout::MaxX) - 2; ++x)
        for (int y = int(WorldLayout::MinY) + 2; y <= int(WorldLayout::MaxY) - 2; ++y)
        {
            auto a = At({float(x), float(y)}), b = At({x + .02f, float(y)});
            if (a.snow < 0 || a.snow > 1 || a.canyon < 0 || a.canyon > 1 ||
                std::abs(a.snow - b.snow) > .01f || std::abs(a.canyon - b.canyon) > .01f)
                return false;
            blended += a.snow > .05f && a.snow < .95f;
        }
    if (blended < 500 || At(WorldLayout::Settlements()[4].center).snow < .99f ||
        At(WorldLayout::Settlements()[3].center).canyon < .99f)
        return false;
    report += "PASS: continuous biome weights across former rectangular village boundaries, broad feathered "
              "verges.\n";
    return true;
}
} // namespace SurfaceTransitions
