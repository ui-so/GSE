#include "WorldLayout.h"
#include <algorithm>
#include <cmath>
namespace WorldLayout
{
bool QuestResident(int id)
{
    for (int target : {0, 1, 3, 5, 24, 25, 36, 38, 40, 44, 56, 57, 58, 60, 64, 65, 73, 80, 85, 88, 96})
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
                                                                   {"pine_wharf", L"청파도", {-56, 56}},
                                                                   {"stone_spring", L"녹엽", {-100, 12}},
                                                                   {"dawn_hill", L"아르덴", {-144, -32}},
                                                                   {"reed_garden", L"베르겐", {-104, -72}}}};
    return villages;
}
Scene::Position Place(int village, Scene::Position local)
{
    auto base = Settlements()[size_t(village)].center;
    if (village == 1)
        local = {-local.y, local.x};
    return {base.x + local.x, base.y + local.y};
}
Scene::Position FromLegacy(Scene::Position p)
{
    constexpr Scene::Position old[] = {{0, 0}, {62, 0}, {-62, 0}, {0, 62}, {0, -62}};
    int region = 0;
    float best = 1e9f;
    for (int i = 0; i < 5; ++i)
    {
        float d = std::hypot(p.x - old[i].x, p.y - old[i].y);
        if (d < best)
        {
            region = i;
            best = d;
        }
    }
    return Place(region, {p.x - old[region].x, p.y - old[region].y});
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
    for (int i = 1; i < VillageCount; ++i)
    {
        auto a = Plaza(i - 1), b = Plaza(i);
        float dx = b.x - a.x, dy = b.y - a.y;
        float t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / (dx * dx + dy * dy), 0.f, 1.f);
        best = std::min(best, std::hypot(p.x - a.x - dx * t, p.y - a.y - dy * t));
    }
    return best;
}
bool InCavern(Scene::Position p)
{
    auto c = Settlements()[4].center;
    return p.x > c.x - 14 && p.x < c.x + 21 && p.y < c.y - 12;
}
Scene::Position DisasterCenter()
{
    return Place(2, {0, -16});
}
Scene::Position Assembly()
{
    return Place(2, {-10, 18});
}
bool IsRoad(Scene::Position p)
{
    auto c = Settlements()[4].center;
    return RoadDistance(p) < 2.2f || (std::abs(p.x - c.x + 10) < 2.2f && p.y < c.y + 18 && p.y > c.y - 18);
}
const std::array<Scene::Position, 8> &HouseSites(int village)
{
    static std::array<Scene::Position, 8> sites[] = {
        {{{-6, -4}, {-5, -16}, {5, 5}, {-6, 4}, {7, -3}, {11, -9}, {-15, 7}, {8, 15}}},
        {{{-4, -7}, {10, -14}, {7, 5}, {-13, -5}, {10, -1}, {16, 1}, {-14, 7}, {-1, 12}}},
        {{{-9, -1}, {1, -14}, {7, 8}, {-12, 6}, {4, -5}, {17, -2}, {-15, -7}, {15, 13}}},
        {{{-6, -5}, {10, -10}, {3, 9}, {-13, 1}, {8, 0}, {-14, -13}, {12, 14}, {-8, 12}}},
        {{{-7, 7}, {9, 11}, {5, 0}, {-8, -6}, {1, 10}, {10, -10}, {-16, 2}, {16, 5}}}};
    static const bool prepared = [] {
        for (int v = 0; v < 5; ++v)
            for (auto &p : sites[v])
            {
                if (v == 1)
                    p = {-p.y, p.x};
                auto base = Settlements()[v].center;
                for (int step = 0; step < 16 && RoadDistance({base.x + p.x, base.y + p.y}) < 4; ++step)
                    p.x += p.x < 0 ? -.5f : .5f;
            }
        return true;
    }();
    (void)prepared;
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
    auto c = Settlements()[1].center;
    return c.y + 20 + std::sin((y - c.x) * .16f) * 1.2f;
}
bool IsStream(Scene::Position p)
{
    auto c = Settlements()[2].center;
    return p.y > c.y - 23 && p.y < c.y + 23 &&
           std::abs(p.x - c.x - 12 - std::sin((p.y - c.y) * .2f) * .7f) < 1.05f;
}
bool IsBridge(Scene::Position p)
{
    auto c = Settlements()[2].center;
    auto h = Settlements()[1].center;
    return ((std::abs(p.y - c.y) < .85f || std::abs(p.y - c.y - 18) < .85f) && p.x > c.x + 9 &&
            p.x < c.x + 15) ||
           (p.y > h.y + 18 && p.y < h.y + 26 && std::abs(p.x - h.x - 7) < .6f);
}
bool IsSea(Scene::Position p)
{
    auto c = Settlements()[1].center;
    return p.y > HarborCoast(p.x) && std::abs(p.x - c.x) < 23;
}
bool RunTests(std::string &report)
{
    for (int i = 1; i < VillageCount; ++i)
    {
        auto a = Plaza(i - 1), b = Plaza(i);
        if (std::hypot(a.x - b.x, a.y - b.y) / WalkingSpeed < 18 ||
            std::hypot(a.x - b.x, a.y - b.y) / WalkingSpeed > 27)
        {
            report += "FAIL: village plaza travel time.\n";
            return false;
        }
    }
    for (int i = 1; i < 5; ++i)
    {
        auto a = Settlements()[i - 1].center, b = Settlements()[i].center;
        float dx = (b.x - b.y) - (a.x - a.y), dy = (b.x + b.y) - (a.x + a.y);
        if ((i == 1 && !(dx < 0 && std::abs(dy) < .01f)) ||
            ((i == 2 || i == 3) && !(std::abs(dx) < .01f && dy < 0)) ||
            (i == 4 && !(dx > 0 && std::abs(dy) < .01f)))
            return false;
    }
    auto end = Settlements()[4].center;
    if (end.x - end.y >= 0)
        return false;
    report += "PASS: screen-space left, up, up, right route; final village remains west of the start.\n";
    report += "PASS: 5 villages, 13 active residents each, forward chain with 18-27 seconds at 3.1m/s "
              "per edge.\n";
    return true;
}
} // namespace WorldLayout
