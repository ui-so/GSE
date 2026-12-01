#pragma once
#include <string>
namespace SettlementArt
{
enum class Prop
{
    Gate,
    ShrineTree,
    Windmill,
    Dock,
    Lighthouse,
    Market,
    Crates,
    Flowers,
    OreCart,
    Pine,
    Cliff,
    Bridge,
    CrystalRing,
    Banner,
    Fountain,
    Crops,
    Boat,
    Wall,
    Count
};
void Initialize();
void Building(int region, int role, float x, float y, bool frozen);
bool BuildingHidesNpc(int region, int role, float offsetX, float offsetY);
void Decoration(Prop prop, int region, float x, float y, float scale, float time, bool frozen,
                float opacity = 1);
bool RunTests(std::string &report);
} // namespace SettlementArt
