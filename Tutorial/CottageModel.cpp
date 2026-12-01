#include "CottageModel.h"
#include "AssetCache.h"
#include "Isometric.h"
#include "Profiler.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <set>

namespace CottageModel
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
constexpr Color Ink{.075f, .13f, .20f}, Timber{.13f, .21f, .29f}, TimberLight{.24f, .33f, .38f};
constexpr Color Slate{.27f, .38f, .42f}, Moss{.32f, .45f, .42f}, Amber{.88f, .61f, .29f};
constexpr float HalfWidth = 1.30f, HalfDepth = 1.20f, Foundation = 11, Eaves = 64, Ridge = 101;
constexpr float VerticalScale = 1.25f;
constexpr size_t MaximumVertices = 8192;
struct CachedMesh
{
    std::uint32_t count = 0;
    std::array<RenderBatch::ModelVertex, MaximumVertices> vertices{};
};
void Triangle(Mesh &mesh, Point a, Point b, Point c, Color color)
{
    for (auto point : {a, b, c})
    {
        const auto projected = Isometric::Project(point.x, point.y, point.z * VerticalScale);
        mesh.push_back({projected.x, projected.y, color.r, color.g, color.b, 1, 0});
    }
}
void Quad(Mesh &mesh, Point a, Point b, Point c, Point d, Color color)
{
    Triangle(mesh, a, b, c, color);
    Triangle(mesh, a, c, d, color);
}
Point Facade(bool front, float u, float height)
{
    return front ? Point{-HalfWidth + 2 * HalfWidth * u, HalfDepth + .012f, height}
                 : Point{HalfWidth + .012f, HalfDepth - 2 * HalfDepth * u, height};
}
void Panel(Mesh &mesh, bool front, float left, float right, float bottom, float top, Color color)
{
    Quad(mesh, Facade(front, left, bottom), Facade(front, right, bottom), Facade(front, right, top),
         Facade(front, left, top), color);
}
void Beam(Mesh &mesh, bool front, float from, float to, float bottom, float top)
{
    constexpr float Thickness = .024f;
    Quad(mesh, Facade(front, from - Thickness, bottom), Facade(front, from + Thickness, bottom),
         Facade(front, to + Thickness, top), Facade(front, to - Thickness, top), Timber);
}
void Window(Mesh &mesh, bool front, float u)
{
    Panel(mesh, front, u - .018f, u + .16f, 29, 49, Ink);
    Panel(mesh, front, u, u + .14f, 32, 46, TimberLight);
    Panel(mesh, front, u + .014f, u + .126f, 34, 44, Amber);
    Panel(mesh, front, u + .066f, u + .08f, 34, 44, Timber);
    Panel(mesh, front, u + .014f, u + .126f, 38, 39.5f, Timber);
    Panel(mesh, front, u - .025f, u + .17f, 29, 32, Slate);
}
Point Roof(float side, float across, float along, float lift = 0)
{
    return {side * 1.52f * across, -1.43f + 2.86f * along, Ridge - 38 * across + lift};
}
void Block(Mesh &m, float x, float y, float width, float depth, float low, float high, Color c)
{
    Quad(m, {x, y + depth, low}, {x + width, y + depth, low}, {x + width, y + depth, high},
         {x, y + depth, high}, c);
    Quad(m, {x + width, y + depth, low}, {x + width, y, low}, {x + width, y, high},
         {x + width, y + depth, high}, {c.r * .68f, c.g * .72f, c.b * .8f});
    Quad(m, {x, y, high}, {x + width, y, high}, {x + width, y + depth, high}, {x, y + depth, high},
         {c.r * 1.08f, c.g * 1.08f, c.b * 1.08f});
}
void Cylinder(Mesh &m, float x, float y, float radius, float low, float high, Color c)
{
    for (int i = 0; i < 12; ++i)
    {
        float a = i * 6.2831853f / 12, b = (i + 1) * 6.2831853f / 12;
        Point p{x + std::cos(a) * radius, y + std::sin(a) * radius, low};
        Point q{x + std::cos(b) * radius, y + std::sin(b) * radius, low};
        float shade = .72f + .20f * std::max(0.f, std::sin(a));
        Quad(m, p, q, {q.x, q.y, high}, {p.x, p.y, high}, {c.r * shade, c.g * shade, c.b * shade});
        Triangle(m, {x, y, high}, {p.x, p.y, high}, {q.x, q.y, high}, c);
    }
}
void Arch(Mesh &m, float x, float y, float low, Color c)
{
    for (int i = 0; i < 10; ++i)
    {
        float a = i * 3.14159265f / 10, b = (i + 1) * 3.14159265f / 10;
        Quad(m, {x + std::cos(a) * .38f, y, low + std::sin(a) * 22},
             {x + std::cos(b) * .38f, y, low + std::sin(b) * 22},
             {x + std::cos(b) * .28f, y, low + std::sin(b) * 17},
             {x + std::cos(a) * .28f, y, low + std::sin(a) * 17}, c);
    }
}
void RegionalFacility(Mesh &m, int region, int role)
{
    if (role != 0 && role != 1 && role != 4)
        return;
    const Color walls[] = {
        {.58f, .53f, .42f}, {.39f, .49f, .55f}, {.32f, .42f, .28f}, {.61f, .44f, .30f}, {.47f, .54f, .59f}};
    Color wall = walls[region];
    // Common stone step bevels, door lantern and projecting hand-painted timber sign.
    for (int i = 0; i < 3; ++i)
        Block(m, .05f, 1.42f + i * .18f, 1.25f, .20f, 0, 9 - i * 2.f, Slate);
    Block(m, -1.11f, 1.45f, .08f, .09f, 38, 61, Timber);
    Block(m, -1.22f, 1.49f, .27f, .25f, 35, 47, Ink);
    Block(m, -1.18f, 1.55f, .19f, .20f, 37, 44, Amber);
    Block(m, .86f, 1.42f, .06f, .12f, 52, 66, Timber);
    Block(m, .30f, 1.58f, .62f, .08f, 50, 63, Ink);
    Block(m, .34f, 1.68f, .54f, .03f, 52, 61, role == 4 ? Moss : TimberLight);
    if (role == 0)
    {
        // Deep covered porch and a dormer distinguish inns from domestic houses.
        for (float x : {-1.18f, 1.18f})
            Block(m, x, 2.05f, .08f, .08f, 5, 47, Timber);
        Quad(m, {-1.35f, 1.35f, 53}, {1.35f, 1.35f, 53}, {1.35f, 2.25f, 42}, {-1.35f, 2.25f, 42}, Moss);
        for (int i = 0; i < 9; ++i)
            Block(m, -1.20f + i * .30f, 2.13f, .045f, .05f, 11, 24, TimberLight);
        Block(m, -1.2f, 2.13f, 2.45f, .05f, 23, 26, Timber);
        Block(m, -.42f, 1.0f, .84f, .44f, 74, 94, wall);
        Triangle(m, {-.50f, 1.48f, 94}, {.50f, 1.48f, 94}, {0, 1.48f, 110}, Slate);
        Block(m, -.22f, 1.48f, .44f, .03f, 79, 91, Ink);
        Block(m, -.17f, 1.52f, .34f, .02f, 81, 89, Amber);
    }
    if (role == 1)
    {
        // Open furnace, masonry bellows chamber, stone workbench and metal racks.
        Block(m, -1.12f, 1.46f, .85f, .45f, 8, 35, Ink);
        Arch(m, -.70f, 1.93f, 20, wall);
        Block(m, -1.02f, 1.97f, .65f, .02f, 9, 22, {.80f, .31f, .12f});
        Block(m, -.90f, 2.0f, .40f, .02f, 9, 17, Amber);
        Block(m, .25f, 1.80f, .85f, .55f, 3, 13, Slate);
        Block(m, .53f, 1.88f, .18f, .25f, 13, 30, Ink);
        Block(m, .34f, 1.84f, .57f, .35f, 28, 34, TimberLight);
        for (int i = 0; i < 3; ++i)
            Block(m, 1.34f, -.90f + i * .32f, .08f, .08f, 10, 51, Timber);
    }
    if (region == 0)
    {
        // Lakeside timber, fish-drying rail and flower boxes.
        for (int i = 0; i < 4; ++i)
            Block(m, -1.32f, 1.44f, .05f, .06f, 15 + i * 9.f, 18 + i * 9.f, TimberLight);
        Block(m, -.98f, 1.48f, .62f, .28f, 20, 25, Timber);
        for (int i = 0; i < 4; ++i)
            Cylinder(m, -.90f + i * .15f, 1.63f, .055f, 25, 29, Moss);
        if (role == 4)
        {
            Arch(m, 0, 1.45f, 45, wall);
            Block(m, -.09f, .20f, .18f, .15f, 144, 162, Amber);
            Block(m, -.28f, .20f, .56f, .15f, 153, 157, Amber);
        }
    }
    if (region == 1)
    {
        // Weatherboard harbour facades, ropes, blue glazed canopy and a lantern turret.
        for (int i = 0; i < 6; ++i)
            Block(m, -1.31f, 1.43f, 2.62f, .035f, 18 + i * 6.f, 19 + i * 6.f, TimberLight);
        Cylinder(m, -1.48f, 1.62f, .19f, 0, 25, Timber);
        for (int i = 0; i < 3; ++i)
            Cylinder(m, -1.48f, 1.62f, .20f, 4 + i * 8.f, 6 + i * 8.f, Ink);
        if (role == 4)
        {
            Cylinder(m, 0, 0, .51f, 100, 154, wall);
            Cylinder(m, 0, 0, .61f, 153, 158, Ink);
            Cylinder(m, 0, 0, .43f, 158, 175, Amber);
            for (float side : {-1.f, 1.f})
                Block(m, side * .38f, .18f, .05f, .05f, 156, 179, Timber);
        }
    }
    if (region == 2)
    {
        // Curved root braces, moss layers and crystal-inlaid forest shrine.
        for (float side : {-1.f, 1.f})
            Quad(m, {side * 1.48f, 1.45f, 2}, {side * .88f, 1.45f, 5}, {side * 1.14f, 1.45f, 58},
                 {side * 1.38f, 1.45f, 75}, Timber);
        for (int i = 0; i < 7; ++i)
            Cylinder(m, -1.10f + i * .31f, 1.48f, .07f, 61, 65 + float(i % 2) * 2.f, Moss);
        if (role == 4)
        {
            Arch(m, 0, 1.48f, 44, TimberLight);
            Triangle(m, {0, 1.6f, 72}, {-.16f, 1.6f, 53}, {0, 1.6f, 42}, {.39f, .69f, .73f});
            Triangle(m, {0, 1.6f, 72}, {0, 1.6f, 42}, {.17f, 1.6f, 55}, {.40f, .41f, .64f});
        }
    }
    if (region == 3)
    {
        // Sandstone arcade and parapets replace a generic northern cottage silhouette.
        for (float x : {-1.05f, 0.f, 1.05f})
        {
            Block(m, x - .08f, 1.96f, .16f, .18f, 0, 40, wall);
            Arch(m, x, 2.15f, 40, wall);
        }
        for (int i = 0; i < 7; ++i)
            Block(m, -1.4f + i * .44f, -1.40f, .30f, .22f, 72, 82, wall);
        for (int i = 0; i < 5; ++i)
            Block(m, 1.28f, -1.1f + i * .5f, .22f, .32f, 72, 82, wall);
        if (role == 4)
            Cylinder(m, 0, 0, .52f, 95, 145, wall);
    }
    if (region == 4)
    {
        // Insulating log beams, layered snow eaves and riveted mine-work signs.
        for (int i = 0; i < 5; ++i)
            Block(m, -1.32f, 1.45f, 2.64f, .08f, 17 + i * 9.f, 21 + i * 9.f, TimberLight);
        Block(m, -1.4f, 1.4f, 2.8f, .12f, 67, 72, {.76f, .84f, .88f});
        Cylinder(m, -1.40f, 1.6f, .20f, 0, 22, Timber);
        for (int i = 0; i < 3; ++i)
            Cylinder(m, -1.4f, 1.6f, .21f, 4 + i * 7.f, 6 + i * 7.f, Ink);
        if (role == 1)
        {
            Block(m, .5f, -.4f, .5f, .6f, 90, 160, Slate);
            for (int i = 0; i < 5; ++i)
                Block(m, .49f, -.41f, .52f, .62f, 104 + i * 10.f, 106 + i * 10.f, Ink);
        }
    }
}
Mesh Generate(int region = 0, int role = 6)
{
    Mesh mesh;
    const float ridge = region == 3 ? 74.f : region == 4 ? 113.f : 101.f;
    auto roofPoint = [&](float side, float across, float along, float lift = 0.f) {
        auto p = Roof(side, across, along, lift);
        if (region == 3)
            p.z = 74 + lift;
        if (region == 4)
            p.z = 113 - 49 * across + lift;
        if (region == 2)
            p.z = 101 - 38 * across + std::sin(across * 3.14159265f) * 3 + lift;
        return p;
    };
    constexpr Color walls[] = {
        {.62f, .59f, .48f}, {.45f, .55f, .59f}, {.41f, .48f, .34f}, {.66f, .45f, .31f}, {.48f, .53f, .59f}};
    constexpr Color roofs[] = {
        {.27f, .34f, .40f}, {.19f, .34f, .46f}, {.26f, .39f, .31f}, {.47f, .25f, .21f}, {.77f, .84f, .88f}};
    const auto wall = walls[std::clamp(region, 0, 4)], roof = roofs[std::clamp(region, 0, 4)];
    // The first two faces are the foundation. Their edges are checked against the terrain axes.
    Quad(mesh, {-1.50f, 1.40f, 0}, {1.50f, 1.40f, 0}, {1.50f, 1.40f, Foundation}, {-1.50f, 1.40f, Foundation},
         Ink);
    Quad(mesh, {1.50f, 1.40f, 0}, {1.50f, -1.40f, 0}, {1.50f, -1.40f, Foundation}, {1.50f, 1.40f, Foundation},
         Timber);
    Quad(mesh, {-1.50f, -1.40f, Foundation}, {1.50f, -1.40f, Foundation}, {1.50f, 1.40f, Foundation},
         {-1.50f, 1.40f, Foundation}, Slate);
    for (bool front : {false, true})
    {
        Panel(mesh, front, 0, 1, Foundation, Eaves, Ink);
        for (int row = 0; row < 4; ++row)
            for (int column = -1; column < 5; ++column)
            {
                float left = std::max(0.f, (column + (row % 2) * .5f) / 4.f);
                float right = std::min(1.f, (column + 1 + (row % 2) * .5f) / 4.f);
                if (right <= left)
                    continue;
                float shade = .79f + ((column + row * 3 + 8) % 5) * .055f + (front ? .08f : 0);
                const Color stone{wall.r * shade, wall.g * shade, wall.b * shade};
                Panel(mesh, front, left + .010f, right - .010f, Foundation + row * 12 + .8f,
                      Foundation + row * 12 + 11.6f, stone);
                Panel(mesh, front, left + .012f, right - .012f, Foundation + row * 12 + 10.7f,
                      Foundation + row * 12 + 11.6f, {.34f * shade, .45f * shade, .44f * shade});
            }
        for (float u : {.025f, .50f, .975f})
            Panel(mesh, front, u - .026f, u + .026f, Foundation, Eaves, Timber);
        Panel(mesh, front, 0, 1, 14, 17, Timber);
        Panel(mesh, front, 0, 1, 53, 56, Timber);
        Panel(mesh, front, 0, 1, 61, Eaves, Timber);
        Beam(mesh, front, .05f, .45f, 56, Eaves);
        Beam(mesh, front, .95f, .55f, 56, Eaves);
        Window(mesh, front, front ? .13f : .31f);
    }
    // Planked door and frame lie in the front wall plane.
    Panel(mesh, true, .56f, .85f, Foundation, 49, Ink);
    Panel(mesh, true, .59f, .82f, Foundation + 1, 46, Timber);
    for (int plank = 0; plank < 4; ++plank)
        Panel(mesh, true, .596f + plank * .057f, .643f + plank * .057f, Foundation + 2, 44,
              {.19f + plank * .008f, .28f, .33f});
    Panel(mesh, true, .59f, .82f, 20, 22, Ink);
    Panel(mesh, true, .59f, .82f, 37, 39, Ink);
    Panel(mesh, true, .76f, .78f, 27, 29, Amber);
    // Front gable, vertical king post and diagonal roof braces.
    Triangle(mesh, Facade(true, 0, Eaves), Facade(true, 1, Eaves), Facade(true, .5f, ridge), Slate);
    Beam(mesh, true, .01f, .50f, Eaves, ridge);
    Beam(mesh, true, .99f, .50f, Eaves, ridge);
    Panel(mesh, true, .48f, .52f, Eaves, ridge, Timber);
    for (float u : {.25f, .75f})
        Panel(mesh, true, u - .018f, u + .018f, Eaves, ridge - 18, Timber);
    // Tile seams and bevels are generated on the roof planes, never in screen coordinates.
    for (float side : {-1.f, 1.f})
    {
        Quad(mesh, roofPoint(side, 0, 0), roofPoint(side, 1, 0), roofPoint(side, 1, 1), roofPoint(side, 0, 1),
             Ink);
        for (int row = 0; row < 4; ++row)
            for (int column = -1; column < 6; ++column)
            {
                float along = std::max(0.f, (column + (row % 2) * .5f) / 5.f);
                float end = std::min(1.f, (column + 1 + (row % 2) * .5f) / 5.f);
                if (end <= along)
                    continue;
                float a = row / 4.f + .009f, b = (row + 1) / 4.f - .009f;
                float shade = .80f + ((column * 3 + row + 16) % 5) * .047f;
                Quad(mesh, roofPoint(side, a, along + .004f), roofPoint(side, b, along + .004f),
                     roofPoint(side, b, end - .004f), roofPoint(side, a, end - .004f),
                     {roof.r * shade, roof.g * shade, roof.b * shade});
                Quad(mesh, roofPoint(side, b - .024f, along + .004f, .25f),
                     roofPoint(side, b, along + .004f, .25f), roofPoint(side, b, end - .004f, .25f),
                     roofPoint(side, b - .024f, end - .004f, .25f),
                     region == 4 ? Color{.88f, .93f, .95f} : Moss);
            }
    }
    // Stone chimney on the rear roof, using the same three world axes.
    constexpr float x0 = .43f, x1 = .80f, y0 = -.86f, y1 = -.48f, low = 87, high = 121;
    Quad(mesh, {x0, y1, low}, {x1, y1, low}, {x1, y1, high}, {x0, y1, high}, Slate);
    Quad(mesh, {x1, y1, low}, {x1, y0, low}, {x1, y0, high}, {x1, y1, high}, TimberLight);
    for (int row = 0; row < 5; ++row)
    {
        float z = low + row * 6;
        Quad(mesh, {x0, y1 + .005f, z}, {x1, y1 + .005f, z}, {x1, y1 + .005f, z + 1}, {x0, y1 + .005f, z + 1},
             Ink);
    }
    Quad(mesh, {x0 - .06f, y0 - .06f, high}, {x1 + .06f, y0 - .06f, high}, {x1 + .06f, y1 + .06f, high},
         {x0 - .06f, y1 + .06f, high}, Moss);
    Quad(mesh, {x0 + .05f, y0 + .05f, high + .2f}, {x1 - .05f, y0 + .05f, high + .2f},
         {x1 - .05f, y1 - .05f, high + .2f}, {x0 + .05f, y1 - .05f, high + .2f}, Ink);
    // Facility silhouettes are built in the same three world axes as the walls.
    if (role == 0 || role == 2 || role == 3)
    {
        const Color cloth = role == 0   ? Color{.30f, .36f, .48f}
                            : role == 2 ? Color{.30f, .47f, .36f}
                                        : Color{.65f, .38f, .28f};
        for (int stripe = 0; stripe < 6; ++stripe)
        {
            float left = -1.3f + stripe * .43f, right = left + .43f;
            Quad(mesh, {left, 1.42f, 49}, {right, 1.42f, 49}, {right, 2.15f, 39}, {left, 2.15f, 39},
                 stripe % 2 ? Color{.76f, .70f, .53f} : cloth);
            Quad(mesh, {left, 2.15f, 39}, {right, 2.15f, 39}, {right, 2.15f, 34}, {left, 2.15f, 34}, cloth);
        }
        for (float x : {-1.25f, 1.25f})
            Quad(mesh, {x, 2.14f, 0}, {x + .045f, 2.14f, 0}, {x + .045f, 2.14f, 40}, {x, 2.14f, 40}, Timber);
    }
    if (role == 1)
    {
        Panel(mesh, true, .10f, .43f, 16, 44, Ink);
        Panel(mesh, true, .14f, .39f, 17, 33, {.84f, .32f, .10f});
        Panel(mesh, true, .19f, .34f, 17, 27, {.98f, .70f, .28f});
        Quad(mesh, {-.8f, .1f, 84}, {-.35f, .1f, 84}, {-.35f, .1f, 148}, {-.8f, .1f, 148}, Slate);
        Quad(mesh, {-.35f, .1f, 84}, {-.35f, -.35f, 84}, {-.35f, -.35f, 148}, {-.35f, .1f, 148}, TimberLight);
    }
    if (role == 4)
    {
        Quad(mesh, {-.36f, .1f, 94}, {.36f, .1f, 94}, {.36f, .1f, 143}, {-.36f, .1f, 143}, wall);
        Quad(mesh, {.36f, .1f, 94}, {.36f, -.5f, 94}, {.36f, -.5f, 143}, {.36f, .1f, 143}, Slate);
        Triangle(mesh, {-.50f, .25f, 140}, {.5f, .25f, 140}, {0, -.15f, 187}, roof);
        Triangle(mesh, {.5f, .25f, 140}, {.5f, -.6f, 140}, {0, -.15f, 187}, TimberLight);
        Panel(mesh, true, .40f, .54f, 39, 58, {.38f, .67f, .68f});
    }
    if (role == 7)
    {
        for (int rail = 0; rail < 8; ++rail)
        {
            float u = float(rail) / 8;
            Quad(mesh, {-1.6f + u * 3.2f, 1.9f, 11}, {-1.56f + u * 3.2f, 1.9f, 11},
                 {-1.56f + u * 3.2f, 1.9f, 29}, {-1.6f + u * 3.2f, 1.9f, 29}, TimberLight);
        }
    }
    RegionalFacility(mesh, region, role);
    return mesh;
}
bool Valid(const CachedMesh &cache)
{
    if (cache.count < 18 || cache.count > MaximumVertices || cache.count % 3 != 0)
        return false;
    return std::all_of(cache.vertices.begin(), cache.vertices.begin() + cache.count, [](const auto &v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::abs(v.x) < 256 && std::abs(v.y) < 256 &&
               v.r >= 0 && v.r <= 1 && v.g >= 0 && v.g <= 1 && v.b >= 0 && v.b <= 1 && v.a == 1 &&
               v.animation == 0;
    });
}
bool HasEdge(const Mesh &mesh, Point from, Point to)
{
    const auto a = Isometric::Project(from.x, from.y, from.z * VerticalScale);
    const auto b = Isometric::Project(to.x, to.y, to.z * VerticalScale);
    auto same = [](const auto &vertex, Isometric::Point point) {
        return std::abs(vertex.x - point.x) < .0001f && std::abs(vertex.y - point.y) < .0001f;
    };
    for (size_t i = 0; i + 2 < mesh.size(); i += 3)
        for (size_t edge = 0; edge < 3; ++edge)
            if (same(mesh[i + edge], a) && same(mesh[i + (edge + 1) % 3], b))
                return true;
    return false;
}
} // namespace

