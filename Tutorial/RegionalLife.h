#pragma once
#include "WorldLayout.h"
#include <array>
#include <string>
namespace RegionalLife
{
enum class Routine
{
    Host,
    Craft,
    Vendor,
    Patrol,
    Gather,
    Play,
    Reflect,
    Carry,
    Courier
};
struct Resident
{
    std::wstring name, role, biography;
    std::array<std::wstring, 3> lines;
    Routine routine = Routine::Host;
    float speed = 1, patience = 5;
    int appearance = 0;
};
const Resident &Get(int village, int local);
Scene::Position Destination(int village, int local, Scene::Position home, int visit);
const wchar_t *Activity(Routine routine, bool walking);
bool RunTests(std::string &report);
} // namespace RegionalLife
