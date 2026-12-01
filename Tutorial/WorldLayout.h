#pragma once
#include "SceneGraph.h"
#include <array>
#include <string>
namespace WorldLayout
{
constexpr int VillageCount = 5, ResidentsPerVillage = 20, CitizenCount = 100, MonsterCount = 100;
constexpr int ActiveResidentsPerVillage = 13, ActiveCitizenCount = 65;
bool ResidentPresent(int id);
bool QuestResident(int id);
constexpr int MapWidth = 249, MapHeight = 249;
constexpr float MinX = -188.5f, MaxX = 60.5f, MinY = -124.5f, MaxY = 124.5f;
constexpr float WalkingSpeed = 3.1f, VillageSpacing = 62.f, RespawnSeconds = 3.f;
constexpr int Mara = 0, Baker = 1, Merchant = 5, Cleric = 16, Mother = 17, Child = 18, Keeper = 19;
constexpr int StoryVillage = 2;
constexpr int StoryMother = 57, StoryChild = 58;
bool InCavern(Scene::Position p);
Scene::Position DisasterCenter();
Scene::Position Assembly();
struct Settlement
{
    const char *id;
    const wchar_t *name;
    Scene::Position center;
};
const std::array<Settlement, VillageCount> &Settlements();
Scene::Position Place(int village, Scene::Position local);
Scene::Position FromLegacy(Scene::Position position);
bool IsSea(Scene::Position position);
Scene::Position Plaza(int village);
int VillageAt(Scene::Position position);
float RoadDistance(Scene::Position position);
bool IsRoad(Scene::Position position);
bool IsStream(Scene::Position position);
bool IsBridge(Scene::Position position);
float HarborCoast(float y);
const std::array<Scene::Position, 8> &HouseSites(int village);
float LocalRoadDistance(Scene::Position position);
bool RunTests(std::string &report);
} // namespace WorldLayout