std::vector<RenderBatch::ModelVertex> Load(int region, int role)
{
    Profiler::Scope scope("cottage_model_load");
    const auto key = "regional-cottage-v8-" + std::to_string(region) + "-" + std::to_string(role) + "-" +
                     std::to_string(Isometric::Horizontal) + "-" + std::to_string(Isometric::Depth);
    auto data = AssetCache::LoadOrCreate(key, sizeof(CachedMesh), [region, role]() {
        const auto mesh = Generate(region, role);
        CachedMesh cache;
        cache.count = static_cast<std::uint32_t>(mesh.size());
        if (mesh.size() > MaximumVertices)
            return AssetCache::Bytes{};
        std::copy(mesh.begin(), mesh.end(), cache.vertices.begin());
        AssetCache::Bytes bytes(sizeof(cache));
        std::memcpy(bytes.data(), &cache, sizeof(cache));
        return bytes;
    });
    CachedMesh cache;
    if (data.size() == sizeof(cache))
    {
        std::memcpy(&cache, data.data(), sizeof(cache));
        if (Valid(cache))
            return {cache.vertices.begin(), cache.vertices.begin() + cache.count};
    }
    Profiler::Event("cottage_model_cache_invalid", "regenerating");
    return Generate(region, role);
}
bool RunTests(std::string &report)
{
    const auto mesh = Generate();
    CachedMesh cache;
    if (mesh.size() < 18 || mesh.size() > MaximumVertices)
    {
        report += "FAIL: cottage mesh size.\n";
        return false;
    }
    cache.count = static_cast<std::uint32_t>(mesh.size());
    std::copy(mesh.begin(), mesh.end(), cache.vertices.begin());
    const auto &a = mesh[0], &b = mesh[1], &c = mesh[2], &side = mesh[7];
    const bool aligned = std::abs((b.y - a.y) / (b.x - a.x) - .5f) < .0001f &&
                         std::abs((side.y - b.y) / (side.x - b.x) + .5f) < .0001f &&
                         std::abs(b.x - c.x) < .0001f &&
                         std::abs(c.y - b.y + Foundation * VerticalScale) < .0001f;
    const bool roofAligned =
        HasEdge(mesh, Roof(1, 1, 0), Roof(1, 1, 1)) && HasEdge(mesh, Roof(1, 0, 1), Roof(1, 0, 0));
    const bool windowAligned = HasEdge(mesh, Facade(true, .13f - .018f, 29), Facade(true, .13f + .16f, 29));
    if (!Valid(cache) || !aligned || !roofAligned || !windowAligned)
    {
        report += "FAIL: cottage foundation, verticals or terrain projection alignment.\n";
        return false;
    }
    std::set<std::uint64_t> silhouettes;
    for (int region = 0; region < 5; ++region)
        for (int role : {0, 1, 4})
        {
            const auto facility = Generate(region, role);
            CachedMesh sample;
            sample.count = static_cast<std::uint32_t>(facility.size());
            if (facility.size() > MaximumVertices)
                return false;
            std::copy(facility.begin(), facility.end(), sample.vertices.begin());
            if (!Valid(sample))
                return false;
            std::uint64_t hash = 1469598103934665603ull;
            for (const auto &v : facility)
                for (float value : {v.x, v.y})
                {
                    std::uint32_t bits = 0;
                    std::memcpy(&bits, &value, sizeof(bits));
                    hash = (hash ^ bits) * 1099511628211ull;
                }
            silhouettes.insert(hash);
        }
    if (silhouettes.size() != 15)
    {
        report += "FAIL: unique regional facility silhouettes.\n";
        return false;
    }
    report += "PASS: 15 distinct cached facility silhouettes, three per village, bounded finite mesh data.\n";
    report +=
        "PASS: cached cottage foundation, eaves, ridge, window sill and verticals use terrain 2:1 axes.\n";
    return true;
}
} // namespace CottageModel
