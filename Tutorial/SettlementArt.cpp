#include "SettlementArt.h"
#include "CottageModel.h"
#include "Visuals.h"
#include "Isometric.h"
#include "RenderBatch.h"
#include "AssetCache.h"
#include "Profiler.h"
#include "EmbeddedImage.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <vector>
namespace SettlementArt
{
namespace
{
struct Point
{
    float x, y, z;
};
struct Color
{
    float r, g, b;
};
using Mesh = std::vector<RenderBatch::ModelVertex>;
constexpr Color ink{.075f, .12f, .19f}, wood{.24f, .25f, .25f}, grain{.42f, .40f, .33f},
    stone{.39f, .47f, .49f}, gold{.87f, .65f, .29f}, teal{.24f, .67f, .65f};
std::array<unsigned, 80> buildings{};
std::array<unsigned, size_t(Prop::Count) * 10> props{};
struct PaintedBounds
{
    float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
};
std::array<PaintedBounds, size_t(Prop::Count) * 5> propBounds{};
std::array<PaintedBounds, 40> buildingBounds{};
std::array<std::array<unsigned char, 64 * 64>, 15> buildingAlpha{};
bool visibilityReady = false;
void Triangle(Mesh &mesh, Point a, Point b, Point c, Color color)
{
    for (auto p : {a, b, c})
    {
        auto s = Isometric::Project(p.x, p.y, p.z);
        mesh.push_back({s.x, s.y, color.r, color.g, color.b, 1, 0});
    }
}
void Quad(Mesh &m, Point a, Point b, Point c, Point d, Color color)
{
    Triangle(m, a, b, c, color);
    Triangle(m, a, c, d, color);
}
void Box(Mesh &m, float x, float y, float width, float depth, float low, float high, Color color)
{
    Quad(m, {x, y + depth, low}, {x + width, y + depth, low}, {x + width, y + depth, high},
         {x, y + depth, high}, color);
    Quad(m, {x + width, y + depth, low}, {x + width, y, low}, {x + width, y, high},
         {x + width, y + depth, high}, {color.r * .64f, color.g * .7f, color.b * .8f});
    Quad(m, {x, y, high}, {x + width, y, high}, {x + width, y + depth, high}, {x, y + depth, high},
         {std::min(1.f, color.r * 1.2f), std::min(1.f, color.g * 1.18f), std::min(1.f, color.b * 1.15f)});
}
void Disc(Mesh &m, float radius, float z, Color color)
{
    for (int i = 0; i < 24; ++i)
    {
        float a = i * 6.2831853f / 24, b = (i + 1) * 6.2831853f / 24;
        Triangle(m, {0, 0, z}, {std::cos(a) * radius, std::sin(a) * radius, z},
                 {std::cos(b) * radius, std::sin(b) * radius, z}, color);
    }
}
void Barrel(Mesh &m, float x, float y)
{
    for (int i = 0; i < 12; ++i)
    {
        float a = i * 6.2831853f / 12, b = (i + 1) * 6.2831853f / 12;
        Color c = i % 3 ? grain : wood;
        Quad(m, {x + std::cos(a) * .22f, y + std::sin(a) * .22f, 1},
             {x + std::cos(b) * .22f, y + std::sin(b) * .22f, 1},
             {x + std::cos(b) * .25f, y + std::sin(b) * .25f, 24},
             {x + std::cos(a) * .25f, y + std::sin(a) * .25f, 24}, c);
        Triangle(m, {x, y, 24}, {x + std::cos(a) * .25f, y + std::sin(a) * .25f, 24},
                 {x + std::cos(b) * .25f, y + std::sin(b) * .25f, 24}, grain);
        for (float z : {4.f, 19.f})
            Quad(m, {x + std::cos(a) * .255f, y + std::sin(a) * .255f, z},
                 {x + std::cos(b) * .255f, y + std::sin(b) * .255f, z},
                 {x + std::cos(b) * .255f, y + std::sin(b) * .255f, z + 2},
                 {x + std::cos(a) * .255f, y + std::sin(a) * .255f, z + 2}, ink);
    }
}
Mesh Generate(Prop kind, int region)
{
    Mesh m;
    const Color rock = region == 3 ? Color{.53f, .34f, .27f} : region == 4 ? Color{.52f, .60f, .66f} : stone;
    if (kind == Prop::Boat)
    {
        Quad(m, {-2, -.6f, 8}, {2, -.6f, 8}, {2, .6f, 8}, {-2, .6f, 8}, wood);
        Quad(m, {-2, .6f, 8}, {2, .6f, 8}, {1.5f, .36f, -11}, {-1.6f, .36f, -11}, grain);
        Triangle(m, {2, -.6f, 8}, {2, .6f, 8}, {2.9f, 0, 14}, grain);
        Triangle(m, {-2, .6f, 8}, {-2, -.6f, 8}, {-2.6f, 0, 13}, wood);
        Box(m, -.04f, -.04f, .08f, .08f, 8, 135, wood);
        Triangle(m, {.08f, 0, 34}, {.08f, 0, 131}, {1.9f, 0, 43}, {.76f, .72f, .59f});
        Triangle(m, {-.08f, 0, 42}, {-1.35f, 0, 52}, {-.08f, 0, 118}, {.56f, .56f, .52f});
        Triangle(m, {0, 0, 133}, {0, 0, 147}, {.6f, 0, 139}, {.58f, .29f, .34f});
    }
    else if (kind == Prop::Wall)
    {
        Box(m, -1.5f, -.35f, 3, .7f, 0, 47, rock);
        Box(m, -1.55f, -.4f, 3.1f, .8f, 47, 51, grain);
        for (int i = 0; i < 5; ++i)
            Box(m, -1.45f + i * .64f, -.37f, .4f, .74f, 51, 63, rock);
        for (int row = 0; row < 4; ++row)
            for (int i = 0; i < 5; ++i)
                Box(m, -1.5f + i * .64f, .36f, .025f, .02f, float(row) * 12, float(row) * 12 + 10, ink);
    }
    else if (kind == Prop::Gate)
    {
        for (float side : {-1.f, 1.f})
        {
            Box(m, side * 2 - .35f, -.4f, .7f, .8f, 0, 91, rock);
            for (int joint = 0; joint < 6; ++joint)
                Box(m, side * 2 - .37f, -.42f, .74f, .84f, float(joint) * 15, float(joint) * 15 + 1.5f, ink);
            Box(m, side * 2 - .51f, -.52f, 1.02f, 1.04f, 91, 98, rock);
            Box(m, side * 2 - .18f, .43f, .36f, .04f, 34, 76,
                region == 2 ? Color{.26f, .48f, .34f} : Color{.28f, .34f, .51f});
            Box(m, side * 2 - .13f, .48f, .26f, .04f, 41, 46, gold);
        }
        Box(m, -2, -.4f, 4, .8f, 84, 94, rock);
    }
    else if (kind == Prop::ShrineTree)
    {
        Disc(m, 2.1f, 0, ink);
        Disc(m, 1.95f, 5, rock);
        Disc(m, 1.7f, 7, {.24f, .37f, .31f});
        Box(m, -.18f, -.16f, .36f, .32f, 7, 98, wood);
        for (int i = 0; i < 7; ++i)
        {
            const float a = i * 2.4f;
            float x = std::cos(a) * 1.1f, y = std::sin(a) * .9f, z = 85 + float(i % 3) * 12;
            Triangle(m, {0, 0, 55}, {x - .25f, y, z}, {x + .24f, y, z + 7}, grain);
            for (int j = 0; j < 12; ++j)
            {
                float a0 = j * 6.2831853f / 12, a1 = (j + 1) * 6.2831853f / 12;
                Triangle(m, {x, y, z + 22}, {x + std::cos(a0) * .85f, y + std::sin(a0) * .7f, z},
                         {x + std::cos(a1) * .85f, y + std::sin(a1) * .7f, z},
                         j < 6 ? Color{.28f, .48f, .34f} : Color{.14f, .29f, .26f});
            }
            Box(m, x, y, .035f, .035f, z - 24, z, gold);
            Box(m, x - .07f, y - .05f, .14f, .10f, z - 24, z - 17, gold);
        }
    }
    else if (kind == Prop::Windmill || kind == Prop::Lighthouse)
    {
        Box(m, -.65f, -.6f, 1.3f, 1.2f, 0, 124, region == 1 ? Color{.71f, .74f, .67f} : rock);
        for (int i = 0; i < 6; ++i)
            Box(m, -.67f, -.62f, 1.34f, 1.24f, float(i) * 20, float(i) * 20 + 3, ink);
        Box(m, -.82f, -.78f, 1.64f, 1.56f, 124, 132, grain);
        if (kind == Prop::Lighthouse)
        {
            Box(m, -.5f, -.48f, 1, .96f, 132, 153, gold);
            for (float x : {-.53f, .49f})
                Box(m, x, .5f, .06f, .06f, 131, 157, wood);
            Triangle(m, {-.9f, .8f, 154}, {.9f, .8f, 154}, {0, 0, 186}, {.22f, .38f, .46f});
            Triangle(m, {.9f, .8f, 154}, {.9f, -.8f, 154}, {0, 0, 186}, ink);
        }
        else
        {
            Triangle(m, {-.9f, .8f, 124}, {.9f, .8f, 124}, {0, 0, 162}, {.32f, .37f, .41f});
            for (int blade = 0; blade < 4; ++blade)
            {
                float a = blade * 1.5707963f + .35f;
                float cx = std::cos(a), cz = std::sin(a);
                Quad(m, {cx * .2f, .69f, 96 + cz * 8}, {cx * 1.8f, .69f, 96 + cz * 56},
                     {cx * 1.8f - std::sin(a) * .28f, .7f, 96 + cz * 56 + cx * 9},
                     {cx * .2f - std::sin(a) * .28f, .7f, 96 + cz * 8 + cx * 9}, {.77f, .73f, .58f});
            }
        }
    }
    else if (kind == Prop::Dock || kind == Prop::Bridge)
    {
        const float length = kind == Prop::Dock ? 6.f : 4.f;
        Box(m, -1, -.65f, length, 1.3f, 2, 8, wood);
        for (int i = 0; i < int(length * 5); ++i)
            Box(m, -1 + i * .2f, -.65f, .18f, 1.3f, 8, 9, i % 3 ? grain : Color{.34f, .34f, .30f});
        for (float y : {-.63f, .57f})
            for (int i = 0; i < 4; ++i)
            {
                Box(m, -.8f + i * length / 3, y, .09f, .09f, 0, 34, wood);
                Box(m, -.8f + i * length / 3 - .05f, y - .04f, .18f, .18f, 30, 34, grain);
            }
        if (kind == Prop::Dock)
            Box(m, 2, -.3f, .8f, .5f, 9, 22, grain);
    }
    else if (kind == Prop::Market)
    {
        Box(m, -1, -.6f, 2, 1.2f, 0, 21, wood);
        for (int i = 0; i < 5; ++i)
        {
            float x = -1 + i * .4f;
            Quad(m, {x, -.7f, 67}, {x + .4f, -.7f, 67}, {x + .4f, .9f, 54}, {x, .9f, 54},
                 i % 2 ? Color{.76f, .69f, .51f} : Color{.44f, .27f, .38f});
        }
        for (float x : {-.95f, .90f})
            Box(m, x, .8f, .07f, .07f, 0, 57, wood);
        for (int i = 0; i < 6; ++i)
            Box(m, -.8f + i * .27f, .2f, .21f, .22f, 21, 28,
                i % 2 ? Color{.68f, .37f, .27f} : Color{.52f, .62f, .35f});
    }
    else if (kind == Prop::Crates || kind == Prop::OreCart)
    {
        for (int i = 0; i < 3; ++i)
        {
            float x = (i % 2) * .75f, y = (i / 2) * .7f, z = i == 2 ? 17.f : 0;
            Box(m, x, y, .65f, .65f, z, z + 24, grain);
            Box(m, x - .02f, y + .66f, .69f, .04f, z + 3, z + 6, wood);
            Box(m, x - .02f, y + .66f, .69f, .04f, z + 18, z + 21, wood);
        }
        if (kind == Prop::OreCart)
        {
            Box(m, -.25f, -.2f, 1.8f, 1.1f, 7, 25, wood);
            for (int i = 0; i < 6; ++i)
                Box(m, float(i % 3) * .45f, float(i / 3) * .4f, .4f, .4f, 25, 33, rock);
            for (float y : {-.3f, .85f})
                Box(m, -1, y, 4, .06f, 0, 3, ink);
        }
    }
    else if (kind == Prop::Flowers || kind == Prop::Crops)
    {
        Box(m, -1.2f, -.7f, 2.4f, 1.4f, 0, 4, {.22f, .25f, .22f});
        for (int i = 0; i < 18; ++i)
        {
            float x = -1 + float(i % 6) * .4f, y = -.5f + float(i / 6) * .45f;
            Box(m, x, y, .025f, .025f, 4, kind == Prop::Crops ? 22.f : 12.f, {.29f, .46f, .29f});
            Box(m, x - .07f, y - .05f, .14f, .1f, kind == Prop::Crops ? 16.f : 10.f,
                kind == Prop::Crops ? 24.f : 14.f,
                kind == Prop::Crops ? gold
                : i % 3             ? Color{.49f, .65f, .70f}
                                    : Color{.78f, .54f, .58f});
        }
    }
    else if (kind == Prop::Cliff)
    {
        for (int i = 0; i < 9; ++i)
        {
            float a = i * 6.2831853f / 9, b = (i + 1) * 6.2831853f / 9;
            const float ra = 1.35f + float(i % 3) * .14f, rb = 1.35f + float((i + 1) % 3) * .14f;
            Point p{std::cos(a) * ra, std::sin(a) * ra * .72f, 7},
                q{std::cos(b) * rb, std::sin(b) * rb * .72f, 7};
            Triangle(m, {0, 0, 9}, p, q,
                     region == 4 ? Color{.74f, .83f, .87f}
                                 : Color{rock.r * 1.13f, rock.g * 1.1f, rock.b * 1.05f});
            const float shade = .55f + float(i % 4) * .1f;
            Quad(m, {p.x * .94f, p.y * .94f, -39}, {q.x * .96f, q.y * .96f, -34}, q, p,
                 {rock.r * shade, rock.g * shade, rock.b * shade});
            Triangle(m, {p.x, p.y, 5}, {p.x * .98f, p.y * .98f, -25}, {p.x * .9f, p.y * .9f, -10}, ink);
        }
    }
    else if (kind == Prop::Pine)
    {
        Box(m, -.10f, -.1f, .2f, .2f, 0, 82, wood);
        for (int level = 0; level < 4; ++level)
            for (int i = 0; i < 12; ++i)
            {
                float a = i * 6.2831853f / 12, b = (i + 1) * 6.2831853f / 12, r = 1.25f - level * .24f,
                      z = 22.f + level * 24;
                Triangle(m, {0, 0, z + 43}, {std::cos(a) * r, std::sin(a) * r, z},
                         {std::cos(b) * r, std::sin(b) * r, z},
                         region == 4 ? (i < 6 ? Color{.72f, .83f, .85f} : Color{.36f, .49f, .55f})
                                     : (i < 6 ? Color{.21f, .37f, .29f} : Color{.10f, .23f, .24f}));
            }
    }
    else if (kind == Prop::CrystalRing)
    {
        Disc(m, 2.5f, 0, ink);
        Disc(m, 2.3f, 5, rock);
        Disc(m, 1.9f, 7, {.17f, .30f, .38f});
        for (int i = 0; i < 9; ++i)
        {
            float a = i * 2.4f, x = std::cos(a) * 1.5f, y = std::sin(a) * 1.3f;
            Triangle(m, {x - .18f, y, 7}, {x + .18f, y, 7}, {x, y, 37 + float(i % 3) * 12},
                     i % 2 ? teal : Color{.55f, .42f, .76f});
        }
    }
    else if (kind == Prop::Fountain)
    {
        Disc(m, 1.8f, 0, ink);
        Disc(m, 1.65f, 12, rock);
        Disc(m, 1.35f, 14, {.12f, .36f, .40f});
        Box(m, -.16f, -.16f, .32f, .32f, 14, 55, rock);
        Disc(m, .7f, 57, grain);
        for (float x : {-.25f, .2f})
            Box(m, x, .1f, .04f, .04f, 58, 73, teal);
    }
    else
    {
        Box(m, -.045f, -.045f, .09f, .09f, 0, 97, wood);
        Box(m, 0, 0, .9f, .025f, 47, 90, region == 2 ? Color{.31f, .51f, .36f} : Color{.29f, .34f, .51f});
        Box(m, .1f, .03f, .7f, .02f, 57, 61, gold);
    }
    if (kind == Prop::Crates || kind == Prop::Market)
    {
        Barrel(m, 1.1f, -.2f);
        for (int i = 0; i < 5; ++i)
        {
            Box(m, -.96f + i * .40f, .62f, .025f, .025f, 2, 20, ink);
            Box(m, -.98f + i * .40f, .65f, .05f, .02f, 4, 6, gold);
        }
        Box(m, -1.15f, .72f, .10f, .10f, 1, 42, wood);
        Box(m, -1.24f, .74f, .28f, .24f, 35, 48, ink);
        Box(m, -1.19f, .79f, .18f, .17f, 37, 45, gold);
    }
    return m;
}
Mesh Cached(Prop kind, int region)
{
    constexpr size_t capacity = 6000;
    struct Cache
    {
        std::uint32_t count = 0;
        std::array<RenderBatch::ModelVertex, capacity> vertices{};
    };
    auto data = AssetCache::LoadOrCreate("settlement-prop-v8-" + std::to_string(region) + "-" +
                                             std::to_string(int(kind)),
                                         sizeof(Cache), [kind, region, capacity]() {
                                             auto m = Generate(kind, region);
                                             Cache cache;
                                             if (m.size() > capacity)
                                                 return AssetCache::Bytes{};
                                             cache.count = static_cast<std::uint32_t>(m.size());
                                             std::copy(m.begin(), m.end(), cache.vertices.begin());
                                             AssetCache::Bytes bytes(sizeof(cache));
                                             std::memcpy(bytes.data(), &cache, sizeof(cache));
                                             return bytes;
                                         });
    Cache c;
    if (data.size() == sizeof(c))
    {
        std::memcpy(&c, data.data(), sizeof(c));
        if (c.count <= capacity && c.count > 0)
            return {c.vertices.begin(), c.vertices.begin() + c.count};
    }
    return Generate(kind, region);
}
template <class Vertex>
unsigned PaintedGeometry(const std::vector<Vertex> &shape, int columns, int rows, int index, unsigned texture)
{
    float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
    for (const auto &v : shape)
    {
        left = std::min(left, v.x);
        top = std::min(top, v.y);
        right = std::max(right, v.x);
        bottom = std::max(bottom, v.y);
    }
    float u = (index % columns + 2.f / 256) / columns, v = (index / columns + 2.f / 256) / rows;
    float w = 252.f / (columns * 256), h = 252.f / (rows * 256);
    return RenderBatch::CreateGeometry({{left, top, u, v},
                                        {right, top, u + w, v},
                                        {right, bottom, u + w, v + h},
                                        {left, top, u, v},
                                        {right, bottom, u + w, v + h},
                                        {left, bottom, u, v + h}},
                                       texture);
}
unsigned Upload(Mesh m, bool gray)
{
    if (gray)
        for (auto &v : m)
            v.r = v.g = v.b = v.r * .299f + v.g * .587f + v.b * .114f;
    return RenderBatch::CreateMesh(m);
}
} // namespace
static void PrepareVisibility()
{
    if (visibilityReady)
        return;
    Profiler::Scope scope("npc_visibility_prepare");
    std::vector<unsigned char> pixels;
    unsigned imageWidth = 0, imageHeight = 0;
    if (EmbeddedImage::Decode(4907, pixels, imageWidth, imageHeight, 2048) && imageWidth == 1280 &&
        imageHeight == 768)
        for (int index = 0; index < 15; ++index)
            for (int y = 0; y < 64; ++y)
                for (int x = 0; x < 64; ++x)
                {
                    const unsigned sx = unsigned(index % 5 * 256 + 2 + x * 251 / 63);
                    const unsigned sy = unsigned(index / 5 * 256 + 2 + y * 251 / 63);
                    buildingAlpha[size_t(index)][size_t(y * 64 + x)] =
                        pixels[(size_t(sy) * imageWidth + sx) * 4 + 3];
                }
    for (int region = 0; region < 5; ++region)
        for (int role = 0; role < 8; ++role)
        {
            const auto m = CottageModel::Load(region, role);
            auto &bounds = buildingBounds[size_t(region * 8 + role)];
            for (const auto &v : m)
            {
                bounds.left = std::min(bounds.left, v.x);
                bounds.top = std::min(bounds.top, v.y);
                bounds.right = std::max(bounds.right, v.x);
                bounds.bottom = std::max(bounds.bottom, v.y);
            }
        }
    visibilityReady = true;
}
void Initialize()
{
    Profiler::Scope scope("settlement_art_load");
    const auto loadStarted = Profiler::Clock::now();
    PrepareVisibility();
    for (int region = 0; region < 5; ++region)
    {
        for (int role = 0; role < 8; ++role)
        {
            auto m = CottageModel::Load(region, role);
            for (int gray = 0; gray < 2; ++gray)
            {
                auto texture = Visuals::PaintedTexture(true, gray != 0);
                if (texture)
                {
                    const int type = role == 1 || role == 2 ? 1 : role == 4 ? 2 : 0;
                    buildings[size_t((region * 8 + role) * 2 + gray)] =
                        PaintedGeometry(m, 5, 3, type * 5 + region, texture);
                    continue;
                }
                std::vector<RenderBatch::Vertex> vertices;
                for (auto v : m)
                {
                    if (gray)
                        v.r = v.g = v.b = v.r * .299f + v.g * .587f + v.b * .114f;
                    vertices.push_back(
                        {v.x, v.y, (v.x + v.y) / 96.f, (v.y - v.x * .5f) / 96.f, v.r, v.g, v.b, 1});
                }
                buildings[size_t((region * 8 + role) * 2 + gray)] = RenderBatch::CreateGeometry(vertices, 0);
            }
        }
        for (int kind = 0; kind < int(Prop::Count); ++kind)
        {
            auto m = Cached(Prop(kind), region);
            auto &bounds = propBounds[size_t(region * int(Prop::Count) + kind)];
            for (const auto &v : m)
            {
                bounds.left = std::min(bounds.left, v.x);
                bounds.top = std::min(bounds.top, v.y);
                bounds.right = std::max(bounds.right, v.x);
                bounds.bottom = std::max(bounds.bottom, v.y);
            }
            for (int gray = 0; gray < 2; ++gray)
            {
                auto texture = Visuals::PaintedTexture(false, gray != 0);
                props[size_t((region * int(Prop::Count) + kind) * 2 + gray)] =
                    texture ? PaintedGeometry(m, 6, 3, kind, texture) : Upload(m, gray != 0);
            }
        }
    }
    Profiler::Event(
        "settlement_art_loaded",
        "style=reference_painted_v13;building_variants=40;prop_variants=90;gpu_variants=260;cpu_ms=" +
            std::to_string(
                std::chrono::duration<double, std::milli>(Profiler::Clock::now() - loadStarted).count()));
}
bool BuildingHidesNpc(int region, int role, float offsetX, float offsetY)
{
    PrepareVisibility();
    // A foreground resident is drawn after the building, so it cannot be hidden by its roof.
    if (offsetY > 0)
        return false;
    const auto &bounds = buildingBounds[size_t(std::clamp(region, 0, 4) * 8 + std::clamp(role, 0, 7))];
    if (offsetX + 17 < bounds.left || offsetX - 17 > bounds.right || offsetY < bounds.top ||
        offsetY - 80 > bounds.bottom)
        return false;
    Profiler::Add("npc_occlusion_candidates");
    const int type = role == 1 || role == 2 ? 1 : role == 4 ? 2 : 0;
    const auto &alpha = buildingAlpha[size_t(type * 5 + std::clamp(region, 0, 4))];
    // Sample the head, shoulders and legs against the same atlas alpha and projected bounds as rendering.
    for (int y = 0; y <= 8; ++y)
        for (int x = -1; x <= 1; ++x)
        {
            const float px = offsetX + x * 15, py = offsetY - 4 - y * 9;
            if (px < bounds.left || px > bounds.right || py < bounds.top || py > bounds.bottom)
                continue;
            const int sx = std::clamp(int((px - bounds.left) / (bounds.right - bounds.left) * 63), 0, 63);
            const int sy = std::clamp(int((py - bounds.top) / (bounds.bottom - bounds.top) * 63), 0, 63);
            if (alpha[size_t(sy * 64 + sx)] > 48)
                return true;
        }
    return false;
}
void Building(int region, int role, float x, float y, bool frozen)
{
    Profiler::Add("regional_buildings_drawn");
    RenderBatch::PushMatrix();
    RenderBatch::Translatef(x, y, 0);
    RenderBatch::Geometry(
        buildings[size_t((std::clamp(region, 0, 4) * 8 + std::clamp(role, 0, 7)) * 2 + (frozen ? 1 : 0))]);
    RenderBatch::PopMatrix();
}
void Decoration(Prop prop, int region, float x, float y, float scale, float time, bool frozen, float opacity)
{
    Profiler::Add("regional_props_drawn");
    if (Visuals::PaintedTexture(false, frozen))
    {
        RenderBatch::PushMatrix();
        RenderBatch::Translatef(x, y, 0);
        RenderBatch::Scalef(scale, scale, 1);
        if (opacity < .999f)
        {
            constexpr unsigned Texture2D = 0x0DE1, Quads = 0x0007;
            const auto &b = propBounds[size_t(std::clamp(region, 0, 4) * int(Prop::Count) + int(prop))];
            int index = int(prop);
            float u = (index % 6 + 2.f / 256) / 6, v = (index / 6 + 2.f / 256) / 3;
            float w = 252.f / (6 * 256), h = 252.f / (3 * 256);
            RenderBatch::Enable(Texture2D);
            RenderBatch::BindTexture(Texture2D, Visuals::PaintedTexture(false, frozen));
            RenderBatch::Color4f(1, 1, 1, std::clamp(opacity, 0.f, 1.f));
            RenderBatch::Begin(Quads);
            for (int corner = 0; corner < 4; ++corner)
            {
                bool right = corner == 1 || corner == 2, bottom = corner >= 2;
                RenderBatch::TexCoord2f(u + (right ? w : 0), v + (bottom ? h : 0));
                RenderBatch::Vertex2f(right ? b.right : b.left, bottom ? b.bottom : b.top);
            }
            RenderBatch::End();
            RenderBatch::Disable(Texture2D);
            Profiler::Add("painted_occluders_faded");
        }
        else
            RenderBatch::Geometry(props[size_t((std::clamp(region, 0, 4) * int(Prop::Count) + int(prop)) * 2 +
                                               (frozen ? 1 : 0))]);
        RenderBatch::PopMatrix();
        return;
    }
    RenderBatch::Mesh(
        props[size_t((std::clamp(region, 0, 4) * int(Prop::Count) + int(prop)) * 2 + (frozen ? 1 : 0))], x, y,
        scale, time, false);
}
bool RunTests(std::string &report)
{
    PrepareVisibility();
    for (const auto &mask : buildingAlpha)
        if (std::none_of(mask.begin(), mask.end(), [](unsigned char alpha) { return alpha > 48; }))
        {
            report += "FAIL: building alpha visibility mask missing.\n";
            return false;
        }
    if (BuildingHidesNpc(0, 0, 0, 10))
        return false;
    for (int r = 0; r < 5; ++r)
        for (int k = 0; k < int(Prop::Count); ++k)
        {
            auto mesh = Generate(Prop(k), r);
            if (mesh.empty() || mesh.size() > 6000 || mesh.size() % 3)
                return false;
            for (const auto &v : mesh)
                if (!std::isfinite(v.x) || !std::isfinite(v.y) || v.r < 0 || v.r > 1)
                    return false;
        }
    report += "PASS: regional landmark meshes are finite, bounded and use common isometric projection.\n";
    return true;
}
} // namespace SettlementArt
