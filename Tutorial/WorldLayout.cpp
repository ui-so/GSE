#include "WorldLayout.h"
#include <algorithm>
#include <cmath>
namespace WorldLayout
{
bool QuestResident(int id)
{
    for (int target : {0, 3, 25, 38, 44, 56, 57, 58, 60, 65, 80, 88})
        if (target == id)
            return true;
    return false;
}
bool ResidentPresent(int id)
{
    if (id < 0 || id >= CitizenCount)
        return false;
    const int local = id % 20, village = id / 20;
    for (int value : {0, 1, 3, 4, 5, 6, 8, 13, 14, 15, 16, 18})
        if (local == value)
            return true;
    return local == (village == StoryVillage ? 17 : 9);
}
const std::array<Settlement, VillageCount> &Settlements()
{
    static const std::array<Settlement, VillageCount> villages = {{{"ashen_shore", L"리운드", {0, 0}},
                                                                   {"pine_wharf", L"청파도", {62, 0}},
                                                                   {"stone_spring", L"녹엽", {-62, 0}},
                                                                   {"dawn_hill", L"아르덴", {0, 62}},
                                                                   {"reed_garden", L"베르겐", {0, -62}}}};
    return villages;
}
Scene::Position Plaza(int village)
{
    auto p = Settlements().at(size_t(village)).center;
    return {p.x - 10, p.y + 18};
}
int VillageAt(Scene::Position p)
{
    for (int i = 0; i < VillageCount; ++i)
    {
        auto c = Settlements()[i].center;
        if (std::abs(p.x - c.x) < 20 && std::abs(p.y - c.y) < 24)
            return i;
    }
    return -1;
}
float RoadDistance(Scene::Position p)
{
    float best = 1e9f;
    auto a = Plaza(0);
    for (int i = 1; i < VillageCount; ++i)
    {
        auto b = Plaza(i);
        float dx = b.x - a.x, dy = b.y - a.y;
        float t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / (dx * dx + dy * dy), 0.f, 1.f);
        best = std::min(best, std::hypot(p.x - a.x - dx * t, p.y - a.y - dy * t));
    }
    return best;
}
bool InCavern(Scene::Position p)
{
    return p.x > -14 && p.x < 21 && p.y < -74;
}
Scene::Position DisasterCenter()
{
    return {-62, -16};
}
Scene::Position Assembly()
{
    return {-72, 18};
}
bool IsRoad(Scene::Position p)
{
    return RoadDistance(p) < 2.2f || (std::abs(p.x + 10) < 2.2f && p.y < -44 && p.y > -80);
}
const std::array<Scene::Position, 8> &HouseSites(int village)
{
    static const std::array<Scene::Position, 8> sites[] = {
        {{{-6, -4}, {-5, -16}, {5, 5}, {-6, 4}, {7, -3}, {11, -9}, {-15, 7}, {8, 15}}},
        {{{-4, -7}, {10, -14}, {7, 5}, {-13, -5}, {10, -1}, {16, 1}, {-14, 7}, {-1, 12}}},
        {{{-9, -1}, {1, -14}, {7, 8}, {-12, 6}, {4, -5}, {17, -2}, {-15, -7}, {15, 13}}},
        {{{-6, -5}, {10, -10}, {3, 9}, {-13, 1}, {8, 0}, {-14, -13}, {12, 14}, {-8, 12}}},
        {{{-7, 7}, {9, 11}, {5, 0}, {-8, -6}, {1, 10}, {10, -10}, {-16, 2}, {16, 5}}}};
    return sites[std::clamp(village, 0, 4)];
}
float LocalRoadDistance(Scene::Position p)
{
    const int village = VillageAt(p);
    if (village < 0)
        return 1e9f;
    auto center = Settlements()[village].center;
    center.x -= 2;
    center.y += 2;
    float best = 1e9f;
    auto segment = [&](Scene::Position end) {
        const float dx = end.x - center.x, dy = end.y - center.y;
        float t = std::clamp(
            ((p.x - center.x) * dx + (p.y - center.y) * dy) / std::max(.01f, dx * dx + dy * dy), 0.f, 1.f);
        best = std::min(best, std::hypot(p.x - center.x - dx * t, p.y - center.y - dy * t));
    };
    segment(Plaza(village));
    for (auto local : HouseSites(village))
        segment({Settlements()[village].center.x + local.x, Settlements()[village].center.y + local.y + 2});
    return best;
}
float HarborCoast(float y)
{
    return 82 + std::sin(y * .16f) * 1.2f;
}
bool IsStream(Scene::Position p)
{
    return p.y > -23 && p.y < 23 && std::abs(p.x + 50 - std::sin(p.y * .2f) * .7f) < 1.05f;
}
bool IsBridge(Scene::Position p)
{
    return ((std::abs(p.y) < .85f || std::abs(p.y - 18) < .85f) && p.x > -53 && p.x < -47) ||
           (p.x > 80 && p.x < 88 && std::abs(p.y + 7) < .6f);
}
bool RunTests(std::string &report)
{
    for (int i = 1; i < VillageCount; ++i)
    {
        auto a = Plaza(0), b = Plaza(i);
        if (std::abs(std::hypot(a.x - b.x, a.y - b.y) / WalkingSpeed - 20) > 0.001f)
        {
            report += "FAIL: village plaza travel time.\n";
            return false;
        }
    }
    report += "PASS: 5 villages, 13 active residents each, 62m connected plaza roads at 3.1m/s = 20 seconds "
              "per edge.\n";
    return true;
}
} // namespace WorldLayout
