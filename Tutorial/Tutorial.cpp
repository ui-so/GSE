#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <fstream>
#include <windows.h>
#include <gl/GL.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "DrawStats.h"
#include "RenderBatch.h"
#include "Profiler.h"
#include "Monitor.h"
#include "Journey.h"
#include "RegionalLife.h"
#include "SettlementArt.h"
#include "JournalArt.h"
#include "TerrainBatch.h"
#include <map>
#include <queue>
#include <string>
#include <vector>
#include "Visuals.h"
#include "FirstLevel.h"
#include "Village.h"
#include "LevelView.h"
#include "AssetCache.h"
#include "SceneModels.h"
#include "Isometric.h"
#include "CharacterMotion.h"
#include "SpriteMotion.h"
#include "SurfaceTransitions.h"
#include "SceneRender.h"

#undef NDEBUG
#include <cassert>
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
struct V
{
    float x, y;
    V operator+(V b) const
    {
        return {x + b.x, y + b.y};
    }
    V operator-(V b) const
    {
        return {x - b.x, y - b.y};
    }
    V operator*(float s) const
    {
        return {x * s, y * s};
    }
};
V Relocate(V p)
{
    auto q = WorldLayout::FromLegacy({p.x, p.y});
    return {q.x, q.y};
}

struct C
{
    float r, g, b, a = 1;
};
float length(V v)
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}
const C ink{.76f, .8f, .75f}, gold{.88f, .70f, .39f}, teal{.36f, .83f, .79f};
int width = 1280, height = 800;
float elapsed = 0, worldTime = 0;
bool keys[GLFW_KEY_LAST + 1]{}, paused = false, active = true, running = true, finished = false;
V camera{0, 2};
Scene::SceneGraph tutorialScene;
Scene::ActorId tutorialPlayer = 0, terrainActor = 0, particlesActor = 0, markerActor = 0, hudActor = 0;
Scene::ActorId sceneryGroup = 0, characterGroup = 0;
Scene::ActorId npcActors[Village::CitizenCount]{}, seedActor = 0, shrineActor = 0;
V ActorPosition(Scene::ActorId id)
{
    auto actor = tutorialScene.Find(id);
    auto p = actor ? actor->GetWorldPosition() : Scene::Position{};
    return {p.x, p.y};
}
bool ActorVisible(Scene::ActorId id)
{
    auto actor = tutorialScene.Find(id);
    return actor && actor->IsVisibleInHierarchy();
}
bool ActorActive(Scene::ActorId id)
{
    auto actor = tutorialScene.Find(id);
    return actor && actor->IsActiveInHierarchy();
}
V PlayerPosition()
{
    return ActorPosition(tutorialPlayer);
}
void SetPlayerPosition(V p)
{
    if (auto actor = tutorialScene.Find(tutorialPlayer))
        actor->SetWorldPosition({p.x, p.y});
}
constexpr int NPC_COUNT = Village::CitizenCount;
constexpr float MIN_X = Village::MinX, MAX_X = Village::MaxX, MIN_Y = Village::MinY, MAX_Y = Village::MaxY;
int facing = 0;
CharacterMotion::Gait heroGait;
SpriteMotion::State heroSpriteMotion;
float actionTime = 0;
bool moving = false, postEnabled = true;
HDC dc;
bool iconified = false;
std::wstring speaker, dialog;
std::vector<std::wstring> dialogPages;
size_t dialogPage = 0;
FirstLevel::World firstWorld;
bool firstLevelMode = false;
Village::World villageWorld;
Scene::Position villageFacing{.7071f, .7071f};
Journey::Quest journey;
bool journalOpen = false;
int journalPage = 0;
Scene::ActorId journalActor = 0, assemblyActor = 0, exitActor = 0;
int talkingNpc = -1;
int frozenTerrainStep = -1;
int validationExit = 0;
bool scenarioMonitoring = false;
bool graphicsReady = false, captureSketch = false;
float heroStride = 0;
std::array<Scene::ActorId, 4> crystalActors{};
Scene::ActorId caveActor = 0;
void draw();
void SyncStoryObjects()
{
    for (int i = 0; i < 4; ++i)
        if (auto actor = tutorialScene.Find(crystalActors[size_t(i)]))
        {
            const bool visible = journey.Cavern() && !journey.Terminal() && journey.CrystalHealth(i) > 0;
            if (actor->IsEnabled() != visible)
                actor->SetEnabled(visible);
        }
}
void PublishMonitoring();
constexpr int ForestWaystoneType = 10;
struct Object
{
    Scene::ActorId actor;
    int type;
    float scale;
    int id;
    Object(V position, int objectType, float objectScale, int dataIndex);
};
std::vector<Object> objects;
struct NpcBuilding
{
    Scene::ActorId actor;
    int region, role;
    V position;
    bool active = true;
};
std::vector<NpcBuilding> npcBuildings;
std::map<std::pair<int, int>, Scene::ActorId> tutorialChunks;
Object::Object(V position, int objectType, float objectScale, int dataIndex)
    : type(objectType), scale(objectScale), id(dataIndex)
{
    const Scene::Kind kinds[] = {Scene::Kind::Tree,       Scene::Kind::House,     Scene::Kind::Npc,
                                 Scene::Kind::Well,       Scene::Kind::Shrine,    Scene::Kind::Seed,
                                 Scene::Kind::Player,     Scene::Kind::Brazier,   Scene::Kind::Wildlife,
                                 Scene::Kind::Decoration, Scene::Kind::Decoration};
    auto parent = type == 2 || type == 6 || type == 8 ? characterGroup : sceneryGroup;
    if (type == 0 || type == 1 || type == 9 || type == ForestWaystoneType)
    {
        auto key = std::make_pair(int(std::floor(position.x / 16)), int(std::floor(position.y / 16)));
        auto &chunk = tutorialChunks[key];
        if (!chunk)
            chunk = tutorialScene.Create("SpatialChunk", Scene::Kind::Group, sceneryGroup).GetId();
        parent = chunk;
    }
    auto &node = tutorialScene.Create("TutorialObject", kinds[type], parent);
    actor = node.GetId();
    node.SetWorldPosition({position.x, position.y});
    node.SetDataIndex(int(objects.size()));
    if (type == 1)
        npcBuildings.push_back(
            {actor, std::max(0, WorldLayout::VillageAt({position.x, position.y})), id, position, true});
    if (type == 2)
        npcActors[id] = actor;
    if (type == 4)
        shrineActor = actor;
    if (type == 5)
        seedActor = actor;
    if (type == 6)
        tutorialPlayer = actor;
    if (type == 7)
    {
        auto &flame = tutorialScene.Create("Flame", Scene::Kind::Flame, actor);
        flame.SetDataIndex(int(objects.size()));
        flame.SetLocalElevation(8 * objectScale);
    }
}
struct NPC
{
    V p;
    std::wstring name;
    std::wstring line;
    C color;
};
const NPC npcTemplates[] = {
    {{-1, 0},
     L"의뢰 중개인 · 마라",
     L"일거리를 찾는다면 잘 왔어. 숲길 정리부터 보급품 배달까지, 오늘도 사람 사는 일은 계속되지.",
     {.40f, .48f, .48f}},
    {{3, 2},
     L"빵 굽는 오렌",
     L"빵이 돌처럼 굳었어. 늑대가 오면 던져. 먹이는 건 권하지 않아.",
     {.67f, .43f, .26f}},
    {{-3, 4}, L"우물지기", L"숲의 씨앗이 밤에도 빛난대. 등불 기름값은 좀 내려가려나.", {.37f, .48f, .37f}},
    {{4, -1},
     L"수습 약초사",
     L"살아 있는 건 모두 숨을 쉴까? 씨앗에 귀를 대 봤는데… 아직 모르겠어.",
     {.42f, .53f, .39f}},
    {{-4, -2},
     L"늙은 파수꾼",
     L"동쪽 호수에는 길이 있어. 물속으로 들어가지는 마. 밤에는 깊이를 알 수 없거든.",
     {.43f, .42f, .51f}},
    {{1, 5}, L"여행 상인", L"불멸의 양말! 구멍은 나지만, 영수증은 영원히 남습니다.", {.58f, .39f, .40f}},
    {{-5, 2}, L"마을 아이", L"엄마는 별이 된대. 그런데 흐린 날에는 어디서 쉬는 걸까?", {.47f, .53f, .62f}},
    {{2, -4},
     L"종지기",
     L"종은 돌아오라는 소리가 아니야. 우리가 아직 기억한다는 소리지.",
     {.46f, .44f, .33f}},
    {{-7, 0},
     L"대장장이 단",
     L"칼보다 경첩을 더 많이 고치는 날이 좋은 날이지. 오늘도 좋은 날이야.",
     {.5f, .3f, .2f}},
    {{-3, -5},
     L"묘지기 연",
     L"무덤 곁에 꽃을 심어. 흙 아래의 삶과 흙 위의 삶을 함께 돌보는 거야.",
     {.3f, .4f, .3f}},
    {{6, -3}, L"목수 미르", L"다리를 오래 쓰려면 나무를 잘 알아야 해. 사람도 그럴까?", {.5f, .4f, .3f}},
    {{-7, 5}, L"재봉사 소란", L"망토 수선은 공짜. 하지만 유령에게 빌려준 옷은 직접 찾아와.", {.5f, .3f, .5f}},
    {{4, 8},
     L"양봉가",
     L"벌은 여왕을 잃으면 새 여왕을 키워. 슬픔이 없는 건지, 살아야 해서인지.",
     {.6f, .5f, .2f}},
    {{-2, 8}, L"수습 사제", L"기도문은 외웠는데 위로하는 말은 아직 배우는 중이야.", {.4f, .4f, .5f}},
    {{8, -6}, L"호수의 어부", L"물 위의 빛을 따라가지 마. 물고기도 그 빛을 피하더군.", {.3f, .4f, .5f}},
    {{-8, -7},
     L"숲지기",
     L"숲에는 사슴과 토끼, 멧돼지가 있어. 가까이 가면 놀라니 거리를 두고 지켜봐.",
     {.3f, .5f, .3f}},
    {{-12, 0},
     L"잡화상 · 루카",
     L"고장 난 나침반도 팔지. 항상 같은 곳을 가리켜서 믿음직해.",
     {.6f, .4f, .2f}},
    {{0, 10},
     L"성직자 · 세라",
     L"죽음을 되돌릴 수는 없어요. 살아 있는 사람의 손은 잡아 줄 수 있지요.",
     {.6f, .6f, .7f}},
    {{-12, 4}, L"행상 · 니코", L"짐은 싸 두었지만 이웃이 떠나기 전에는 나도 떠나지 않겠소.", {.6f, .5f, .2f}},
    {{8, 10}, L"어머니 · 엘린", L"리오가 파란 꽃을 꺾으러 갔어요. 그 애부터 찾아야 해요.", {.6f, .3f, .4f}},
    {{6, 10},
     L"꽃을 좋아하는 리오",
     L"이 꽃도 내일이면 색을 잃을까? 그림에는 파랗게 남겨 줘.",
     {.3f, .4f, .7f}},
    {{0, 18}, L"운송인 · 토르", L"수레에 사람부터 태우자. 짐은 나중 일이야.", {.5f, .4f, .3f}},
    {{-8, 18}, L"농부 · 베른", L"밭을 떠나도 올해 씨앗 한 줌은 가져갈 거야.", {.4f, .5f, .2f}},
    {{-20, 0}, L"숲 간호인 · 린", L"다친 이가 있으면 남쪽 집결지로 데려와 줘.", {.3f, .5f, .4f}},
    {{1, -16},
     L"묘목지기 · 하온",
     L"이 나무는 내 가족이 심었어. 마지막까지 옆에 있고 싶어.",
     {.4f, .5f, .3f}},
    {{12, 4},
     L"제빵 수습 · 미나",
     L"스승님은 마지막 반죽까지 굽겠대. 오늘 빵값은 안 받을 거야.",
     {.6f, .4f, .3f}},
    {{-4, 12}, L"수도자 · 에다", L"기도보다 담요가 먼저 필요한 날도 있지요.", {.5f, .5f, .6f}},
    {{-12, -4},
     L"염색 장인 · 모아",
     L"내 손의 물감은 씻기지 않는데 저 나무의 색은 사라지는구나.",
     {.6f, .3f, .6f}},
    {{-8, -10},
     L"기록 보관인 · 이안",
     L"날짜보다 이름을 적어 줘. 이곳에 누가 살았는지 남도록.",
     {.4f, .4f, .5f}},
    {{12, 0},
     L"물감 상인 · 오즈",
     L"파란 물감이 귀해. 하늘을 먼저 그리면 외상은 생각해 보지.",
     {.3f, .4f, .7f}},
    {{0, -20}, L"약초꾼 · 세린", L"잎맥이 멈췄어. 시든 것이 아니라 시간이 멎은 것 같아.", {.3f, .6f, .3f}},
    {{-20, 8}, L"경비병 · 로크", L"외곽 짐승은 마을까지 쫓아오지 못하게 하겠소.", {.4f, .4f, .5f}},
    {{24, -5}, L"어부 · 니아", L"호수가 흐르는 동안에는 물소리를 기억하고 싶어.", {.3f, .5f, .6f}},
    {{-12, 8}, L"산파 · 로엔", L"새 생명이 온 집부터 챙기고 떠나야지.", {.5f, .5f, .3f}},
    {{20, 18}, L"목동 · 파즈", L"염소보다 내 길 찾기가 더 나빠. 오늘은 녀석을 따라갈래.", {.4f, .5f, .3f}},
    {{4, 14}, L"주점 주인 · 도란", L"마지막 잔은 무료야. 잔까지 가져가지는 말고.", {.6f, .4f, .3f}}};

std::vector<NPC> npcs;
void BuildRegionalRoster()
{
    npcs.clear();
    constexpr int selection[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 24};
    for (int village = 0; village < WorldLayout::VillageCount; ++village)
        for (int local = 0; local < WorldLayout::ResidentsPerVillage; ++local)
        {
            NPC npc = npcTemplates[selection[local]];
            auto placed = WorldLayout::Place(village, {npc.p.x, npc.p.y});
            npc.p = {placed.x, placed.y};
            if (local == 14 || local == 15)
            {
                auto plaza = WorldLayout::Plaza(village);
                npc.p = {plaza.x + (local == 14 ? -1.f : 1.f), plaza.y};
            }
            const auto &profile = RegionalLife::Get(village, local);
            npc.name = profile.role + L" · " + profile.name;
            npc.line = profile.biography;
            npcs.push_back(std::move(npc));
        }
    const std::pair<int, const wchar_t *> cast[] = {
        {0, L"여관 주인 · 마렌"},        {3, L"늙은 어부 · 오르벤"}, {25, L"장신구 제작자 · 리네"},
        {38, L"견습 선원 · 테오"},       {57, L"약초사 · 에르나"},   {58, L"미엘"},
        {60, L"고문헌 수집가 · 엘리안"}, {65, L"상인 · 바르크"},     {80, L"광부 · 로한"},
        {88, L"대장장이 · 노아"}};
    for (const auto &role : cast)
    {
        npcs[role.first].name = role.second;
        npcs[role.first].line = RegionalLife::Get(role.first / 20, role.first % 20).biography;
    }
    npcs[0].p = Relocate({-6, -1.5f});
    npcs[25].p = Relocate({68, 7});
    npcs[38].p = Relocate({79, -7});
    npcs[56].p = Relocate({-69, 19.5f});
    npcs[60].p = Relocate({10, 54.2f});
    npcs[65].p = Relocate({7, 73});
    npcs[80].p = Relocate({-7, -73});
    npcs[88].p = Relocate({-8, -66});
    npcs[44].p = Relocate({-60, -7});
    npcs[57].p = Relocate({-62, -16});
    npcs[58].p = Relocate({-69, -11});
}

V seed{0, -13}, shrine{10, -5};
bool desaturatedGeometry = false;
void color(C c)
{
    if (desaturatedGeometry)
        c.r = c.g = c.b = c.r * .299f + c.g * .587f + c.b * .114f;
    RenderBatch::Color4f(c.r, c.g, c.b, c.a);
}
void poly(std::initializer_list<V> vs, C c)
{
    color(c);
    RenderBatch::Begin(GL_POLYGON);
    for (auto v : vs)
        RenderBatch::Vertex2f(v.x, v.y);
    RenderBatch::End();
}
void rect(float x, float y, float w, float h, C c)
{
    poly({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, c);
}
void ellipse(V p, float rx, float ry, C c)
{
    color(c);
    RenderBatch::Begin(GL_TRIANGLE_FAN);
    RenderBatch::Vertex2f(p.x, p.y);
    for (int i = 0; i <= 48; i++)
    {
        float a = i * 6.2831853f / 48;
        RenderBatch::Vertex2f(p.x + cosf(a) * rx, p.y + sinf(a) * ry);
    }
    RenderBatch::End();
}
void line(V a, V b, C c, float w = 1)
{
    color(c);
    RenderBatch::LineWidth(w);
    RenderBatch::Begin(GL_LINES);
    RenderBatch::Vertex2f(a.x, a.y);
    RenderBatch::Vertex2f(b.x, b.y);
    RenderBatch::End();
    RenderBatch::LineWidth(1);
}
V project(V p, float z = 0)
{
    V d = p - camera;
    const auto offset = Isometric::Project(d.x, d.y, z);
    return {width * .5f + offset.x, height * .53f + offset.y};
}
void text(float x, float y, const std::wstring &s, C c = ink)
{
    color(c);
    RenderBatch::Text(dc, x, y, s);
}
void LevelText(float x, float y, const std::wstring &content, float r, float g, float b)
{
    text(x, y, content, {r, g, b});
}
void wrapped(float x, float y, const std::wstring &s, int columns = 58)
{
    int row = 0;
    size_t start = 0;
    while (start < s.size())
    {
        size_t count = std::min(size_t(columns), s.size() - start);
        if (start + count < s.size())
        {
            const auto space = s.find_last_of(L" ", start + count);
            if (space != std::wstring::npos && space > start + size_t(columns / 2))
                count = space - start;
        }
        text(x, y + row++ * 28, s.substr(start, count));
        start += count;
        while (start < s.size() && s[start] == L' ')
            ++start;
    }
}

void glow(V p, float r, C c)
{
    if (desaturatedGeometry)
        c.r = c.g = c.b = c.r * .299f + c.g * .587f + c.b * .114f;
    Visuals::LightPool(p.x, p.y, r, .65f, c.r, c.g, c.b, c.a);
}
void tile(int x, int y, C c)
{
    poly({project({float(x), float(y)}), project({float(x + 1), float(y)}),
          project({float(x + 1), float(y + 1)}), project({float(x), float(y + 1)})},
         c);
}
float hash(int x, int y)
{
    unsigned n = unsigned(x) * 374761393u + unsigned(y) * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return (n & 65535) / 65535.f;
}
constexpr TerrainBatch::Lake VillageLake{16, -7, 5.5f, 8};
bool lake(V p)
{
    float x = (p.x - VillageLake.x) / VillageLake.radiusX, y = (p.y - VillageLake.y) / VillageLake.radiusY;
    return (x * x + y * y < 1 || WorldLayout::IsSea({p.x, p.y}) || WorldLayout::IsStream({p.x, p.y})) &&
           !WorldLayout::IsBridge({p.x, p.y});
}
struct CollisionShape
{
    V position;
    int type;
    float scale = 1;
};
std::map<std::pair<int, int>, std::vector<CollisionShape>> collisionGrid;
bool collisionGridReady = false;
void RebuildCollisionGrid()
{
    Profiler::Scope scope("collision_grid_rebuild");
    // Same Actor snapshot cadence as physical collision: no scene/parent traversal per path sample.
    for (auto &building : npcBuildings)
    {
        building.active = ActorActive(building.actor);
        if (building.active)
            building.position = ActorPosition(building.actor);
    }
    collisionGrid.clear();
    for (const auto &object : objects)
    {
        if (!ActorActive(object.actor))
            continue;
        int shapeType = object.type;
        if (object.type == 9)
        {
            const auto kind = SettlementArt::Prop(object.id % int(SettlementArt::Prop::Count));
            if (kind != SettlementArt::Prop::Market && kind != SettlementArt::Prop::Crates &&
                kind != SettlementArt::Prop::OreCart && kind != SettlementArt::Prop::Lighthouse &&
                kind != SettlementArt::Prop::Windmill && kind != SettlementArt::Prop::ShrineTree &&
                kind != SettlementArt::Prop::Fountain)
                continue;
            shapeType = 100 + int(kind);
        }
        else if (object.type != 0 && object.type != 1 && object.type != ForestWaystoneType)
            continue;
        V p = ActorPosition(object.actor);
        collisionGrid[{int(std::floor(p.x / 4)), int(std::floor(p.y / 4))}].push_back(
            {p, shapeType, object.scale});
    }
    collisionGridReady = true;
}
bool npcHidden(V p)
{
    Profiler::Add("npc_occlusion_queries");
    for (const auto &building : npcBuildings)
    {
        if (!building.active)
            continue;
        const V origin = building.position;
        if (std::abs(p.x - origin.x) > 14 || std::abs(p.y - origin.y) > 14)
            continue;
        const auto delta = Isometric::Project(p.x - origin.x, p.y - origin.y);
        if (SettlementArt::BuildingHidesNpc(building.region, building.role, delta.x, delta.y))
            return true;
    }
    return false;
}
bool blocked(V p)
{
    Profiler::Add("collision_queries");
    if (p.x < MIN_X || p.x > MAX_X || p.y < MIN_Y || p.y > MAX_Y || lake(p))
        return true;
    if (!collisionGridReady)
        RebuildCollisionGrid();
    int x = int(std::floor(p.x / 4)), y = int(std::floor(p.y / 4));
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
        {
            auto found = collisionGrid.find({x + dx, y + dy});
            if (found == collisionGrid.end())
                continue;
            for (const auto &shape : found->second)
            {
                Profiler::Add("collision_candidates_tested");
                if (shape.type >= 100)
                {
                    const auto kind = SettlementArt::Prop(shape.type - 100);
                    const float offsetX = (p.x - shape.position.x) / shape.scale,
                                offsetY = (p.y - shape.position.y) / shape.scale;
                    if (kind == SettlementArt::Prop::Fountain && offsetX * offsetX + offsetY * offsetY < 1.7f)
                        return true;
                    if (kind == SettlementArt::Prop::ShrineTree &&
                        offsetX * offsetX + offsetY * offsetY < .15f)
                        return true;
                    if (kind == SettlementArt::Prop::Market && std::abs(offsetX) < 1.1f && offsetY > -.7f &&
                        offsetY < .9f)
                        return true;
                    if ((kind == SettlementArt::Prop::Crates || kind == SettlementArt::Prop::OreCart) &&
                        offsetX > -.3f && offsetX < 1.7f && offsetY > -.3f && offsetY < 1.4f)
                        return true;
                    if ((kind == SettlementArt::Prop::Lighthouse || kind == SettlementArt::Prop::Windmill) &&
                        std::abs(offsetX) < .7f && std::abs(offsetY) < .65f)
                        return true;
                }
                if (shape.type == 1 && fabsf(p.x - shape.position.x) < 1.55f &&
                    fabsf(p.y - shape.position.y) < 1.45f)
                    return true;
                if (shape.type == 0 && length(p - shape.position) < .45f)
                    return true;
                if (shape.type == ForestWaystoneType && length(p - shape.position) < .85f * shape.scale)
                    return true;
            }
        }
    return false;
}
struct Beast
{
    Scene::ActorId actor;
    V home, velocity;
    int kind;
    float phase;
    bool fleeing = false;
};
std::vector<Beast> beasts;
void initWildlife()
{
    beasts.clear();
    for (int i = 0; i < 15; i++)
    {
        V p{i < 6    ? -12.f + float(i % 3) * 2.3f
            : i < 10 ? 8.f + float(i % 3) * 2
                     : -23.f + float(i % 4) * 2.5f,
            i < 6    ? -10.f - float(i / 3) * 3
            : i < 10 ? 10.f + float(i % 2) * 3
                     : 18.f + float(i % 3) * 3};
        for (int k = 0; k < 50 && blocked(p); k++)
            p = p + V{.35f, .27f};
        objects.push_back({p, 8, 1, i});
        beasts.push_back({objects.back().actor, p, {0, 0}, i % 3, float(i), false});
    }
}
void updateWildlife(float dt)
{
    Profiler::Scope scope("wildlife_simulation");
    tutorialScene.Update(dt);
    RebuildCollisionGrid();
    for (size_t i = 0; i < beasts.size(); i++)
    {
        auto &a = beasts[i];
        if (!ActorActive(a.actor) ||
            villageWorld.IsFrozen({ActorPosition(a.actor).x, ActorPosition(a.actor).y}))
            continue;
        a.phase += dt;
        a.fleeing = length(ActorPosition(a.actor) - PlayerPosition()) < 3.6f;
        V direction;
        if (a.fleeing)
            direction = ActorPosition(a.actor) - PlayerPosition();
        else if (length(ActorPosition(a.actor) - a.home) > 4)
            direction = a.home - ActorPosition(a.actor);
        else
            direction = {sinf(a.phase * .33f + float(i)), cosf(a.phase * .27f + float(i) * 2)};
        float speed = a.fleeing ? (a.kind == 1 ? 3.7f : 2.7f) : (.35f + .13f * a.kind);
        if (length(direction) > .01f)
            direction = direction * (speed / length(direction));
        a.velocity = {0, 0};
        V q = ActorPosition(a.actor) + V{direction.x * dt, 0};
        if (!blocked(q))
        {
            a.velocity.x = direction.x;
            tutorialScene.Find(a.actor)->SetWorldPosition({q.x, q.y});
        }
        q = ActorPosition(a.actor) + V{0, direction.y * dt};
        if (!blocked(q))
        {
            a.velocity.y = direction.y;
            tutorialScene.Find(a.actor)->SetWorldPosition({q.x, q.y});
        }
    }
}
void fire(V p, float size)
{
    SceneModels::Draw(SceneModels::Kind::Brazier, p.x, p.y, size);
}
void animal(V p, const Beast &a)
{
    Visuals::SoftShadow(p.x, p.y + 2, a.kind == 1 ? 14.f : 24.f, .35f, .65f);
    Visuals::Wildlife(p.x, p.y, a.kind, a.phase * (a.fleeing ? 12 : 6), a.velocity.x - a.velocity.y < 0,
                      desaturatedGeometry);
}
void initWorld()
{
    Profiler::Scope scope("tutorial_world_generate");
    collisionGridReady = false;
    frozenTerrainStep = -1;
    BuildRegionalRoster();
    tutorialScene.Clear();
    std::fill(std::begin(npcActors), std::end(npcActors), Scene::InvalidActor);
    tutorialChunks.clear();
    objects.clear();
    npcBuildings.clear();
    sceneryGroup = tutorialScene.Create("Scenery", Scene::Kind::Group).GetId();
    characterGroup = tutorialScene.Create("Characters", Scene::Kind::Group).GetId();
    auto &terrain = tutorialScene.Create("TerrainAndShore", Scene::Kind::Terrain, sceneryGroup);
    terrain.SetLayer(Scene::Layer::Ground);
    terrainActor = terrain.GetId();
    auto &particles = tutorialScene.Create("Atmosphere", Scene::Kind::Particles);
    particles.SetLayer(Scene::Layer::Effects);
    particlesActor = particles.GetId();
    auto &marker = tutorialScene.Create("Objective", Scene::Kind::Marker);
    marker.SetLayer(Scene::Layer::Effects);
    markerActor = marker.GetId();
    auto &hud = tutorialScene.Create("HUD", Scene::Kind::Hud);
    hud.SetLayer(Scene::Layer::Interface);
    hudActor = hud.GetId();
    auto &journal = tutorialScene.Create("TravelJournal", Scene::Kind::Hud);
    journal.SetLayer(Scene::Layer::Interface);
    journal.SetVisible(false);
    journalActor = journal.GetId();
    auto &assembly = tutorialScene.Create("AssemblyWaypoint", Scene::Kind::Marker, sceneryGroup);
    assembly.SetWorldPosition({0, 18});
    assembly.SetLayer(Scene::Layer::Effects);
    assemblyActor = assembly.GetId();
    auto &exit = tutorialScene.Create("SouthRoadWaypoint", Scene::Kind::Marker, sceneryGroup);
    exit.SetWorldPosition(WorldLayout::Plaza(1));
    exit.SetLayer(Scene::Layer::Effects);
    exitActor = exit.GetId();
    for (int village = 0; village < 5; ++village)
    {
        const auto base = WorldLayout::Settlements()[village].center;
        const auto &houses = WorldLayout::HouseSites(village);
        for (int i = 0; i < 8; ++i)
            objects.push_back({{base.x + houses[size_t(i)].x, base.y + houses[size_t(i)].y}, 1, 1, i});
    }
    for (int x = int(MIN_X) + 2; x <= int(MAX_X) - 2; x += 4)
        for (int y = int(MIN_Y) + 2; y <= int(MAX_Y) - 2; y += 4)
        {
            V p{float(x) + hash(x, y), float(y) + hash(y, x)};
            bool reserved = WorldLayout::VillageAt({p.x, p.y}) >= 0 || WorldLayout::IsRoad({p.x, p.y}) ||
                            WorldLayout::InCavern({p.x, p.y}) || lake(p);
            if (!reserved && hash(x, y) > 1 - .68f * SurfaceTransitions::At({p.x, p.y}).vegetation)
                objects.push_back({p, 0, .75f + hash(y, x) * .65f, 0});
        }
    objects.push_back({{3, -17}, 0, 1, 0});
    objects.push_back({{-3, -15}, 0, 1, 0});
    for (int i = 0; i < NPC_COUNT; i++)
    {
        if (!WorldLayout::ResidentPresent(i))
            continue;
        if (blocked(npcs[i].p))
        {
            V original = npcs[i].p;
            bool found = false;
            for (int radius = 1; radius <= 12 && !found; ++radius)
                for (int direction = 0; direction < 8 && !found; ++direction)
                {
                    float angle = direction * .7853982f;
                    V candidate =
                        original + V{std::cos(angle) * radius * .35f, std::sin(angle) * radius * .35f};
                    if (!blocked(candidate))
                    {
                        npcs[i].p = candidate;
                        found = true;
                    }
                }
        }
        objects.push_back({npcs[i].p, 2, 1, i});
    }

    objects.push_back({shrine, 4, 1, 0});
    objects.push_back({seed, 5, 1, 0});
    objects.push_back({{2, 0}, 7, 1, 0});
    objects.push_back({{-5, 5}, 7, .75f, 1});
    objects.push_back({{-20, 18}, 7, 1, 2});
    objects.push_back({{0, 2}, 6, 1, 0});
    auto prop = [&](int village, SettlementArt::Prop kind, float x, float y, float scale = 1.f) {
        auto placed = WorldLayout::Place(village, {x, y});
        objects.push_back(
            {{placed.x, placed.y}, 9, scale, village * int(SettlementArt::Prop::Count) + int(kind)});
    };
    for (int v = 0; v < 5; ++v)
    {
        prop(v, SettlementArt::Prop::Gate, -10, 23);
        for (int i = 0; v != 4 && i < 5; ++i)
            prop(v, SettlementArt::Prop::Wall, -16 + i * 7.f, -21);
        prop(v, SettlementArt::Prop::Banner, -13, 19);
        prop(v, SettlementArt::Prop::Banner, -7, 19);
        prop(v, SettlementArt::Prop::Market, 3, 11);
        prop(v, SettlementArt::Prop::Crates, 10, 7);
        prop(v, SettlementArt::Prop::Flowers, -3, -2);
        prop(v, SettlementArt::Prop::Flowers, 2, 7);
        prop(v,
             v == 2   ? SettlementArt::Prop::ShrineTree
             : v == 4 ? SettlementArt::Prop::CrystalRing
                      : SettlementArt::Prop::Fountain,
             -2, 2);
        for (int i = 0; i < 4; ++i)
            prop(v, SettlementArt::Prop::Cliff, 19, -18.f + i * 10, 1.15f);
        for (int i = 0; i < 3; ++i)
        {
            prop(v, v == 4 ? SettlementArt::Prop::Pine : SettlementArt::Prop::Flowers, -18, -16.f + i * 12);
            objects.push_back({{WorldLayout::Settlements()[v].center.x - 11,
                                WorldLayout::Settlements()[v].center.y + 15 + i * 3.f},
                               7,
                               .65f,
                               i});
        }
    }
    prop(0, SettlementArt::Prop::Windmill, 13, 19);
    prop(0, SettlementArt::Prop::Crops, 13, 14);
    prop(0, SettlementArt::Prop::Crops, 16, 14);
    prop(0, SettlementArt::Prop::Dock, 12, -4, .65f);
    prop(1, SettlementArt::Prop::Boat, 25, -5, .95f);
    prop(1, SettlementArt::Prop::Boat, 24, 3, .7f);
    prop(1, SettlementArt::Prop::Lighthouse, 18, -15);
    prop(1, SettlementArt::Prop::Dock, 20, -7);
    prop(1, SettlementArt::Prop::Crates, 17, -9);
    prop(1, SettlementArt::Prop::Crates, 15, -7);
    const auto forestWaystone = WorldLayout::Place(2, {-6.5f, 11});
    objects.emplace_back(V{forestWaystone.x, forestWaystone.y}, ForestWaystoneType, 1.15f, 0);
    const auto lakeWaystone = WorldLayout::Place(0, {-3, 10});
    objects.emplace_back(V{lakeWaystone.x, lakeWaystone.y}, ForestWaystoneType, .85f, 0);
    for (int rock = 0; rock < 3; ++rock)
        prop(2, SettlementArt::Prop::Cliff, -17, -13 + rock * 4.f, 1.15f + rock * .15f);
    prop(2, SettlementArt::Prop::Bridge, 11, 0);
    prop(2, SettlementArt::Prop::Bridge, 11, 18);
    prop(2, SettlementArt::Prop::Windmill, 15, -6, .72f);
    prop(2, SettlementArt::Prop::ShrineTree, 7, -14, .8f);
    prop(3, SettlementArt::Prop::Market, 8, 10);
    prop(3, SettlementArt::Prop::Market, 9, -14);
    prop(3, SettlementArt::Prop::Bridge, -4, 18);
    for (int i = 0; i < 4; ++i)
        prop(3, SettlementArt::Prop::Cliff, -18 + i * 3.f, -19, 1.4f);
    prop(4, SettlementArt::Prop::OreCart, 9, -4);
    prop(4, SettlementArt::Prop::OreCart, 13, -4);
    prop(4, SettlementArt::Prop::Pine, -18, -17);
    prop(4, SettlementArt::Prop::Pine, 14, 19);
    for (int i = 0; i < 5; ++i)
        prop(4, SettlementArt::Prop::Cliff, -13 + i * 6.f, -27, 1.4f);
    RebuildCollisionGrid();
    objects.push_back({{0, -18}, 7, 1, 3});
    objects.push_back({Relocate({-71, -13}), 0, 1.6f, 0});
    objects.push_back({Relocate({-62, -17}), 7, .8f, 6});
    auto &cave = tutorialScene.Create("CrystalCavernEntrance", Scene::Kind::Cave, sceneryGroup);
    caveActor = cave.GetId();
    cave.SetWorldPosition(WorldLayout::Place(4, {-10, -14}));
    for (int i = 0; i < 4; ++i)
    {
        auto &crystal = tutorialScene.Create(i == 3 ? "CrystalCore" : "CrystalCluster", Scene::Kind::Crystal,
                                             sceneryGroup);
        crystalActors[size_t(i)] = crystal.GetId();
        crystal.SetWorldPosition(journey.CrystalPosition(i));
        crystal.SetDataIndex(i);
        crystal.SetEnabled(false);
    }
    RebuildCollisionGrid();
    int relocated = 0;
    for (int i = 0; i < NPC_COUNT; ++i)
        if (ActorActive(npcActors[i]))
        {
            const V origin = ActorPosition(npcActors[i]);
            auto available = [&](V candidate) {
                const auto disaster = WorldLayout::DisasterCenter();
                const float disasterDistance = length(candidate - V{disaster.x, disaster.y});
                if ((i == 57 && disasterDistance > 5.f) || (i == 58 && disasterDistance < 6.5f))
                    return false;
                if (blocked(candidate) || npcHidden(candidate))
                    return false;
                for (int other = 0; other < i; ++other)
                    if (ActorActive(npcActors[other]) &&
                        length(candidate - ActorPosition(npcActors[other])) < .9f)
                        return false;
                return true;
            };
            bool found = available(origin);
            for (int radius = 1; radius <= 32 && !found; ++radius)
                for (int direction = 0; direction < 24 && !found; ++direction)
                {
                    const float angle = direction * .2617994f;
                    const V candidate =
                        origin + V{std::cos(angle) * radius * .35f, std::sin(angle) * radius * .35f};
                    if (available(candidate))
                    {
                        tutorialScene.Find(npcActors[i])->SetWorldPosition({candidate.x, candidate.y});
                        found = true;
                        ++relocated;
                    }
                }
            if (!found)
                Profiler::Event("npc_visible_home_failed", std::to_string(i));
        }
    Profiler::Event("npc_visible_homes", "relocated=" + std::to_string(relocated));
    initWildlife();
    villageWorld.Initialize(
        tutorialScene, std::vector<Scene::ActorId>(npcActors, npcActors + NPC_COUNT), tutorialPlayer,
        [](Scene::Position p) { return blocked({p.x, p.y}); },
        [](Scene::Position p) { return npcHidden({p.x, p.y}); });
}
void treeGeometry(V p, float s)
{

    rect(p.x - 3 * s, p.y - 36 * s, 6 * s, 36 * s, {.16f, .15f, .12f});
    for (int i = 0; i < 3; i++)
    {
        float y = p.y - 19 * s - i * 22 * s, w = (31 - i * 5) * s;
        poly({{p.x, y - 47 * s}, {p.x + w, y}, {p.x, y - 5 * s}, {p.x - w, y}},
             i % 2 ? C{.075f, .17f, .15f} : C{.09f, .21f, .17f});
        for (int k = 0; k < 7; k++)
        {
            float q = float(k) / 7;
            float yy = y - 36 * s + q * 33 * s;
            float ww = w * q;
            line({p.x, yy - 5 * s}, {p.x - ww, yy}, {.12f, .25f, .19f, .8f}, 2);
            line({p.x, yy - 5 * s}, {p.x + ww, yy}, {.06f, .14f, .12f, .8f}, 2);
        }
        line({p.x, y - 43 * s}, {p.x - w * .85f, y - 2 * s}, {.16f, .27f, .22f, .7f});
    }
}
void house(V p)
{
    Visuals::DrawScenery(Visuals::Scenery::Cottage, p.x, p.y, 1, 1, desaturatedGeometry);
    if (!desaturatedGeometry)
    {
        auto frontWindow = Isometric::Project(-.78f, 1.212f, 39);
        auto sideWindow = Isometric::Project(1.312f, .288f, 39);
        glow(p + V{frontWindow.x, frontWindow.y}, 25, {.90f, .61f, .29f, .28f});
        glow(p + V{sideWindow.x, sideWindow.y}, 20, {.90f, .61f, .29f, .26f});
    }
}
void person(V p, C, bool hero = false, int id = 0)
{
    int action =
        hero ? (moving || heroGait.weight > .02f ? 1 : 0) : (!dialog.empty() && talkingNpc == id ? 2 : 0);
    bool frozen = !hero && villageWorld.Citizens().size() > size_t(id) && villageWorld.Citizens()[id].frozen;
    if (!hero && villageWorld.Citizens().size() > size_t(id) &&
        villageWorld.Citizens()[id].gait.weight > .02f)
        action = 1;
    if (hero && heroGait.weight > .02f && action != 2)
        action = 1;
    if (hero && action == 1 && heroSpriteMotion.runWeight > .5f)
        action = 4;
    if (hero && villageWorld.AttackTime() > 0)
        action = 3;
    float phase = !hero && villageWorld.Citizens().size() > size_t(id)
                      ? villageWorld.Citizens()[id].gait.distance
                      : heroGait.distance;
    if (hero && action == 3)
        phase = 1.f - villageWorld.AttackTime() / .25f;

    const int palette = hero ? 0 : RegionalLife::Get(id / 20, id % 20).appearance;
    Visuals::GroundContacts(p.x, p.y, palette, hero ? facing : villageWorld.Citizens()[id].facing, action,
                            phase);
    Visuals::Sprite(p.x, p.y, hero ? 0 : RegionalLife::Get(id / 20, id % 20).appearance,
                    hero ? facing : villageWorld.Citizens()[id].facing, action, phase, frozen,
                    hero ? journey.Fade() : 0, hero ? &heroSpriteMotion : nullptr);
    if (hero)
        glow(p + V{12, -22}, 13, {.32f, .64f, .72f, .12f});
}
Scene::ActorId JourneyTargetActor()
{
    if (journey.Hunting())
        return villageWorld.HuntTarget();
    int npc = journey.TargetNpc();
    if (npc >= 0)
        return npcActors[npc];
    auto point = journey.TargetPoint();
    if (auto actor = tutorialScene.Find(assemblyActor))
        actor->SetWorldPosition(point);
    return assemblyActor;
}
V target()
{
    return ActorPosition(JourneyTargetActor());
}
std::wstring objective()
{
    return journey.Objective();
}
std::vector<std::wstring> PaginateDialogue(const std::wstring &message)
{
    std::vector<std::wstring> pages;
    size_t turnStart = 0;
    while (turnStart < message.size())
    {
        const auto slash = message.find(L'/', turnStart);
        std::wstring turn =
            message.substr(turnStart, slash == std::wstring::npos ? slash : slash - turnStart);
        const auto first = turn.find_first_not_of(L" \n\r");
        if (first != std::wstring::npos)
        {
            turn.erase(0, first);
            const auto colon = turn.find(L':');
            const bool named = colon != std::wstring::npos && colon < 14;
            const std::wstring name = named ? turn.substr(0, colon + 1) + L" " : L"";
            if (named)
                turn.erase(0, colon + 1);
            while (!turn.empty())
            {
                const auto begin = turn.find_first_not_of(L" \n\r");
                if (begin == std::wstring::npos)
                    break;
                turn.erase(0, begin);
                size_t end = std::min(size_t(96), turn.size());
                if (end < turn.size())
                {
                    const auto boundary = turn.find_last_of(L" .?!", end);
                    if (boundary != std::wstring::npos && boundary > 48)
                        end = boundary + 1;
                }
                pages.push_back(name + turn.substr(0, end));
                turn.erase(0, end);
            }
        }
        if (slash == std::wstring::npos)
            break;
        turnStart = slash + 1;
    }
    if (pages.empty())
        pages.push_back(message);
    return pages;
}

void openDialog(const wchar_t *name, const wchar_t *msg, bool fieldRecord = false)
{
    actionTime = 1.2f;
    speaker = name;
    dialogPages = PaginateDialogue(msg);
    if (fieldRecord)
        for (auto &page : dialogPages)
            if (page.rfind(L"휘: ", 0) == 0)
                page.erase(0, 3); // The location is shown as the header; the record is always Hwi's.
    dialogPage = 0;
    dialog = dialogPages.front();
    moving = false;
    std::fill(keys, std::end(keys), false);
}
void AdvanceDialogue()
{
    Profiler::Scope scope("dialogue_advance");
    if (dialog.empty())
        return;
    if (++dialogPage < dialogPages.size())
        dialog = dialogPages[dialogPage];
    else
    {
        dialog.clear();
        dialogPages.clear();
        dialogPage = 0;
        talkingNpc = -1;
    }
    moving = false;
    std::fill(keys, std::end(keys), false);
    Profiler::Add("dialogue_pages_advanced");
}
void CloseJournal()
{
    journalOpen = false;
    if (auto actor = tutorialScene.Find(journalActor))
        actor->SetVisible(false);
    std::fill(keys, std::end(keys), false);
}
void OpenJournal(int page)
{
    journalPage = std::clamp(page, 0, Journey::Quest::PageTotal - 1);
    journalOpen = true;
    if (auto actor = tutorialScene.Find(journalActor))
        actor->SetVisible(true);
    moving = false;
    std::fill(keys, std::end(keys), false);
}
void SyncJourneyPhase()
{
    while (villageWorld.GetPhase() < journey.RequiredPhase())
        villageWorld.AdvanceEvent();
}
void RecordLandscape()
{
    if (villageWorld.IsDead())
        return;
    V p = PlayerPosition();
    int page = -1;
    if (length(p - V{journey.TargetPoint().x, journey.TargetPoint().y}) < 2.6f)
    {
        Journey::Site site = Journey::Site::Lake;
        switch (journey.Current())
        {
        case Journey::Stage::RecordHarbor:
            site = Journey::Site::Harbor;
            break;
        case Journey::Stage::RecordFlowers:
            site = Journey::Site::Flowers;
            break;
        case Journey::Stage::RecordStillness:
            site = Journey::Site::Stillness;
            break;
        case Journey::Stage::RecordArchive:
            site = Journey::Site::Archive;
            break;
        case Journey::Stage::RecordMine:
            site = Journey::Site::Mine;
            break;
        default:
            break;
        }
        page = journey.Record(site, villageWorld.GetPhase());
    }
    if (page >= 0)
    {
        villageWorld.Sketch({p.x, p.y});
        // Recording unlocks a pre-painted illustration; never read the live framebuffer.
        OpenJournal(page);
    }
    else
        openDialog(L"휘의 수첩", journey.Hint());
}
int nearest()
{
    float d = 1.8f;
    int n = -1;
    for (int i = 0; i < NPC_COUNT; i++)
    {
        if (!ActorActive(npcActors[i]))
            continue;
        float dist = length(PlayerPosition() - ActorPosition(npcActors[i]));
        if (dist < d)
        {
            d = dist;
            n = i;
        }
    }
    if (ActorActive(seedActor) && length(PlayerPosition() - ActorPosition(seedActor)) < 1.8f &&
        length(PlayerPosition() - ActorPosition(seedActor)) < d)
        n = NPC_COUNT;
    if (ActorActive(shrineActor) && length(PlayerPosition() - ActorPosition(shrineActor)) < 1.8f &&
        length(PlayerPosition() - ActorPosition(shrineActor)) < d)
        n = NPC_COUNT + 1;
    return n;
}
void interact()
{
    if (!ActorActive(tutorialPlayer) || villageWorld.IsDead())
        return;
    if (journalOpen)
    {
        CloseJournal();
        return;
    }
    if (!dialog.empty())
    {
        AdvanceDialogue();
        return;
    }
    const auto *inspectionTitle = journey.InspectionTitle();
    const auto inspection = journey.Inspect({PlayerPosition().x, PlayerPosition().y});
    if (!inspection.empty())
    {
        openDialog(inspectionTitle, inspection.c_str(), true);
        return;
    }
    int npc = nearest();
    talkingNpc = npc >= 0 && npc < NPC_COUNT ? npc : -1;
    if (talkingNpc >= 0)
    {
        const auto &citizen = villageWorld.Citizens()[size_t(npc)];
        auto story = journey.Dialogue(npc, villageWorld.GetPhase());
        if (citizen.frozen)
            story.clear();
        villageWorld.Talk(npc);
        if (journey.Current() == Journey::Stage::FindFamily)
            villageWorld.BeginEscort(npc);
        journey.Talk(npc, citizen.frozen, villageWorld.GetPhase(), villageWorld.Kills());
        auto reward = journey.TakeReward();
        if (reward.coins || reward.experience)
            villageWorld.GrantReward(reward.coins, reward.experience);
        std::wstring message = story.empty() ? villageWorld.Dialogue(npc) : story;
        openDialog(npcs[npc].name.c_str(), message.c_str());
    }
    else if (npc == NPC_COUNT || npc == NPC_COUNT + 1)
        RecordLandscape();
    else
        villageWorld.Pickup();
}
void update(float dt)
{
    if (firstLevelMode)
    {
        if (!active || paused)
            return;
        worldTime += dt;
        float x = float(keys['D'] - keys['A']), y = float(keys['S'] - keys['W']);
        FirstLevel::Position previous = firstWorld.GetPosition(firstWorld.Player().actor);
        firstWorld.Update(dt, {(x + y) * .70710678f, (y - x) * .70710678f},
                          (keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]));
        if (keys[GLFW_KEY_SPACE])
            firstWorld.Attack();
        auto position = firstWorld.GetPosition(firstWorld.Player().actor);
        float traveled = std::hypot(position.x - previous.x, position.y - previous.y);
        heroStride += traveled;
        heroGait.Update(dt, traveled, 1.6f);
        heroSpriteMotion.Update(dt, traveled, keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]);
        moving = std::abs(position.x - previous.x) + std::abs(position.y - previous.y) > .0001f;
        V tracked{position.x, position.y};
        camera = camera + (tracked - camera) * std::min(1.f, dt * 5);
        return;
    }
    if (!active || paused || journalOpen)
        return;
    if (journey.Terminal())
    {
        journey.Update(dt, {}, villageWorld.GetPhase());
        moving = false;
        if (journey.Complete())
            running = false;
        return;
    }
    worldTime += dt;
    actionTime = std::max(0.f, actionTime - dt);
    updateWildlife(dt);
    villageWorld.Update(dt, dialog.empty() ? -1 : talkingNpc);
    if (dialog.empty() && !villageWorld.IsDead())
    {
        SyncJourneyPhase();
        auto player = PlayerPosition();
        journey.Update(dt, {player.x, player.y}, villageWorld.GetPhase(), villageWorld.Kills(),
                       villageWorld.FamilyResolved());
        SyncJourneyPhase();
        finished = journey.Complete();
    }
    SyncStoryObjects();
    moving = false;
    if (!finished)
        elapsed += dt;
    if (!dialog.empty() || villageWorld.IsDead())
    {
        heroGait.Update(dt, 0, 1.6f);
        heroSpriteMotion.Update(dt, 0, false);
        return;
    }
    if (keys[GLFW_KEY_SPACE] && villageWorld.Attack(villageFacing))
        journey.Strike({PlayerPosition().x, PlayerPosition().y}, villageFacing);
    const V strideStart = PlayerPosition();
    V d{float(keys['D'] - keys['A']), float(keys['S'] - keys['W'])};
    if (ActorActive(tutorialPlayer) && length(d) > 0)
    {
        moving = true;
        facing = d.x && d.y ? (d.y > 0 ? (d.x < 0 ? 4 : 5) : (d.x < 0 ? 6 : 7))
                            : (d.x ? (d.x < 0 ? 1 : 2) : (d.y < 0 ? 3 : 0));
        d = d * (1 / length(d));
        V move{(d.x + d.y) * .70710678f, (d.y - d.x) * .70710678f};
        villageFacing = {move.x, move.y};
        move = move * (dt * ((keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]) ? 5.0f : 3.1f));
        V q = PlayerPosition() + V{move.x, 0};
        if (!blocked(q))
            SetPlayerPosition(q);
        q = PlayerPosition() + V{0, move.y};
        if (!blocked(q))
            SetPlayerPosition(q);
    }
    const float traveled = length(PlayerPosition() - strideStart);
    heroStride += traveled;
    heroGait.Update(dt, traveled, 1.6f);
    heroSpriteMotion.Update(dt, traveled, keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]);
    moving = traveled > .0001f;
    camera = camera + (PlayerPosition() - camera) * std::min(1.f, dt * 5);
}
TerrainBatch::Map tutorialTerrain, frozenTerrain;
void drawWorld()
{
    Profiler::Scope scope("world_build_submit");
    Profiler::GpuScope gpu("world");
    if (ActorVisible(terrainActor))
    {
        if (tutorialTerrain.Empty())
        {
            std::vector<TerrainBatch::Tile> tiles;
            for (int x = int(MIN_X) - 2; x < int(MAX_X) + 2; ++x)
                for (int y = int(MIN_Y) - 2; y < int(MAX_Y) + 2; ++y)
                {
                    Scene::Position p{x + .5f, y + .5f};
                    const bool sea = WorldLayout::IsSea({p.x, p.y}) || WorldLayout::IsStream(p);
                    TerrainBatch::Tile tile{x, y,
                                            sea                        ? 3
                                            : WorldLayout::InCavern(p) ? 5
                                                                       : 0,
                                            .98f + hash(x / 6, y / 6) * .015f};
                    if (WorldLayout::InCavern(p))
                    {
                        tile.red = .43f;
                        tile.green = .66f;
                        tile.blue = .76f;
                    }
                    else if (!sea)
                    {
                        auto sample = SurfaceTransitions::At(p);
                        tile.red = 1 - sample.forest * .08f;
                        tile.green = 1 + sample.forest * .05f;
                        tile.blue = 1 - sample.forest * .03f;
                        tile.blends[0].material = TerrainBatch::CanyonMaterial;
                        tile.blends[1].material = TerrainBatch::SnowMaterial;
                        tile.blends[2].material = sample.paving > .35f ? 1 : 2;
                        constexpr int cx[] = {0, 1, 1, 0}, cy[] = {0, 0, 1, 1};
                        for (int corner = 0; corner < 4; ++corner)
                        {
                            auto edge =
                                SurfaceTransitions::At({float(x + cx[corner]), float(y + cy[corner])});
                            float total = std::max(1.f, edge.snow + edge.canyon);
                            float snow = edge.snow / total, canyon = edge.canyon / total;
                            tile.blends[0].weights[size_t(corner)] =
                                snow < .999f ? std::clamp(canyon / (1 - snow), 0.f, 1.f) : 0;
                            tile.blends[1].weights[size_t(corner)] = snow;
                            tile.blends[2].weights[size_t(corner)] = std::max(edge.paving, edge.path);
                        }
                    }
                    tiles.push_back(tile);
                }
            tutorialTerrain.Build(tiles, &VillageLake);
        }
        auto &terrain = *tutorialScene.Find(terrainActor);
        auto terrainPosition = terrain.GetWorldPosition();
        V pivot = project({0, 0});
        RenderBatch::PushMatrix();
        RenderBatch::Translatef((terrainPosition.x - terrainPosition.y) * 31,
                                (terrainPosition.x + terrainPosition.y) * 15.5f - terrain.GetWorldElevation(),
                                0);
        SceneRender::Push(terrain, pivot.x, pivot.y);
        RenderBatch::PushMatrix();
        RenderBatch::Translatef(pivot.x, pivot.y, 0);
        tutorialTerrain.Draw(width, height, worldTime);
        if (villageWorld.DesaturationRadius() > 0)
        {
            int step = int(villageWorld.DesaturationRadius() * 4);
            if (frozenTerrain.Empty() || frozenTerrainStep != step)
            {
                Profiler::Scope overlayScope("desaturation_overlay_rebuild");
                std::vector<TerrainBatch::Tile> tiles;
                for (int x = int(WorldLayout::DisasterCenter().x) - 6;
                     x <= int(WorldLayout::DisasterCenter().x) + 6; ++x)
                    for (int y = int(WorldLayout::DisasterCenter().y) - 6;
                         y <= int(WorldLayout::DisasterCenter().y) + 6; ++y)
                        if (villageWorld.IsFrozen({x + .5f, y + .5f}))
                            tiles.push_back({x, y, (abs(x) < 2 || abs(y + 18) < 2) ? 6 : 4,
                                             .92f + hash(x / 3, y / 3) * .10f});
                frozenTerrain.Build(tiles);
                frozenTerrainStep = step;
                Profiler::Add("desaturation_overlay_tiles", double(tiles.size()));
            }
            frozenTerrain.Draw(width, height, 0);
        }
        RenderBatch::PopMatrix();
        SceneRender::Pop();
        RenderBatch::PopMatrix();
    }
    Scene::View view{camera.x, camera.y, width, height};
    auto visibleActors = tutorialScene.RenderQueue(Scene::Layer::World, &view);
    for (auto actor : visibleActors)
    {
        if (actor->GetKind() == Scene::Kind::Brazier && !villageWorld.IsFrozen(actor->GetWorldPosition()))
        {
            V p = project(ActorPosition(actor->GetId()));
            float pulse = .66f + .10f * sinf(worldTime * 5 + actor->GetWorldPosition().x);
            Visuals::LightPool(p.x, p.y, 67, .53f, .92f, .60f, .25f, pulse * .65f);
        }
        if (actor->GetKind() == Scene::Kind::Crystal)
        {
            const V p = project(ActorPosition(actor->GetId()));
            const bool core = actor->GetDataIndex() == 3;
            Visuals::LightPool(p.x, p.y, core ? 205.f : 92.f, .51f, .10f, .77f, .69f, core ? .44f : .34f);
        }
        if (actor->GetKind() != Scene::Kind::Tree && actor->GetKind() != Scene::Kind::House)
            continue;
        const auto &o = objects.at(actor->GetDataIndex());
        V p = project(ActorPosition(o.actor));
        if (p.x < -200 || p.x > width + 200 || p.y < -150 || p.y > height + 100)
            continue;
        SceneRender::Push(*tutorialScene.Find(o.actor), p.x, p.y);
        float r = o.type == 1 ? 80.f : 54.f * o.scale;
        // Ground-projected caster silhouettes with layered penumbra, all before geometry.
        for (int layer = 3; layer >= 0; layer--)
        {
            float e = float(layer) * 3;
            float spread = o.type == 1 ? 48.f : 13.f * o.scale;
            poly({p + V{-spread - e, -2}, p + V{spread + e, 2}, p + V{65 + spread * .4f + e, 34 + e},
                  p + V{65 - spread * .4f - e, 34 + e}},
                 {.019f, .028f, .06f, .062f});
        }
        Visuals::SoftShadow(p.x + 34, p.y + 19, r, .44f, .74f);
        Visuals::SoftShadow(p.x, p.y, r * .6f, .35f, .8f);
        SceneRender::Pop();
    }
    const V playerScreen = project(PlayerPosition());
    for (auto actor : visibleActors)
    {
        if (actor->GetKind() == Scene::Kind::Crystal)
        {
            const int index = actor->GetDataIndex();
            V p = project(ActorPosition(actor->GetId()));
            SceneRender::Push(*actor, p.x, p.y);
            const float opacity =
                length(PlayerPosition() - ActorPosition(actor->GetId())) < 2.5f ? .52f : 1.f;
            SettlementArt::Decoration(SettlementArt::Prop::CrystalRing, 4, p.x, p.y, index == 3 ? 1.2f : .5f,
                                      worldTime, false, opacity);
            rect(p.x - 30, p.y - (index == 3 ? 139.f : 68.f), 60, 4, {.10f, .12f, .17f});
            rect(p.x - 30, p.y - (index == 3 ? 139.f : 68.f),
                 60 * journey.CrystalHealth(index) / (index == 3 ? 96.f : 24.f), 4, teal);
            SceneRender::Pop();
            continue;
        }
        if (actor->GetKind() == Scene::Kind::Cave)
        {
            V p = project(ActorPosition(actor->GetId()));
            Visuals::Cave(p.x, p.y);
            text(p.x - 42, p.y - 88, L"지하 수정 공동", teal);
            continue;
        }
        if (actor->GetKind() == Scene::Kind::Companion)
        {
            Profiler::Scope companionDraw("companion_render_submit");
            const auto &familiar = villageWorld.Familiar();
            auto position = actor->GetWorldPosition();
            V ground = project({position.x, position.y}),
              p = project({position.x, position.y}, actor->GetWorldElevation());
            SceneRender::Push(*actor, p.x, p.y);
            Visuals::SoftShadow(ground.x, ground.y, 15, .5f, .18f);
            glow(p + V{0, -6}, 22, {.18f, .63f, .9f, .20f});
            Visuals::Companion(p.x, p.y, familiar.facing, familiar.time, familiar.wary, familiar.bank);
            if (familiar.pulse > 0 && ActorActive(familiar.target))
            {
                V goal = project(ActorPosition(familiar.target), 25);
                line(p, goal, {.32f, .8f, 1.f, familiar.pulse * 1.7f}, 3);
                ellipse(goal, 23, 10, {.3f, .8f, 1.f, familiar.pulse * .5f});
            }
            SceneRender::Pop();
            Profiler::Add("companion_models_drawn");
            continue;
        }
        if (actor->GetKind() == Scene::Kind::Enemy)
        {
            const auto &m = villageWorld.Monsters().at(actor->GetDataIndex());
            V p = project(ActorPosition(actor->GetId()));
            if (p.x < -100 || p.x > width + 100 || p.y < -80 || p.y > height + 120)
                continue;
            SceneRender::Push(*actor, p.x, p.y);
            Visuals::SoftShadow(p.x, p.y, 22, .4f, .8f);
            Visuals::Monster(p.x, p.y, m.kind, worldTime, m.flash > 0,
                             ActorPosition(m.actor).x > PlayerPosition().x);
            rect(p.x - 18, p.y - 68, 36, 4, {.15f, .07f, .06f});
            rect(p.x - 18, p.y - 68, float(m.health), 4, {.8f, .3f, .2f});
            if (m.weakened > 0)
            {
                ellipse(p, 25, 11, {.2f, .65f, 1.f, .35f});
                text(p.x - 25, p.y - 77, L"감속 · 약화", teal);
            }
            SceneRender::Pop();
            continue;
        }
        if (actor->GetKind() == Scene::Kind::Loot)
        {
            V p = project(ActorPosition(actor->GetId()));
            SceneRender::Push(*actor, p.x, p.y);
            SceneModels::Draw(SceneModels::Kind::Coin, p.x, p.y);
            SceneRender::Pop();
            continue;
        }
        const auto &o = objects.at(actor->GetDataIndex());
        V p = project(ActorPosition(actor->GetId()), actor->GetWorldElevation());
        if (actor->GetKind() == Scene::Kind::Flame)
        {
            SceneRender::Push(*actor, p.x, p.y);
            Visuals::Flame(p.x, p.y, o.scale, worldTime, villageWorld.IsFrozen(actor->GetWorldPosition()));
            SceneRender::Pop();
            continue;
        }
        if (p.x < -150 || p.x > width + 150 || p.y < -80 || p.y > height + 200)
            continue;
        SceneRender::Push(*actor, p.x, p.y);
        desaturatedGeometry = villageWorld.IsFrozen(actor->GetWorldPosition());
        switch (o.type)
        {
        case 0: {
            const V offset = p - playerScreen;
            const bool occluding =
                std::abs(offset.x) < 60 * o.scale && offset.y > 0 && offset.y < 110 * o.scale;
            if (!Visuals::DrawScenery(Visuals::Scenery::Oldwood, p.x, p.y, o.scale, occluding ? .42f : 1.f,
                                      desaturatedGeometry))
                treeGeometry(p, o.scale);
            break;
        }
        case 1: {
            int region = std::max(0, WorldLayout::VillageAt(actor->GetWorldPosition()));
            constexpr int roles[] = {0, 4, 3, 1, 2, 5, 6, 7};
            SettlementArt::Building(region, roles[o.id % 8], p.x, p.y, desaturatedGeometry);
            break;
        }
        case ForestWaystoneType: {
            const V offset = p - playerScreen;
            const bool occluding =
                std::abs(offset.x) < 43 * o.scale && offset.y > 0 && offset.y < 76 * o.scale;
            Visuals::DrawScenery(Visuals::Scenery::Waystone, p.x, p.y, o.scale, occluding ? .46f : 1.f,
                                 desaturatedGeometry);
            break;
        }
        case 9: {
            int region = o.id / int(SettlementArt::Prop::Count);
            int propKind = o.id % int(SettlementArt::Prop::Count);
            SettlementArt::Decoration(SettlementArt::Prop(propKind), region, p.x, p.y, o.scale, worldTime,
                                      desaturatedGeometry);
            if (propKind == int(SettlementArt::Prop::Lighthouse))
                Visuals::LightPool(p.x, p.y - 148, 72, .6f, .9f, .65f, .32f, .55f);
            if (propKind == int(SettlementArt::Prop::ShrineTree))
                Visuals::LightPool(p.x, p.y - 70, 70, .6f, .4f, .65f, .46f, .2f);
            break;
        }
        case 2:
            person(p, npcs[o.id].color, false, o.id);
            break;
        case 3:
            Visuals::SoftShadow(p.x, p.y + 6, 41, .45f, .7f);
            SettlementArt::Decoration(SettlementArt::Prop::Fountain, 0, p.x, p.y, .75f, worldTime,
                                      desaturatedGeometry);
            break;
        case 4:
            Visuals::SoftShadow(p.x, p.y + 6, 45, .43f, .7f);
            SettlementArt::Decoration(SettlementArt::Prop::CrystalRing, 0, p.x, p.y, .36f, worldTime,
                                      desaturatedGeometry);
            glow(p + V{-2, -27}, 28, {.20f, .76f, .69f, .45f});
            break;
        case 5:
            SettlementArt::Decoration(SettlementArt::Prop::Flowers, 0, p.x, p.y, .35f, worldTime,
                                      desaturatedGeometry);
            break;
        case 7:
            fire(p, o.scale);
            break;
        case 8:
            animal(p, beasts[o.id]);
            break;
        case 6:
            person(p, {.3f, .5f, .6f}, true);
            break;
        }
        desaturatedGeometry = false;
        SceneRender::Pop();
    }
    if (ActorVisible(particlesActor))
    {
        auto &particles = *tutorialScene.Find(particlesActor);
        auto position = particles.GetWorldPosition();
        V pivot = project({0, 0});
        RenderBatch::PushMatrix();
        RenderBatch::Translatef((position.x - position.y) * 31,
                                (position.x + position.y) * 15.5f - particles.GetWorldElevation(), 0);
        SceneRender::Push(particles, pivot.x, pivot.y);
        for (int i = 0; i < 24; i++)
        {
            V q{hash(i, 19) * 34 - 13, hash(i, 21) * 30 - 18};
            V p = project(q, 15 + sinf(worldTime + i) * 8);
            ellipse(p, 1.5f, 1.5f, {.34f, .76f, .70f, .20f + .18f * sinf(worldTime + i)});
        }
        // Thin drifting mist preserves scene readability.
        for (int i = 0; i < 5; i++)
            ellipse({fmodf(worldTime * 8 + i * 330, width + 500.f) - 250, height * .55f + i * 65.f}, 280, 23,
                    {.28f, .46f, .54f, .014f});
        SceneRender::Pop();
        RenderBatch::PopMatrix();
    }
    if (journey.HasObjective() && ActorVisible(markerActor))
    {
        auto targetActor = JourneyTargetActor();
        if (tutorialScene.Find(markerActor)->GetParent() != targetActor && tutorialScene.Find(targetActor))
        {
            tutorialScene.Reparent(markerActor, targetActor, false);
            tutorialScene.Find(markerActor)->SetLocalPosition({0, 0});
        }
        V p = project(ActorPosition(markerActor), 55 + tutorialScene.Find(markerActor)->GetWorldElevation());
        SceneRender::Push(*tutorialScene.Find(markerActor), p.x, p.y);
        const float b = sinf(worldTime * 3) * 3;
        if (journey.IsInspection())
            poly({{p.x, p.y - 5 + b}, {p.x + 6, p.y + b}, {p.x, p.y + 6 + b}, {p.x - 6, p.y + b}}, gold);
        else
            poly({{p.x - 6, p.y + b}, {p.x + 6, p.y + b}, {p.x, p.y + 8 + b}}, gold);
        SceneRender::Pop();
    }
    RenderBatch::Flush();
}
void minimap()
{
    Profiler::Scope scope("minimap_cpu");
    const float x = width - 212.f, y = 32;
    const V center{x + 92, y + 83};
    const V player = PlayerPosition();
    rect(x, y, 184, 178, {.035f, .06f, .085f, .96f});
    text(x + 12, y + 23, L"주변 지도 · 약 24m", gold);
    auto map = [&](V p) {
        p = p - player;
        return center + V{(p.x - p.y) * 2.2f, (p.x + p.y) * 1.1f};
    };
    auto inside = [&](V p) { return p.x > x + 8 && p.x < x + 176 && p.y > y + 33 && p.y < y + 133; };
    // Only nearby terrain is submitted. Projection matches the view's isometric axes.
    for (int dx = -30; dx <= 30; dx += 3)
        for (int dy = -30; dy <= 30; dy += 3)
        {
            V world{std::floor(player.x / 3) * 3 + dx, std::floor(player.y / 3) * 3 + dy};
            V p = map(world);
            if (inside(p))
            {
                C color = lake(world) ? C{.16f, .39f, .45f} : C{.16f, .25f, .24f};
                poly({map(world + V{-1.5f, -1.5f}), map(world + V{1.5f, -1.5f}), map(world + V{1.5f, 1.5f}),
                      map(world + V{-1.5f, 1.5f})},
                     color);
            }
        }
    for (int village = 1; village < WorldLayout::VillageCount; ++village)
    {
        auto a = WorldLayout::Plaza(village - 1), b = WorldLayout::Plaza(village);
        for (int step = 0; step < 124; ++step)
        {
            float t = step / 124.f;
            V p = map({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t});
            if (inside(p))
                rect(p.x - 2, p.y - 1, 4, 2, {.45f, .44f, .35f});
        }
    }
    for (auto &o : objects)
        if (o.type == 1 && ActorActive(o.actor))
        {
            V p = map(ActorPosition(o.actor));
            if (inside(p))
                rect(p.x - 2, p.y - 2, 4, 4, {.58f, .53f, .40f});
        }
    for (auto id : npcActors)
        if (ActorActive(id))
        {
            V p = map(ActorPosition(id));
            if (inside(p))
                ellipse(p, 1.4f, 1.4f, {.65f, .69f, .64f});
        }
    for (auto &monster : villageWorld.Monsters())
        if (monster.health > 0 && ActorActive(monster.actor))
        {
            V p = map(ActorPosition(monster.actor));
            if (inside(p))
                ellipse(p, 1.6f, 1.6f, {.8f, .3f, .2f});
        }
    ellipse(center, 3, 3, teal);
    if (journey.HasObjective())
    {
        V goal = target(), delta = map(goal) - center;
        const float edge = std::max({1.f, std::abs(delta.x) / 75, std::abs(delta.y) / 43});
        V p = center + delta * (1 / edge);
        if (edge > 1)
            line(p - delta * (9 / std::max(1.f, length(delta))), p, gold, 2);
        poly({p + V{0, -6}, p + V{6, 0}, p + V{0, 6}, p + V{-6, 0}}, {.05f, .07f, .09f});
        poly({p + V{0, -4}, p + V{4, 0}, p + V{0, 4}, p + V{-4, 0}}, gold);
        text(x + 10, y + 153, L"◆ 목적지 " + std::to_wstring(int(std::ceil(length(goal - player)))) + L"m",
             gold);
        Profiler::Add("minimap_objective_markers");
    }
    else
        text(x + 10, y + 153, L"현재 목표 없음");
    text(x + 10, y + 172, L"● 나   ◆ 목표 방향", teal);
}
void DrawNearbyNames()
{
    if (journalOpen || captureSketch)
        return;
    Profiler::Scope scope("npc_nameplates");
    struct Plate
    {
        float x, y, half;
    };
    std::vector<Plate> placed;
    const V hero = project(PlayerPosition());
    const int closest = nearest();
    for (int i = 0; i < NPC_COUNT; ++i)
    {
        if (!dialog.empty() && i != talkingNpc)
            continue;
        if (!ActorActive(npcActors[i]) || length(ActorPosition(npcActors[i]) - PlayerPosition()) > 3.5f)
            continue;
        const auto &citizen = villageWorld.Citizens()[size_t(i)];
        V p = project(ActorPosition(npcActors[i]));
        const auto labelText =
            (i == closest && dialog.empty() && !paused ? std::wstring(L"[E] ") : std::wstring{}) +
            npcs[i].name;
        const float w = std::min(370.f, 20.f + float(labelText.size()) * 17);
        float y = p.y - 87;
        if (p.x + w * .5f > hero.x - 44 && p.x - w * .5f < hero.x + 44 && y + 25 > hero.y - 84 &&
            y < hero.y + 5)
            y = hero.y - 112;
        for (int pass = 0; pass < 8; ++pass)
        {
            bool overlap = false;
            for (const auto &other : placed)
                if (std::abs(other.x - p.x) < w * .5f + other.half + 4 && std::abs(other.y - y) < 27)
                {
                    y = other.y - 28;
                    overlap = true;
                }
            if (!overlap)
                break;
        }
        if (p.x + w * .5f < 0 || p.x - w * .5f > width || y < 5 || y > height - 30)
            continue;
        placed.push_back({p.x, y, w * .5f});
        rect(p.x - w * .5f, y, w, 25, {.025f, .04f, .06f, .93f});
        const C label = citizen.frozen ? C{.64f, .66f, .68f} : journey.TargetNpc() == i ? gold : ink;
        text(p.x - w * .5f + 9, y + 18, labelText, label);
        if (y < p.y - 90)
            line({p.x, y + 25}, {p.x, p.y - 65}, {.55f, .61f, .65f, .45f});
        Profiler::Add("npc_nameplates_drawn");
    }
}
void DrawJournal()
{
    if (!journalOpen || !ActorVisible(journalActor))
        return;
    Profiler::Scope scope("journal_ui_cpu");
    Profiler::GpuScope gpu("journal_ui");
    auto &actor = *tutorialScene.Find(journalActor);
    auto position = actor.GetWorldPosition();
    RenderBatch::PushMatrix();
    RenderBatch::Translatef(position.x, position.y, 0);
    SceneRender::Push(actor, 0, 0, true);
    rect(0, 0, float(width), float(height), {.015f, .025f, .028f, .9f});
    float x = 24, y = 24, w = width - 48.f, h = height - 48.f;
    rect(x, y, w, h, {.075f, .09f, .09f, 1});
    rect(x, y, w, 3, gold);
    text(x + 28, y + 34, L"휘의 여행 수첩 · 화의 꼬리 자국 주의", gold);
    text(x + 28, y + 67,
         std::to_wstring(journalPage + 1) + L" / 6  ·  " + Journey::Quest::PageTitle(journalPage), ink);
    float imageX = x + 28, imageY = y + 103;
    float imageW = std::min(w * .64f, (h - 188) * 1.5f), imageH = imageW / 1.5f;
    rect(imageX - 2, imageY - 2, imageW + 4, imageH + 4, {.7f, .65f, .51f});
    bool unlocked = journey.Unlocked(journalPage);
    if (!unlocked || !JournalArt::Draw(journalPage, imageX, imageY, imageW, imageH))
    {
        rect(imageX, imageY, imageW, imageH, {.12f, .16f, .16f});
        text(imageX + 24, imageY + imageH * .5f,
             unlocked ? L"그림을 불러오지 못했습니다" : L"아직 기록하지 않은 풍경", gold);
    }
    float notesX = imageX + imageW + 24;
    int columns = std::max(10, int((x + w - 24 - notesX) / 17));
    text(notesX, imageY + 22, L"풍경에 남긴 말", gold);
    wrapped(notesX, imageY + 58,
            unlocked ? journey.PageNote(journalPage) : L"목적지의 풍경을 P로 기록하면 이 페이지가 열립니다.",
            columns);
    text(notesX, y + h - 154, L"기록한 그림 " + std::to_wstring(journey.PageCount()) + L" / 6", teal);
    wrapped(notesX, y + h - 122, L"어릴 적부터 함께한 푸른 여우 동료.", columns);
    text(x + 28, y + h - 53,
         L"그림에는 마법이 없다. 지나온 풍경을 남기던 습관에, 이제 사람들의 이야기를 덧붙인다.", ink);
    text(x + 28, y + h - 22,
         L"← → 그림 넘기기   1~6 페이지 선택   J / P / E / Esc 닫기 · 읽는 동안 시간 정지", gold);
    SceneRender::Pop();
    RenderBatch::PopMatrix();
    RenderBatch::Flush();
}
void draw()
{
    DrawStats::Frame frameStats;
    RenderBatch::Frame batchFrame;
    Profiler::Scope renderScope("render_total_cpu");
    glViewport(0, 0, width, height);
    glClearColor(.024f, .039f, .062f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    RenderBatch::MatrixMode(GL_PROJECTION);
    RenderBatch::LoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    RenderBatch::MatrixMode(GL_MODELVIEW);
    RenderBatch::LoadIdentity();
    RenderBatch::Enable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (journey.Terminal() && !firstLevelMode)
    {
        rect(0, 0, float(width), float(height), {0, 0, 0, 1});
        if (journey.Current() >= Journey::Stage::Ending)
        {
            float opacity = std::min(1.f, (journey.EndingTime() - 1.2f) / 1.1f);
            opacity *= std::clamp((11.2f - journey.EndingTime()) / 1.5f, 0.f, 1.f);
            JournalArt::DrawEnding(width, height, opacity);
        }
        RenderBatch::Flush();
        return;
    }
    Visuals::BeginScene(width, height, postEnabled);
    if (firstLevelMode)
    {
        LevelView::Draw(firstWorld,
                        {width, height, worldTime, camera.x, camera.y, paused, postEnabled,
                         (moving || heroGait.weight > .02f), heroGait.distance, heroSpriteMotion},
                        LevelText);
        return;
    }
    drawWorld();
    Visuals::PostProcess(width, height, postEnabled);
    if (captureSketch || !ActorVisible(hudActor))
        return;
    DrawNearbyNames();
    Profiler::Scope hudScope("ui_cpu");
    Profiler::GpuScope hudGpu("ui");
    auto hudPosition = tutorialScene.Find(hudActor)->GetWorldPosition();
    RenderBatch::PushMatrix();
    RenderBatch::Translatef(hudPosition.x, hudPosition.y, 0);
    SceneRender::Push(*tutorialScene.Find(hudActor), 0, 0, true);
    // Clear hierarchy: survival at left, current destination at right, contextual controls below.
    const C panel{.035f, .047f, .062f, .94f};
    const C muted{.62f, .67f, .70f};
    const int region = villageWorld.CurrentVillage();
    rect(24, 24, 334, 116, panel);
    text(42, 51, region >= 0 ? WorldLayout::Settlements()[region].name : L"마을 사이 숲길", gold);
    text(42, 79, L"체력 " + std::to_wstring(villageWorld.Health()) + L" / 100", ink);
    rect(182, 68, 156, 9, {.16f, .18f, .20f});
    rect(182, 68, 156 * villageWorld.Health() / 100.f, 9, {.62f, .29f, .28f});
    text(42, 111,
         L"동전 " + std::to_wstring(villageWorld.Coins()) + L"   회복약 " +
             std::to_wstring(villageWorld.Potions()) + L"   경험치 " +
             std::to_wstring(villageWorld.Experience()),
         muted);
    minimap();
    if (dialog.empty() && !journalOpen)
    {
        const float cardX = 24.f;
        rect(cardX, 186, 328, 222, panel);
        rect(cardX, 186, 3, 222, gold);
        text(cardX + 18, 215, L"지금 할 일", gold);
        wrapped(cardX + 18, 246, objective(), 18);
        if (journey.IsInspection() && length(target() - PlayerPosition()) <= Journey::Quest::InspectionRange)
            wrapped(cardX + 18, 330, std::wstring(L"E · ") + journey.InspectionTitle(), 18);
        else
            wrapped(cardX + 18, 330, journey.Hint(), 18);
        if (journey.HasObjective())
            text(cardX + 18, 388,
                 L"목적지까지 " + std::to_wstring(int(length(target() - PlayerPosition()))) + L" m", muted);
        if (villageWorld.Familiar().wary)
            text(42, 169, L"화가 낯선 기운을 느끼고 있습니다", teal);
        rect(24, height - 66.f, width - 48.f, 42, panel);
        text(42, height - 39.f,
             L"WASD 이동 · Shift 달리기    E 상호작용    SPACE 검    Q 회복    J 수첩    ESC 도움말", ink);
    }
    if (villageWorld.IsDead())
        text(width * .5f - 150, height * .5f, L"쓰러졌습니다 · R로 마을에서 회복", gold);
    for (auto &a : beasts)
        if (length(ActorPosition(a.actor) - PlayerPosition()) < 4 && dialog.empty() && !paused)
        {
            text(42, 192,
                 std::wstring(a.kind == 0   ? L"사슴"
                              : a.kind == 1 ? L"산토끼"
                                            : L"멧돼지") +
                     (a.fleeing ? L" · 놀라 달아나고 있습니다" : L" · 야생동물을 조용히 관찰하세요"),
                 ink);
            break;
        }
    if (!dialog.empty())
    {
        const float w = std::min(880.f, width - 64.f), x = (width - w) * .5f, y = height - 244.f;
        rect(x, y, w, 214, panel);
        rect(x, y, 3, 214, gold);
        auto colon = dialog.find(L':');
        const bool namedTurn = colon != std::wstring::npos && colon < 14;
        text(x + 26, y + 32, namedTurn ? dialog.substr(0, colon) : speaker, gold);
        wrapped(x + 26, y + 72, namedTurn ? dialog.substr(colon + 1) : dialog,
                std::max(20, int((w - 52) / 18)));
        std::wstring service;
        if (talkingNpc >= 0)
        {
            const auto &citizen = villageWorld.Citizens()[size_t(talkingNpc)];
            if (!citizen.frozen && citizen.service == Village::Service::Merchant &&
                (citizen.homeVillage != WorldLayout::StoryVillage ||
                 villageWorld.GetPhase() < Village::Phase::Evacuation))
                service = L"1 회복약 구입 · 5닢";
            if (!citizen.frozen && citizen.service == Village::Service::Cleric)
                service = L"2 치료받기 · 무료";
        }
        text(x + 26, y + 187, service, teal);
        text(x + w - 286, y + 187,
             (dialogPage + 1 < dialogPages.size() ? L"SPACE 다음  " : L"SPACE 마치기  ") +
                 std::to_wstring(dialogPage + 1) + L" / " + std::to_wstring(dialogPages.size()),
             muted);
    }
    if (finished && !journey.HasObjective() && dialog.empty())
    {
        rect(width * .5f - 240, 185, 480, 100, {.025f, .045f, .043f, .94f});
        text(width * .5f - 212, 217, L"서장 완료 · 용병의 여행", gold);
        text(width * .5f - 212, 246, L"두 의뢰와 급속 탈색을 겪고 사람들의 이야기를 남겼다.");
        text(width * .5f - 212, 270, L"J로 수첩 · 다섯 마을 중개인에게 다음 일감 받기");
    }
    if (paused)
    {
        rect(0, 0, float(width), float(height), {0, 0, 0, .65f});
        text(width * .5f - 85, height * .5f - 30, L"잠시 쉬어가기", gold);
        text(width * .5f - 160, height * .5f + 7, L"Esc 계속   ·   R 다시 시작   ·   Q 종료");
        text(width * .5f - 220, height * .5f + 49, L"F 화의 지원   P 풍경 기록   J 수첩", ink);
        text(width * .5f - 220, height * .5f + 79, L"F1 사냥터 전환   F2 화면 효과", muted);
        text(width * .5f - 220, height * .5f + 121,
             L"완료한 의뢰 " + std::to_wstring(journey.ContractsCompleted()) + L"   기록 " +
                 std::to_wstring(journey.PageCount()) + L" / 6",
             muted);
        if (region >= 0)
        {
            const auto &mood = villageWorld.Statistics()[region];
            text(width * .5f - 220, height * .5f + 151,
                 L"마을 분위기 · 평온 " + std::to_wstring(int(mood.calm)) + L" / 불안 " +
                     std::to_wstring(int(mood.fear)),
                 muted);
        }
    }
    SceneRender::Pop();
    RenderBatch::PopMatrix();
    RenderBatch::Flush();
    DrawJournal();
}
void reset()
{
    heroSpriteMotion = {};
    if (firstLevelMode)
    {
        firstWorld.Generate(static_cast<std::uint32_t>(GetTickCount64()));
        camera = {.5f, .5f};
        paused = false;
        moving = false;
        std::fill(keys, std::end(keys), false);
        return;
    }
    journey = Journey::Quest{};
    heroStride = 0;
    running = true;
    initWorld();
    moving = false;
    actionTime = 0;
    facing = 0;
    heroGait = {};
    journey = Journey::Quest{};
    CloseJournal();
    journalPage = 0;
    elapsed = 0;
    SetPlayerPosition({0, 2});
    camera = PlayerPosition();
    finished = false;
    paused = false;
    dialog.clear();
    dialogPages.clear();
    dialogPage = 0;
    talkingNpc = -1;
    std::fill(keys, std::end(keys), false);
}
void capture(const char *path)
{
    std::vector<unsigned char> pixels(width * height * 4);
    glReadPixels(0, 0, width, height, GL_BGRA_EXT, GL_UNSIGNED_BYTE, pixels.data());
    BITMAPFILEHEADER f{};
    BITMAPINFOHEADER b{};
    f.bfType = 0x4D42;
    f.bfOffBits = sizeof(f) + sizeof(b);
    f.bfSize = f.bfOffBits + DWORD(pixels.size());
    b.biSize = sizeof(b);
    b.biWidth = width;
    b.biHeight = height;
    b.biPlanes = 1;
    b.biBitCount = 32;
    b.biSizeImage = DWORD(pixels.size());
    std::ofstream out(path, std::ios::binary);
    out.write((char *)&f, sizeof(f));
    out.write((char *)&b, sizeof(b));
    out.write((char *)pixels.data(), pixels.size());
}
float routeDistance(V start, V goal);
bool RunStoryScenario(bool captureFrames)
{
    std::ofstream report("story-scenario-report.txt");
    auto check = [&](bool okay, const char *name) {
        report << (okay ? "PASS: " : "FAIL: ") << name << " stage=" << journey.StageKey()
               << " kills=" << villageWorld.Kills() << " coins=" << villageWorld.Coins()
               << " phase=" << int(villageWorld.GetPhase()) << "\n";
        report.flush();
        if (scenarioMonitoring)
        {
            PublishMonitoring();
            Sleep(600);
        }
        return okay;
    };
    auto shot = [&](const char *name) {
        if (captureFrames)
        {
            draw();
            capture(name);
        }
    };
    auto talk = [&](int npc) {
        SetPlayerPosition(ActorPosition(npcActors[npc]));
        camera = PlayerPosition();
        interact();
        while (!dialog.empty())
            AdvanceDialogue();
        SyncJourneyPhase();
    };
    auto hunt = [&]() {
        int targetKills = villageWorld.Kills() + 2;
        for (int victim = 0; victim < 2; ++victim)
        {
            auto id = villageWorld.HuntTarget();
            if (!id)
                return false;
            auto position = ActorPosition(id);
            V hero{};
            bool found = false;
            for (auto d : {V{1, 0}, V{-1, 0}, V{0, 1}, V{0, -1}})
            {
                auto candidate = position + d * .7f;
                bool clear = true;
                for (int step = 1; step <= 7; ++step)
                    if (blocked(position + d * (step * .1f)))
                        clear = false;
                if (clear)
                {
                    hero = candidate;
                    found = true;
                    break;
                }
            }
            if (!found)
                return false;
            SetPlayerPosition(hero);
            camera = hero;
            villageFacing = {position.x - hero.x, position.y - hero.y};
            int before = villageWorld.Kills();
            keys[GLFW_KEY_SPACE] = true;
            for (int frame = 0; frame < 100 && villageWorld.Kills() == before; ++frame)
            {
                update(.1f);
                if (victim == 0 && frame == 0)
                    shot(targetKills <= 2 ? "story-v3-companion-combat.bmp" : "story-v3-port-combat.bmp");
            }
            keys[GLFW_KEY_SPACE] = false;
            if (villageWorld.Kills() == before)
                return false;
        }
        update(.1f);
        return villageWorld.Kills() >= targetKills;
    };
    reset();
    if (!check(villageWorld.Coins() == 3 && ActorActive(villageWorld.Familiar().actor),
               "mercenary and living Hwa"))
        return false;
    for (int budget = 0; budget < 100 && !journey.Complete(); ++budget)
    {
        const auto before = journey.Current();
        if (!journey.Terminal() && !journey.Hunting())
        {
            const int npc = journey.TargetNpc();
            const auto target = npc >= 0 ? ActorPosition(npcActors[npc])
                                         : V{journey.TargetPoint().x, journey.TargetPoint().y};
            if (!check(!blocked(target) && routeDistance(PlayerPosition(), target) >= 0,
                       "objective reachable on collision grid"))
                return false;
        }
        if (journey.Hunting())
        {
            if (!check(hunt(), "actual sword hunt"))
                return false;
        }
        else if (journey.TargetNpc() >= 0)
        {
            talk(journey.TargetNpc());
        }
        else if (journey.IsInspection())
        {
            auto site = journey.TargetPoint();
            const std::string name = std::string("story-site-") + journey.StageKey() + ".bmp";
            SetPlayerPosition({site.x, site.y});
            camera = PlayerPosition();
            interact();
            if (!check(!dialog.empty() && journey.Current() != before, "site opens its field record"))
                return false;
            shot(name.c_str());
            while (!dialog.empty())
                AdvanceDialogue();
        }
        else if (before == Journey::Stage::RecordLake || before == Journey::Stage::RecordHarbor ||
                 before == Journey::Stage::RecordFlowers || before == Journey::Stage::RecordStillness ||
                 before == Journey::Stage::RecordArchive || before == Journey::Stage::RecordMine)
        {
            auto target = journey.TargetPoint();
            SetPlayerPosition({target.x, target.y});
            camera = PlayerPosition();
            dialog.clear();
            talkingNpc = -1;
            RecordLandscape();
            if (!check(journalOpen, "on-site journal unlock"))
                return false;
            const float timeBefore = worldTime;
            update(.1f);
            if (!check(worldTime == timeBefore, "journal pauses world"))
                return false;
            const auto name = "story-v3-journal-" + std::to_string(journey.PageCount()) + ".bmp";
            shot(name.c_str());
            CloseJournal();
        }
        else if (before == Journey::Stage::EscortFamily)
        {
            if (!check(!villageWorld.FamilyResolved(), "dialog alone does not rescue"))
                return false;
            SetPlayerPosition(Relocate({-72, 18}));
            camera = PlayerPosition();
            for (int frame = 0; frame < 900 && journey.Current() == before; ++frame)
                update(.1f);
            if (!check(villageWorld.RescuedCount() == 1 &&
                           villageWorld.Citizens()[WorldLayout::StoryMother].frozen,
                       "Miel physically arrives, Erna cannot return"))
                return false;
        }
        else if (before == Journey::Stage::DestroyClusters || before == Journey::Stage::AttackCore ||
                 before == Journey::Stage::ContinueAttack)
        {
            const auto target = journey.TargetPoint();
            SetPlayerPosition({target.x - 1, target.y});
            camera = PlayerPosition();
            villageFacing = {1, 0};
            const int hp = journey.CoreHealth();
            if (!check(!journey.Strike({target.x - 1, target.y}, {1, 0}, true) && hp == journey.CoreHealth(),
                       "magic cannot damage core"))
                return false;
            keys[GLFW_KEY_SPACE] = true;
            for (int frame = 0; frame < 6; ++frame)
                update(.1f);
            keys[GLFW_KEY_SPACE] = false;
            if (!journey.Terminal())
                shot(before == Journey::Stage::ContinueAttack ? "story-v3-hwi-fading.bmp"
                                                              : "story-v3-crystals.bmp");
        }
        else if (journey.Terminal())
        {
            for (int frame = 0; frame < 35; ++frame)
                update(.1f);
            shot("story-v3-ending.bmp");
            for (int frame = 0; frame < 100; ++frame)
                update(.1f);
        }
        else
        {
            const auto target = journey.TargetPoint();
            SetPlayerPosition({target.x, target.y});
            camera = PlayerPosition();
            update(.1f);
        }
        SyncJourneyPhase();
        if (!check(journey.Current() != before || journey.Cavern(), "story action gate"))
            return false;
    }
    const bool okay = journey.Complete() && journey.PageCount() == 6 && journey.CoreHealth() == 0 &&
                      journey.Fade() == 1 && journey.ContractsCompleted() == 7 &&
                      journey.RewardCoins() == 45 && villageWorld.RescuedCount() == 1 &&
                      villageWorld.Citizens()[WorldLayout::StoryMother].frozen;
    if (captureFrames)
    {
        std::ofstream rendering("story-render-report.txt");
        rendering << "story=v3 pages=" << journey.PageCount() << " core_health=" << journey.CoreHealth()
                  << " hwi_fade=" << journey.Fade() << " ending_complete=" << journey.Complete() << "\n";
    }
    return check(okay, "five regions, six records, irreversible loss, living Hwa, final close");
}

void OnKey(GLFWwindow *, int w, int, int action, int);
void CaptureMotion()
{
    reset();
    const int directions[] = {'S', 'A', 'D', 'W'};
    std::ofstream report("motion-report.txt");
    for (int direction = 0; direction < 4; ++direction)
    {
        SetPlayerPosition({-10, 18});
        camera = PlayerPosition();
        heroStride = 0;
        heroGait = {};
        keys[directions[direction]] = true;
        for (int frame = 0; frame < 4; ++frame)
        {
            for (int tick = 0; tick < 4; ++tick)
                update(.4f / (3.1f * 4));
            draw();
            const auto name = "motion-" + std::to_string(direction) + "-" + std::to_string(frame) + ".bmp";
            capture(name.c_str());
            report << "direction=" << facing << " distance_m=" << heroStride
                   << " frame=" << int(heroGait.distance * 8 / 1.6f) % 8 << "\n";
        }
        keys[directions[direction]] = false;
    }
    SetPlayerPosition(ActorPosition(npcActors[0]) + V{0, 1.4f});
    camera = PlayerPosition();
    moving = false;
    draw();
    capture("npc-names.bmp");
    report << "active_residents=65;name_radius_m=3.5;fixed_quest_residents=21\n";
    openDialog(L"마렌", L"마렌: 검을 챙겼나요? / 휘: 검도 수첩도 준비됐습니다. / 마렌: 조심해서 다녀와요.");
    for (int page = 0; page < 3; ++page)
    {
        draw();
        capture(("dialogue-space-" + std::to_string(page) + ".bmp").c_str());
        OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
        OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
    }
    if (!dialog.empty() || keys[GLFW_KEY_SPACE] || villageWorld.AttackTime() > 0)
        validationExit = 6;
    SetPlayerPosition({-10, 18});
    camera = PlayerPosition();
    for (int direction = 0; direction < 4; ++direction)
    {
        for (int tick = 0; tick < 12; ++tick)
            villageWorld.Update(.05f);
        facing = direction;
        if (!villageWorld.Attack({1, 0}))
            validationExit = 7;
        for (int frame = 0; frame < 4; ++frame)
        {
            draw();
            capture(("attack-" + std::to_string(direction) + "-" + std::to_string(frame) + ".bmp").c_str());
            villageWorld.Update(.065f);
        }
    }
    SetPlayerPosition(Relocate({0, 40}));
    camera = PlayerPosition();
    draw();
    capture("minimap-distant-objective.bmp");
    // Show every resident frame, with a visible floor line for foot-contact inspection.
    rect(0, 0, float(width), float(height), {.11f, .15f, .19f});
    for (int actor = 0; actor < 8; ++actor)
        for (int direction = 0; direction < 4; ++direction)
            for (int frame = 0; frame < 4; ++frame)
            {
                float x = 40.f + (direction * 4 + frame) * (width - 80.f) / 16;
                float y = 91.f + actor * 87;
                line({x - 25, y}, {x + 25, y}, {.35f, .52f, .48f});
                Visuals::Sprite(x, y, actor + 1, direction, 1, (frame + .1f) * .9f / 4);
            }
    RenderBatch::Flush();
    capture("resident-frames.bmp");
    rect(0, 0, float(width), float(height), {.11f, .15f, .19f});
    text(40, 40, L"검 공격 · 준비 / 베기 / 후속 동작 / 회수", gold);
    for (int direction = 0; direction < 4; ++direction)
        for (int frame = 0; frame < 4; ++frame)
        {
            float x = 180.f + frame * 290, y = 160.f + direction * 170;
            line({x - 50, y}, {x + 50, y}, {.35f, .52f, .48f});
            Visuals::SoftShadow(x, y + 1, 17, .24f, .86f);
            Visuals::Sprite(x, y, 0, direction, 3, (frame + .1f) / 4);
        }
    RenderBatch::Flush();
    capture("hero-attack-frames.bmp");
    report << "space_pages=3;space_closes_without_attack=1;attack_directions=4;attack_frames=4\n";
    running = false;
}
void CaptureNaturalMotion()
{
    reset();
    SetPlayerPosition({-10, 18});
    camera = PlayerPosition();
    std::ofstream trace("flight-motion.csv");
    trace << "tick,hero_x_m,hero_y_m,fox_x_m,fox_y_m,speed_mps,bank_deg,facing\n";
    for (int tick = 0; tick < 360; ++tick)
    {
        keys[GLFW_KEY_LEFT_SHIFT] = tick >= 120 && tick < 240;
        keys['A'] = tick < 120;
        keys['D'] = tick >= 120 && tick < 240;
        update(1.f / 60);
        const auto &fox = villageWorld.Familiar();
        auto p = ActorPosition(fox.actor), hero = PlayerPosition();
        trace << tick << ',' << hero.x << ',' << hero.y << ',' << p.x << ',' << p.y << ','
              << std::hypot(fox.velocity.x, fox.velocity.y) << ',' << fox.bank << ',' << fox.facing << '\n';
        if (tick % 60 == 59)
        {
            draw();
            capture(("motion-flight-" + std::to_string(tick + 1) + ".bmp").c_str());
        }
    }
    std::fill(keys, std::end(keys), false);
    for (auto entry : {std::pair<V, const char *>{{-124, -52}, "border-snow.bmp"},
                       std::pair<V, const char *>{{-122, -10}, "border-canyon.bmp"},
                       std::pair<V, const char *>{{-78, 34}, "border-forest.bmp"}})
    {
        SetPlayerPosition(entry.first);
        camera = PlayerPosition();
        draw();
        capture(entry.second);
    }
    std::ofstream frameTrace("sprite-motion-trace.csv");
    frameTrace << "mode,phase,frame,support\n";
    for (int mode = 0; mode < 2; ++mode)
    {
        for (int sample = 0; sample < 1000; ++sample)
        {
            const float cycle = sample / 1000.f;
            const int frame = SpriteMotion::Frame(cycle);
            const char *support = mode && (frame % 2) ? "flight" : frame < 2 ? "left" : "right";
            frameTrace << mode << ',' << cycle << ',' << frame << ',' << support << '\n';
        }
        rect(0, 0, float(width), float(height), {.11f, .15f, .19f});
        for (int face = 0; face < 8; ++face)
            for (int frame = 0; frame < 4; ++frame)
            {
                const float x = 120.f + frame * 290, y = 95.f + face * 90;
                line({x - 35, y}, {x + 35, y}, {.35f, .52f, .48f});
                SpriteMotion::State pose;
                pose.cycle = (frame + .5f) / 4;
                pose.moveWeight = 1;
                pose.runWeight = float(mode);
                Visuals::Sprite(x, y, 0, face, mode ? 4 : 1, 0, false, 0, &pose);
            }
        RenderBatch::Flush();
        capture(mode ? "hero-run-32.bmp" : "hero-walk-32.bmp");
    }
    running = false;
}
void CaptureRegionalAssets()
{
    draw();
    rect(0, 0, float(width), float(height), {.08f, .12f, .17f});
    constexpr int roles[] = {0, 1, 4};
    for (int village = 0; village < 5; ++village)
        for (int type = 0; type < 3; ++type)
        {
            float x = 115.f + village * 253, y = 225.f + type * 235;
            RenderBatch::PushMatrix();
            RenderBatch::Translatef(x, y, 0);
            RenderBatch::Scalef(.64f, .64f, 1);
            SettlementArt::Building(village, roles[type], 0, 0, false);
            RenderBatch::PopMatrix();
            text(x - 85, y + 26,
                 std::wstring(WorldLayout::Settlements()[village].name) + L" · " +
                     (type == 0   ? L"여관"
                      : type == 1 ? L"작업장"
                                  : L"성소"),
                 gold);
        }
    RenderBatch::Flush();
    capture("regional-buildings-15.bmp");
    running = false;
}
void CaptureStory()
{
    if (!RunStoryScenario(true))
        validationExit = 5;
    running = false;
}
void OnKey(GLFWwindow *, int w, int, int action, int)
{
    if (journey.Terminal() && !firstLevelMode)
        return;
    if (w < 0 || w > GLFW_KEY_LAST)
        return;
    if (action == GLFW_RELEASE)
    {
        keys[w] = false;
        return;
    }
    if (action != GLFW_PRESS)
        return;
    keys[w] = true;
    if (journalOpen)
    {
        if (w == 'J' || w == 'P' || w == 'E' || w == GLFW_KEY_ESCAPE)
            CloseJournal();
        else if (w == GLFW_KEY_LEFT)
            journalPage = (journalPage + Journey::Quest::PageTotal - 1) % Journey::Quest::PageTotal;
        else if (w == GLFW_KEY_RIGHT)
            journalPage = (journalPage + 1) % Journey::Quest::PageTotal;
        else if (w >= '1' && w <= '6')
            journalPage = int(w - '1');
        return;
    }
    if (w == GLFW_KEY_F1)
    {
        firstLevelMode = !firstLevelMode;
        dialog.clear();
        paused = false;
        std::fill(keys, std::end(keys), false);
        if (firstLevelMode)
        {
            auto p = firstWorld.GetPosition(firstWorld.Player().actor);
            camera = {p.x, p.y};
        }
        else
            reset();
        return;
    }
    if (firstLevelMode)
    {
        if (w == GLFW_KEY_ESCAPE)
        {
            paused = !paused;
            std::fill(keys, std::end(keys), false);
        }
        else if (w == GLFW_KEY_F2)
            postEnabled = !postEnabled;
        else if (w == 'Q' && paused)
            running = false;
        else if (w == 'R' && firstWorld.IsDead())
        {
            firstWorld.Respawn();
            camera = {.5f, .5f};
        }
        else if (w == 'R' && paused)
            reset();
        else if (!paused)
        {
            if (w == 'E')
                firstWorld.Pickup();
            else if (w == 'Q')
                firstWorld.UsePotion();
            else if (w == '1')
                firstWorld.SpendPoint(FirstLevel::Stat::Strength);
            else if (w == '2')
                firstWorld.SpendPoint(FirstLevel::Stat::Vitality);
            else if (w == '3')
                firstWorld.SpendPoint(FirstLevel::Stat::Guard);
        }
        return;
    }
    if (w == GLFW_KEY_ESCAPE)
    {
        paused = !paused;
        std::fill(keys, std::end(keys), false);
    }
    else if (w == GLFW_KEY_F2)
        postEnabled = !postEnabled;
    else if (w == 'R' && villageWorld.IsDead())
    {
        villageWorld.Respawn();
        camera = PlayerPosition();
    }
    else if (w == GLFW_KEY_SPACE && !paused && !dialog.empty())
        AdvanceDialogue();
    else if (w == 'F' && !paused && dialog.empty())
    {
        if (journey.Cavern())
            journey.Strike({PlayerPosition().x, PlayerPosition().y}, villageFacing, true);
        else
            villageWorld.CastSupport();
    }
    else if (w == 'J' && !paused && !villageWorld.IsDead())
        OpenJournal(journalPage);
    else if (w == 'P' && !paused && dialog.empty())
        RecordLandscape();
    else if (w == 'Q' && !paused)
        villageWorld.UsePotion();
    else if (w == '1' && !paused && !dialog.empty())
    {
        villageWorld.Buy(talkingNpc);
    }
    else if (w == '2' && !paused && !dialog.empty())
    {
        villageWorld.Heal(talkingNpc);
    }
    else if (w == 'E' && !paused)
        interact();
    else if (w == 'R' && (paused || finished || villageWorld.GetPhase() == Village::Phase::Stillness))
        reset();
    else if (w == 'Q' && paused)
        running = false;
}

void OnFramebufferSize(GLFWwindow *, int framebufferWidth, int framebufferHeight)
{
    if (framebufferWidth > 0 && framebufferHeight > 0)
    {
        width = framebufferWidth;
        height = framebufferHeight;
    }
}

void OnFocus(GLFWwindow *, int focused)
{
    active = focused == GLFW_TRUE;
    if (!active)
        std::fill(std::begin(keys), std::end(keys), false);
}

void OnIconify(GLFWwindow *, int minimized)
{
    iconified = minimized == GLFW_TRUE;
}

namespace
{
struct DesktopResources
{
    GLFWwindow *window = nullptr;
    HFONT font = nullptr;
    HGDIOBJ previousFont = nullptr;
    bool initialized = false;

    ~DesktopResources()
    {
        if (dc && previousFont && previousFont != HGDI_ERROR)
            SelectObject(dc, previousFont);
        if (font)
            DeleteObject(font);
        if (dc)
        {
            DeleteDC(dc);
            dc = nullptr;
        }
        if (window)
            glfwDestroyWindow(window);
        if (initialized)
            glfwTerminate();
    }
};
} // namespace

// Grid search uses the actual collision query; validates all quest sites are reachable.
float routeDistance(V start, V goal)
{
    const int nx = int((MAX_X - MIN_X) * 2) + 1, ny = int((MAX_Y - MIN_Y) * 2) + 1;
    auto point = [](int x, int y) { return V{MIN_X + x * .5f, MIN_Y + y * .5f}; };
    int sx = int(std::round((start.x - MIN_X) * 2)), sy = int(std::round((start.y - MIN_Y) * 2));
    std::vector<float> distances(nx * ny, -1);
    std::queue<int> queue;
    queue.push(sy * nx + sx);
    distances[sy * nx + sx] = 0;
    while (!queue.empty())
    {
        int cell = queue.front();
        queue.pop();
        int x = cell % nx, y = cell / nx;
        if (length(point(x, y) - goal) < 1.5f)
            return distances[cell];
        const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
        for (int i = 0; i < 4; i++)
        {
            int xx = x + dx[i], yy = y + dy[i];
            if (xx < 0 || xx >= nx || yy < 0 || yy >= ny)
                continue;
            int next = yy * nx + xx;
            if (distances[next] >= 0 || blocked(point(xx, yy)))
                continue;
            distances[next] = distances[cell] + .5f;
            queue.push(next);
        }
    }
    return -1;
}
bool VerifyCondition(bool condition, const char *expression, int line)
{
    if (!condition)
    {
        std::ofstream failure("self-test-failure.txt");
        failure << "line=" << line << " condition=" << expression << "\n";
    }
    return condition;
}
#define VERIFY_TEST(...)                                                                                     \
    do                                                                                                       \
    {                                                                                                        \
        if (!VerifyCondition(bool(__VA_ARGS__), #__VA_ARGS__, __LINE__))                                     \
            return 3;                                                                                        \
    } while (false)
int tests()
{
    firstLevelMode = false;
    initWorld();
    auto bruteBlocked = [](V point) {
        if (point.x < MIN_X || point.x > MAX_X || point.y < MIN_Y || point.y > MAX_Y || lake(point))
            return true;
        for (const auto &object : objects)
        {
            if (!ActorActive(object.actor))
                continue;
            auto p = ActorPosition(object.actor);
            if (object.type == 1 && fabsf(point.x - p.x) < 1.55f && fabsf(point.y - p.y) < 1.45f)
                return true;
            if (object.type == 0 && length(point - p) < .45f)
                return true;
        }
        return false;
    };
    for (int y = -39; y < 35; y += 3)
        for (int x = -39; x < 43; x += 3)
            VERIFY_TEST(blocked({float(x), float(y)}) == bruteBlocked({float(x), float(y)}));
    auto &house = *tutorialScene.Find(objects[0].actor);
    auto original = house.GetWorldPosition();
    house.SetWorldPosition({12, 12});
    RebuildCollisionGrid();
    VERIFY_TEST(blocked({12, 12}));
    house.SetEnabled(false);
    RebuildCollisionGrid();
    VERIFY_TEST(blocked({12, 12}) == bruteBlocked({12, 12}));
    house.SetEnabled(true);
    house.SetWorldPosition(original);
    RebuildCollisionGrid();
    VERIFY_TEST(npcs.size() == WorldLayout::CitizenCount);
    VERIFY_TEST((MAX_X - MIN_X) * (MAX_Y - MIN_Y) == WorldLayout::MapWidth * WorldLayout::MapHeight);
    VERIFY_TEST(beasts.size() == 15);
    for (int i = 0; i < NPC_COUNT; i++)
    {
        if (!WorldLayout::ResidentPresent(i))
            continue;
        VERIFY_TEST(!blocked(ActorPosition(npcActors[i])));
        VERIFY_TEST(!npcHidden(ActorPosition(npcActors[i])));
        VERIFY_TEST(routeDistance(PlayerPosition(), ActorPosition(npcActors[i])) >= 0);
        SetPlayerPosition(ActorPosition(npcActors[i]));
        VERIFY_TEST(nearest() == i);
    }
    for (int village = 1; village < WorldLayout::VillageCount; ++village)
    {
        auto a = WorldLayout::Plaza(village - 1), b = WorldLayout::Plaza(village);
        for (int step = 0; step <= 248; ++step)
        {
            float t = step / 248.f;
            V point{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
            if (blocked(point))
            {
                std::ofstream detail("road-block.txt");
                detail << "edge=" << village << " x=" << point.x << " y=" << point.y
                       << " water=" << lake(point) << "\n";
                for (const auto &object : objects)
                    if (length(ActorPosition(object.actor) - point) < 5)
                        detail << "object=" << object.type << " id=" << object.id
                               << " x=" << ActorPosition(object.actor).x
                               << " y=" << ActorPosition(object.actor).y << "\n";
            }
            VERIFY_TEST(!blocked(point));
        }
    }
    reset();
    VERIFY_TEST(tutorialScene.IsValid());
    auto count = tutorialScene.Size();
    auto &group = *tutorialScene.Find(characterGroup);
    V beforeGroup = PlayerPosition();
    group.SetLocalPosition({1, 2});
    VERIFY_TEST(length(PlayerPosition() - beforeGroup - V{1, 2}) < .001f);
    group.SetLocalPosition({0, 0});
    group.SetEnabled(false);
    V beforeDisabled = ActorPosition(beasts[0].actor);
    updateWildlife(.1f);
    VERIFY_TEST(length(ActorPosition(beasts[0].actor) - beforeDisabled) < .001f);
    group.SetEnabled(true);
    VERIFY_TEST(tutorialScene.Size() == count);
    V first = ActorPosition(beasts[0].actor);
    for (int i = 0; i < 300; i++)
        updateWildlife(.02f);
    VERIFY_TEST(length(ActorPosition(beasts[0].actor) - first) > .01f);
    for (auto &a : beasts)
        VERIFY_TEST(!blocked(ActorPosition(a.actor)));
    SetPlayerPosition(ActorPosition(beasts[0].actor) + V{1, 0});
    updateWildlife(.02f);
    VERIFY_TEST(beasts[0].fleeing);
    reset();
    float route = 0;
    V stops[] = {
        PlayerPosition(), ActorPosition(npcActors[0]), {-10, 27}, ActorPosition(npcActors[0]), {10, -5}};
    for (size_t i = 0; i + 1 < std::size(stops); i++)
    {
        float d = routeDistance(stops[i], stops[i + 1]);
        VERIFY_TEST(d >= 0);
        route += d;
    }
    VERIFY_TEST(route / 3.1f + 180 < 300);
    std::ofstream report("self-test-report.txt");
    report << "Collision-aware route distance: " << route
           << " m\nIntro-only walking plus interaction allowance: " << route / 3.1f + 180 << " seconds\n";
    VERIFY_TEST(!blocked(ActorPosition(shrineActor)));
    VERIFY_TEST(!blocked(ActorPosition(seedActor)));
    VERIFY_TEST(!blocked(PlayerPosition()));
    VERIFY_TEST(blocked({16, -7}));
    VERIFY_TEST(RunStoryScenario(false));
    reset();
    VERIFY_TEST(journey.Step() == 0 && !finished && dialog.empty() && !journalOpen);
    float e = elapsed;
    paused = true;
    update(1);
    VERIFY_TEST(elapsed == e);
    paused = false;
    keys['W'] = true;
    V before = PlayerPosition();
    update(.1f);
    VERIFY_TEST(PlayerPosition().x < before.x && PlayerPosition().y < before.y);
    keys['W'] = false;
    reset();
    keys['W'] = true;
    update(.1f);
    float straight = length(PlayerPosition() - V{0, 2});
    reset();
    keys['W'] = keys['D'] = true;
    update(.1f);
    VERIFY_TEST(fabsf(length(PlayerPosition() - V{0, 2}) - straight) < .001f);
    reset();
    keys['W'] = keys[GLFW_KEY_LEFT_SHIFT] = true;
    update(.1f);
    VERIFY_TEST(length(PlayerPosition() - V{0, 2}) > straight * 1.5f && heroSpriteMotion.runWeight > .5f);

    reset();
    openDialog(L"test", L"test");
    V stationary = PlayerPosition();
    keys['W'] = true;
    update(.1f);
    VERIFY_TEST(length(PlayerPosition() - stationary) < .001f && elapsed > .09f);
    openDialog(L"test", L"마렌: 첫 번째 말. / 휘: 두 번째 답. / 마렌: 마지막 말.");
    VERIFY_TEST(dialogPages.size() == 3 && dialogPage == 0);
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    VERIFY_TEST(dialogPage == 1 && !dialog.empty());
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_REPEAT, 0);
    VERIFY_TEST(dialogPage == 1);
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    VERIFY_TEST(dialogPage == 2);
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    update(.016f);
    VERIFY_TEST(dialog.empty() && !keys[GLFW_KEY_SPACE] && villageWorld.AttackTime() == 0);
    OnKey(nullptr, GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
    VERIFY_TEST(PaginateDialogue(std::wstring(250, L'가')).size() == 3);
    const auto continuation = PaginateDialogue(L"휘: " + std::wstring(210, L'가'));
    VERIFY_TEST(continuation.size() == 3 && continuation[1].find(L"휘:") == 0);

    reset();
    // Exercise the actual WASD update at normal speed along all four road edges.
    for (int village = 1; village < WorldLayout::VillageCount; ++village)
    {
        reset();
        for (const auto &monster : villageWorld.Monsters())
            tutorialScene.Find(monster.actor)->SetEnabled(false);
        auto start = WorldLayout::Plaza(village - 1), goal = WorldLayout::Plaza(village);
        SetPlayerPosition({start.x, start.y});
        keys['A'] = village == 1;
        keys['W'] = village == 2 || village == 3;
        keys['D'] = village == 4;
        const float seconds = std::hypot(goal.x - start.x, goal.y - start.y) / 3.1f;
        for (int step = 0; step < int(seconds / .05f); ++step)
            update(.05f);
        update(seconds - int(seconds / .05f) * .05f);
        VERIFY_TEST(length(PlayerPosition() - V{goal.x, goal.y}) < .02f);
    }
    reset();
    report << "PASS: four clear plaza roads, actual WASD normal-speed travel=18-27 seconds per connected "
              "edge.\n";
    report << "PASS: 65 NPC interactions/reachability, five connected villages, 15 wildlife spawns, "
              "movement/collision/flee behavior.\n";
    report << "PASS: quest order, premature interaction, reachability, collision, pause, movement, diagonal "
              "speed, dialog lock, restart.\n";
    report << "PASS: v3 five regions, actual sword combat, Miel escort, six records and terminal ending.\n";
    std::string villageReport;
    bool villageOkay = villageWorld.RunTests(villageReport);
    report << villageReport;
    report.flush();
    VERIFY_TEST(villageOkay);
    return 0;
}

#undef VERIFY_TEST
void PublishMonitoring()
{
    Profiler::Scope scope("monitor_collect");
    const char *phases[] = {"daily", "warning", "evacuation", "stillness"};
    const char *reactions[] = {"leave", "family", "stay", "help", "close_shop", "share_bread"};
    const char *services[] = {"none", "merchant", "cleric", "baker"};
    std::vector<Monitor::Region> regions;
    bool simulated = !firstLevelMode && !paused && !journalOpen && active && !villageWorld.IsDead();
    for (int index = 0; index < WorldLayout::VillageCount; ++index)
    {
        Monitor::Region village;
        village.id = WorldLayout::Settlements()[index].id;
        village.name = WorldLayout::Settlements()[index].name;
        village.kind = "village";
        village.phase = index == WorldLayout::StoryVillage ? phases[int(villageWorld.GetPhase())] : "daily";
        village.simulated = simulated;
        const auto &stats = villageWorld.Statistics()[index];
        village.hasAtmosphere = true;
        village.present = stats.present;
        village.rumors = stats.rumors;
        village.calm = stats.calm;
        village.fear = stats.fear;
        village.trust = stats.trust;
        village.hope = stats.hope;
        village.mood = stats.mood;
        village.walking = stats.walking;
        village.idle = stats.idle;
        village.talking = stats.talking;
        village.frozen = stats.frozen;
        for (const auto &receipt : villageWorld.Receipts())
            if (receipt.village == index)
                village.deliveries.push_back(
                    {receipt.carrier, receipt.rumor, receipt.time, receipt.position.x, receipt.position.y});
        for (size_t i = 0; i < villageWorld.Citizens().size(); ++i)
        {
            const auto &citizen = villageWorld.Citizens()[i];
            if (citizen.homeVillage != index || !WorldLayout::ResidentPresent(int(i)))
                continue;
            Monitor::Npc npc;
            npc.actor = citizen.actor;
            npc.name = npcs[i].name;
            auto position = ActorPosition(citizen.actor);
            npc.x = position.x;
            npc.y = position.y;
            npc.active = ActorActive(citizen.actor);
            npc.recorded = citizen.recorded;
            npc.reaction = reactions[int(citizen.reaction)];
            npc.service = services[int(citizen.service)];
            npc.state = !npc.active                                                  ? "inactive"
                        : citizen.frozen                                             ? "frozen"
                        : !firstLevelMode && !dialog.empty() && talkingNpc == int(i) ? "talking"
                        : citizen.walking                                            ? "walking"
                                                                                     : "idle";
            npc.behavior = villageWorld.Behavior(int(i));
            const auto &profile = RegionalLife::Get(citizen.homeVillage, int(i) % 20);
            npc.occupation = profile.role;
            npc.biography = profile.biography;
            npc.routine = int(profile.routine);
            npc.scheduleVisit = citizen.dailyVisit;
            npc.walkSpeed = citizen.walkingSpeed;
            npc.facing = citizen.facing;
            npc.goalX = citizen.goal.x;
            npc.goalY = citizen.goal.y;
            npc.courier = citizen.courier;
            npc.rumors = citizen.rumors;
            npc.homeVillage = village.id;
            int here = WorldLayout::VillageAt({position.x, position.y});
            npc.currentVillage = here >= 0 ? WorldLayout::Settlements()[here].id : "wilderness";
            npc.destination =
                citizen.destination >= 0 ? WorldLayout::Settlements()[citizen.destination].id : "";
            village.npcs.push_back(std::move(npc));
        }
        regions.push_back(std::move(village));
    }
    Monitor::Region wilderness;
    wilderness.id = "wilderness";
    wilderness.kind = "world";
    wilderness.name = L"마을 사이 숲길";
    wilderness.phase = "hunting";
    wilderness.simulated = simulated;
    wilderness.monstersTotal = int(villageWorld.Monsters().size());
    wilderness.respawns = villageWorld.Respawns();
    for (const auto &monster : villageWorld.Monsters())
        if (monster.health > 0 && ActorActive(monster.actor))
            ++wilderness.monstersAlive;
    for (const auto &beast : beasts)
        if (ActorActive(beast.actor))
            ++wilderness.wildlife;
    regions.push_back(std::move(wilderness));
    Monitor::Region hunting;
    hunting.id = "first_level";
    hunting.kind = "hunting_ground";
    hunting.name = L"첫 사냥터";
    hunting.phase = firstWorld.IsComplete() ? "complete" : "hunting";
    hunting.simulated = firstLevelMode && !paused && active && !firstWorld.IsDead();
    hunting.monstersTotal = int(firstWorld.Enemies().size());
    for (const auto &enemy : firstWorld.Enemies())
        if (enemy.alive && firstWorld.IsActive(enemy.actor))
            ++hunting.monstersAlive;
    regions.push_back(std::move(hunting));
    int current = villageWorld.CurrentVillage();
    Monitor::Progression progress;
    progress.enabled = true;
    progress.step = journey.Step();
    progress.steps = Journey::Quest::ChapterSteps;
    progress.stage = journey.StageKey();
    progress.objective = journey.Objective();
    progress.contracts = journey.ContractsCompleted();
    progress.kills = journey.ContractKills();
    progress.rewardCoins = journey.RewardCoins();
    progress.supplies = journey.CarryingSupplies();
    progress.rescued = villageWorld.RescuedCount();
    progress.repeatable = journey.RepeatableActive();
    progress.coreHealth = journey.CoreHealth();
    progress.hwiFade = journey.Fade();
    progress.pages = journey.PageCount();
    progress.people = journey.PeopleUnlocked();
    progress.ending = journey.Terminal();
    progress.clusters = 0;
    for (int i = 0; i < 3; ++i)
        if (journey.CrystalHealth(i) > 0)
            ++progress.clusters;
    progress.wary = villageWorld.Familiar().wary;
    progress.disaster = villageWorld.DisasterKind();
    Monitor::Publish(regions,
                     firstLevelMode ? "first_level"
                     : current >= 0 ? WorldLayout::Settlements()[current].id
                                    : "wilderness",
                     paused || journalOpen, progress);
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR command, int)
{
    if (wcsstr(command, L"--self-test"))
    {
        int legacy = tests();
        std::string report;
        FirstLevel::World tested;
        bool okay = tested.RunTests(report);
        okay = AssetCache::RunTests(report) && okay;
        okay = Scene::SceneGraph::RunTests(report) && okay;
        okay = DrawStats::RunTests(report) && okay;
        okay = RenderBatch::RunTests(report) && okay;
        okay = Profiler::RunTests(report) && okay;
        okay = Monitor::RunTests(report) && okay;
        okay = Journey::Quest::RunTests(report) && okay;
        okay = WorldLayout::RunTests(report) && okay;
        okay = CharacterMotion::RunTests(report) && okay;
        okay = SpriteMotion::RunTests(report) && okay;
        okay = SurfaceTransitions::RunTests(report) && okay;
        okay = RegionalLife::RunTests(report) && okay;
        okay = SettlementArt::RunTests(report) && okay;
        okay = JournalArt::RunTests(report) && okay;
        okay = Visuals::RunTests(report) && okay;
        std::ofstream file("first-level-test-report.txt");
        file << report;
        return legacy == 0 && okay ? 0 : 3;
    }
    constexpr wchar_t storyMonitorFlag[] = L"--story-monitor-test";
    if (const auto *testFlag = wcsstr(command, storyMonitorFlag))
    {
        const auto *suffix = testFlag + std::size(storyMonitorFlag) - 1;
        const long port = *suffix == L'=' ? std::wcstol(suffix + 1, nullptr, 10) : 8765;
        if (port < 1 || port > 65535)
            return 5;
        firstWorld.Generate(42);
        Monitor::Initialize(true, static_cast<unsigned short>(port));
        scenarioMonitoring = true;
        bool okay = RunStoryScenario(false);
        Monitor::Shutdown();
        return okay ? 0 : 5;
    }
    if (wcsstr(command, L"--monitor-test"))
    {
        initWorld();
        firstWorld.Generate(42);
        Monitor::Initialize(true);
        for (int i = 0; i < 10; ++i)
        {
            if (i == 2 || i == 4 || i == 6)
                villageWorld.AdvanceEvent();
            if (i == 8)
                firstLevelMode = true;
            for (int step = 0; step < 60; ++step)
                villageWorld.Update(.1f);
            PublishMonitoring();
            Sleep(600);
        }
        Monitor::Shutdown();
        return 0;
    }
    const bool benchmarkMode = wcsstr(command, L"--benchmark") != nullptr;
    const bool shot = wcsstr(command, L"--capture") != nullptr;
    const bool windowTest = wcsstr(command, L"--window-test") != nullptr;
    const bool hidden = benchmarkMode || shot || windowTest;
    DrawStats::InitializeConsole(hidden);
    auto windowError = [hidden](const wchar_t *message, int status) {
        if (!hidden)
            MessageBoxW(nullptr, message, L"GSE", MB_ICONERROR);
        return status;
    };
    glfwSetErrorCallback([](int code, const char *description) {
        std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
    });
    DesktopResources desktop;
    desktop.initialized = glfwInit() == GLFW_TRUE;
    if (!desktop.initialized)
        return windowError(L"GLFW를 초기화하지 못했습니다.", 1);

    // Request a legacy-compatible context: the renderer uses GLSL 120 and fixed-function GL.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DEPTH_BITS, 0);
    glfwWindowHint(GLFW_STENCIL_BITS, 0);
    glfwWindowHint(GLFW_ALPHA_BITS, 8);
    desktop.window = glfwCreateWindow(width, height, u8"GSE · 잿빛 여울 — 튜토리얼", nullptr, nullptr);
    if (!desktop.window)
        return windowError(L"GLFW에서 호환 OpenGL 창을 만들지 못했습니다. 그래픽 드라이버를 확인하세요.", 2);
    auto *window = desktop.window;
    glfwMakeContextCurrent(window);
    if (glfwGetCurrentContext() != window)
        return windowError(L"OpenGL 컨텍스트를 활성화하지 못했습니다.", 2);
    glfwSetWindowSizeLimits(window, 1000, 720, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwSetFramebufferSizeCallback(window, OnFramebufferSize);
    glfwSetWindowFocusCallback(window, OnFocus);
    glfwSetWindowIconifyCallback(window, OnIconify);
    glfwSetKeyCallback(window, OnKey);
    int framebufferWidth = 0, framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    OnFramebufferSize(window, framebufferWidth, framebufferHeight);

    // GDI is only the Korean glyph rasterizer; it no longer owns the window or the GL context.
    dc = CreateCompatibleDC(nullptr);
    desktop.font =
        CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, HANGUL_CHARSET, OUT_DEFAULT_PRECIS,
                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Malgun Gothic");
    if (!dc || !desktop.font)
        return windowError(L"한글 글꼴을 초기화하지 못했습니다.", 2);
    desktop.previousFont = SelectObject(dc, desktop.font);
    if (!desktop.previousFont || desktop.previousFont == HGDI_ERROR)
        return windowError(L"한글 글꼴을 선택하지 못했습니다.", 2);

    if (windowTest)
    {
        glfwSetWindowSize(window, 1100, 740);
        glfwPollEvents();
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        OnKey(window, GLFW_KEY_W, 0, GLFW_PRESS, 0);
        const bool pressed = keys[GLFW_KEY_W];
        OnKey(window, GLFW_KEY_W, 0, GLFW_RELEASE, 0);
        const bool released = !keys[GLFW_KEY_W];
        OnKey(window, GLFW_KEY_LEFT_SHIFT, 0, GLFW_PRESS, 0);
        OnFocus(window, GLFW_FALSE);
        const bool cleared = !active && !keys[GLFW_KEY_LEFT_SHIFT];
        OnFocus(window, GLFW_TRUE);
        OnKey(window, GLFW_KEY_ESCAPE, 0, GLFW_PRESS, 0);
        OnKey(window, GLFW_KEY_ESCAPE, 0, GLFW_REPEAT, 0);
        const bool resized = framebufferWidth == 1100 && framebufferHeight == 740 &&
                             width == framebufferWidth && height == framebufferHeight;
        const bool okay = pressed && released && cleared && paused && resized;
        std::ofstream report("glfw-window-test.txt");
        report << (okay ? "PASS" : "FAIL") << " GLFW " << glfwGetVersionString() << "; framebuffer=" << width
               << "x" << height << "; input=" << (pressed && released && cleared && paused) << "\n";
        return okay ? 0 : 6;
    }
    bool profileEnabled = wcsstr(command, L"--no-profile") == nullptr;
    bool profileConsole = wcsstr(command, L"--quiet-profile") == nullptr;
    unsigned profileSeed = (benchmarkMode || wcsstr(command, L"--capture-level"))
                               ? 42u
                               : static_cast<unsigned>(GetTickCount64());
    Profiler::Initialize(
        profileEnabled, profileConsole,
        (wcsstr(command, L"--tutorial") || wcsstr(command, L"--benchmark-region") ||
         (!benchmarkMode && !wcsstr(command, L"--level1") && !wcsstr(command, L"--capture-level")) ||
         (wcsstr(command, L"--capture") && !wcsstr(command, L"--capture-level")))
            ? "tutorial"
            : "level1",
        profileSeed, width, height);
    Profiler::Event("launch_arguments",
                    std::string(profileConsole ? "console=on" : "console=off") +
                        (benchmarkMode ? ";benchmark=on;fixed_step=1/60" : ";benchmark=off") +
                        (wcsstr(command, L"--no-post") ? ";postprocess=off" : ";postprocess=on"));
    Profiler::Event("window_backend", "glfw");
    if (!RenderBatch::Initialize())
    {
        Profiler::Event("renderer_initialization_failed", "VBO, instancing, or shaders unavailable");
        Profiler::Shutdown();
        return windowError(L"GPU 배칭 렌더러를 초기화하지 못했습니다. OpenGL 드라이버를 확인해 주세요.", 4);
    }
    graphicsReady = true;
    AssetCache::Initialize();
    Visuals::Initialize();
    SceneModels::Initialize();
    SettlementArt::Initialize();
    JournalArt::Initialize();
    initWorld();
    bool motionShot = wcsstr(command, L"--capture-motion") != nullptr;
    bool naturalShot = wcsstr(command, L"--capture-natural") != nullptr;
    bool artShot = wcsstr(command, L"--capture-art-v8") != nullptr;
    bool regionalShot = wcsstr(command, L"--capture-region") != nullptr;
    bool storyShot = wcsstr(command, L"--capture-story") != nullptr;
    bool levelShot = wcsstr(command, L"--capture-level") != nullptr;
    firstLevelMode = levelShot || (!shot && !wcsstr(command, L"--tutorial") &&
                                   (benchmarkMode || wcsstr(command, L"--level1")));
    firstWorld.Generate(profileSeed);
    if (wcsstr(command, L"--benchmark-region"))
    {
        firstLevelMode = false;
        SetPlayerPosition({0, 2});
        camera = PlayerPosition();
        for (int i = 0; i < 600; ++i)
            villageWorld.Update(.1f);
        villageWorld.Respawn();
        SetPlayerPosition(Relocate({-10, 31}));
        camera = PlayerPosition();
    }
    if (wcsstr(command, L"--benchmark-rapid"))
    {
        firstLevelMode = false;
        villageWorld.AdvanceEvent();
        villageWorld.AdvanceEvent();
        SetPlayerPosition(Relocate({-62, -13}));
        camera = PlayerPosition();
        for (int i = 0; i < 20; ++i)
            villageWorld.Update(.1f);
        Profiler::Event("benchmark_scenario", "story_v3_silver_rapid_expansion");
    }
    if (firstLevelMode)
    {
        camera = {.5f, .5f};
    }
    const bool monitorEnabled =
        !wcsstr(command, L"--no-monitor") && !shot && (!benchmarkMode || wcsstr(command, L"--monitor"));
    Monitor::Initialize(monitorEnabled);
    if (monitorEnabled && !hidden && !wcsstr(command, L"--no-monitor-window"))
        Monitor::OpenWindow();
    if (!hidden)
    {
        glfwShowWindow(window);
        OnFocus(window, glfwGetWindowAttrib(window, GLFW_FOCUSED));
    }
    if (wcsstr(command, L"--no-post"))
        postEnabled = false;
    const bool bench = benchmarkMode;
    int benchFrames = 0;
    double benchTotal = 0;
    auto last = std::chrono::steady_clock::now();
    while (running && !glfwWindowShouldClose(window))
    {
        if (iconified && !hidden)
        {
            glfwWaitEventsTimeout(.1);
            last = std::chrono::steady_clock::now();
            continue;
        }
        Profiler::BeginFrame();
        auto inputStart = Profiler::Clock::now();
        glfwPollEvents();
        Profiler::Time(
            "input_dispatch",
            std::chrono::duration<double, std::milli>(Profiler::Clock::now() - inputStart).count());
        auto now = std::chrono::steady_clock::now();
        float rawDt = std::chrono::duration<float>(now - last).count();
        Profiler::Add("elapsed_since_update_ms", double(rawDt) * 1000);
        Profiler::Add("simulation_dt_clamped", rawDt > .05f ? 1 : 0);
        float dt = std::min(.05f, rawDt);
        last = now;
        {
            Profiler::Scope scope("game_update");
            update(benchmarkMode ? 1.f / 60 : dt);
        }
        {
            Profiler::GpuScope gpu("render_total");
            draw();
        }
        if (artShot)
            CaptureRegionalAssets();
        else if (naturalShot)
            CaptureNaturalMotion();
        else if (motionShot)
            CaptureMotion();
        else if (regionalShot)
        {
            for (int step = 0; step < 120; ++step)
                villageWorld.Update(.1f);
            for (int village = 0; village < WorldLayout::VillageCount; ++village)
            {
                auto base = WorldLayout::Settlements()[village].center;
                SetPlayerPosition({base.x, base.y + 2});
                camera = PlayerPosition();
                draw();
                capture(("region-village-" + std::to_string(village + 1) + ".bmp").c_str());
                if (village == 1)
                    camera = {base.x + 8, base.y + 3};
                if (village == 2)
                    camera = {base.x + 5, base.y - 1};
                captureSketch = true;
                draw();
                capture(("art-village-" + std::to_string(village + 1) + ".bmp").c_str());
                captureSketch = false;
            }
            SetPlayerPosition(Relocate({-10, 31}));
            camera = PlayerPosition();
            draw();
            capture("region-forest-road.bmp");
            SetPlayerPosition({0, 2});
            for (int i = 0; i < 600; ++i)
                villageWorld.Update(.1f);
            auto plaza = WorldLayout::Plaza(0);
            SetPlayerPosition({plaza.x, plaza.y});
            camera = PlayerPosition();
            draw();
            capture("region-couriers.bmp");
            std::ofstream report("regional-render-report.txt");
            report << "villages=5 residents=" << villageWorld.Citizens().size()
                   << " monsters=" << villageWorld.Monsters().size()
                   << " physical_rumor_receipts=" << villageWorld.Receipts().size()
                   << "\nGL=" << glGetString(GL_VERSION) << "\nRenderer=" << glGetString(GL_RENDERER) << "\n";
            running = false;
        }
        else if (storyShot)
            CaptureStory();
        else if (levelShot)
        {
            capture("level1-start.bmp");
            firstWorld.Attack();
            worldTime = .12f;
            draw();
            capture("level1-attack.bmp");
            firstWorld.Pickup();
            firstWorld.AwardExperience(60);
            draw();
            capture("level1-growth.bmp");
            firstWorld.SpendPoint(FirstLevel::Stat::Strength);
            draw();
            capture("level1-complete.bmp");
            width = 1000;
            height = 720;
            draw();
            capture("level1-small.bmp");
            const auto &cache = AssetCache::Stats();
            std::ofstream report("level1-render-report.txt");
            report << "Post=" << Visuals::PostAvailable() << " Water/Fire=" << Visuals::EffectsAvailable()
                   << "\nCache loaded=" << cache.loaded << " generated=" << cache.generated
                   << " writeFailures=" << cache.writeFailures << "\n";
            running = false;
        }
        else if (shot)
        {
            std::ofstream renderReport("render-report.txt");
            renderReport << "GL: " << glGetString(GL_VERSION) << "\nRenderer: " << glGetString(GL_RENDERER)
                         << "\nPost shader: " << Visuals::PostAvailable() << "\n";
            capture("tutorial-village.bmp");
            Visuals::SaveAtlas("sprite-atlas.bmp");
            postEnabled = false;
            draw();
            capture("tutorial-post-off.bmp");
            postEnabled = true;
            moving = true;
            worldTime = .08f;
            draw();
            capture("tutorial-walk-a.bmp");
            worldTime = .4f;
            draw();
            capture("tutorial-walk-b.bmp");
            moving = false;
            SetPlayerPosition({-11, -10});
            camera = PlayerPosition();
            worldTime = 2;
            draw();
            capture("tutorial-wildlife.bmp");
            SetPlayerPosition(ActorPosition(shrineActor) + V{-1, 0});
            camera = {10, -5};

            draw();
            capture("tutorial-lake.bmp");
            reset();
            SetPlayerPosition(ActorPosition(npcActors[0]) + V{0, 1});
            camera = PlayerPosition();
            interact();
            draw();
            capture("tutorial-dialog.bmp");
            reset();
            villageWorld.AdvanceEvent();
            for (int i = 0; i < 100; ++i)
                villageWorld.Update(.1f);
            SetPlayerPosition(ActorPosition(npcActors[WorldLayout::Merchant]));
            camera = PlayerPosition();
            interact();
            draw();
            capture("village-merchant.bmp");
            dialog.clear();
            talkingNpc = -1;
            villageWorld.AdvanceEvent();
            for (int i = 0; i < 550; ++i)
                villageWorld.Update(.1f);
            camera = {0, 18};
            draw();
            capture("village-evacuation.bmp");
            villageWorld.AdvanceEvent();
            villageWorld.Update(.1f);
            SetPlayerPosition({0, -13});
            camera = Relocate({-62, -16});
            draw();
            capture("village-stillness.bmp");
            reset();
            width = 1000;
            height = 720;
            draw();
            capture("tutorial-small.bmp");
            running = false;
        }
        if (bench)
        {
            {
                Profiler::Scope wait("benchmark_gpu_wait");
                glFinish();
            }
            auto end = std::chrono::steady_clock::now();
            if (benchFrames >= 20)
                benchTotal += std::chrono::duration<double, std::milli>(end - now).count();
            if (++benchFrames == 140)
            {
                std::ofstream o("benchmark-report.txt");
                o << "120 measured frames (20 warmup), 1280x800, scene + post + UI: " << benchTotal / 120
                  << " ms/frame; GPU=" << glGetString(GL_RENDERER) << "\n";
                running = false;
            }
        }
        {
            Profiler::Scope scope("present_wait");
            glfwSwapBuffers(window);
        }
        if (wcsstr(command, L"--validate-render"))
        {
            unsigned errors = 0;
            for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError())
            {
                ++errors;
                Profiler::Event("opengl_error", std::to_string(error));
            }
            Profiler::Add("opengl_errors", errors);
        }
        Profiler::Add("viewport_width", width);
        Profiler::Add("viewport_height", height);
        Profiler::Add("postprocess_enabled", postEnabled ? 1 : 0);
        Profiler::Add("journal_open", journalOpen ? 1 : 0);
        Profiler::Add("journey_stage", journey.Step());
        Profiler::Add("story_contracts_completed", journey.ContractsCompleted());
        Profiler::Add("story_family_rescued", villageWorld.RescuedCount());
        Profiler::Add("companion_wary", villageWorld.Familiar().wary ? 1 : 0);
        Profiler::Add("desaturation_radius_m", villageWorld.DesaturationRadius());
        Profiler::Add("journal_pages_unlocked", journey.PageCount());
        Profiler::Add("map_seed", firstWorld.Seed());
        Profiler::Add("scene_mode", firstLevelMode ? 1 : 0);
        Profiler::Add("actor_count",
                      double(firstLevelMode ? firstWorld.GetScene().Size() : tutorialScene.Size()));
        if (Monitor::Due())
            PublishMonitoring();
        Profiler::EndFrame();
    }
    tutorialTerrain.Clear();
    frozenTerrain.Clear();
    Monitor::Shutdown();
    Profiler::Shutdown();
    JournalArt::Shutdown();
    LevelView::Shutdown();
    RenderBatch::Shutdown();
    Visuals::Shutdown();
    return validationExit;
}
