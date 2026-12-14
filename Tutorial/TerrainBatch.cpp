#include "TerrainBatch.h"
#include "RenderBatch.h"
#include "Visuals.h"
#include "Profiler.h"
#include "Isometric.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>
namespace TerrainBatch
{
namespace
{
constexpr int WaterMaterial = 3;
constexpr int LakeSegments = 64;
constexpr float Turn = 6.2831853f;
constexpr float WaterUvScale = .26f;
constexpr int TileCornerX[] = {0, 1, 1, 0};
constexpr int TileCornerY[] = {0, 0, 1, 1};
constexpr int NeighborX[] = {0, 1, 0, -1};
constexpr int NeighborY[] = {-1, 0, 1, 0};
using Point = std::array<float, 2>;
using Tint = std::array<float, 4>;

Point Project(float x, float y)
{
    const auto point = Isometric::Project(x, y);
    return {point.x, point.y};
}

Point GroundUv(float x, float y, int material)
{
    if (material == 0 || material == 4)
        return {x * .145f + .19f * std::sin(y * .27f + x * .13f),
                y * .145f + .17f * std::sin(x * .24f - y * .11f)};
    const float scale = material % 4 == 0 ? .22f : .25f;
    return {x * scale, y * scale};
}

void AddQuad(std::vector<RenderBatch::Vertex> &mesh, const Point (&corners)[4], Tint tint)
{
    for (int corner : {0, 1, 2, 0, 2, 3})
        mesh.push_back(
            {corners[corner][0], corners[corner][1], .75f, .5f, tint[0], tint[1], tint[2], tint[3]});
}

void AddShore(std::vector<RenderBatch::Vertex> &mesh, int x, int y, int side)
{
    int end = (side + 1) % 4;
    auto first = Project(float(x + TileCornerX[side]), float(y + TileCornerY[side]));
    auto last = Project(float(x + TileCornerX[end]), float(y + TileCornerY[end]));
    const auto inward = Project(-NeighborX[side] * .22f, -NeighborY[side] * .22f);
    const float light = side < 2 ? .82f : 1.13f;
    const unsigned seed = unsigned(x) * 0x6ef3720bu ^ unsigned(y) * 0x85ebca6bu ^ unsigned(side);
    for (int slab = 0; slab < 3; ++slab)
    {
        unsigned detail = ((seed >> (slab * 5)) ^ (seed >> 17)) & 15;
        float start = slab / 3.f, stop = (slab + 1) / 3.f;
        Point a{first[0] + (last[0] - first[0]) * start, first[1] + (last[1] - first[1]) * start};
        Point b{first[0] + (last[0] - first[0]) * stop, first[1] + (last[1] - first[1]) * stop};
        float depth = .65f + detail * .037f;
        Point c{b[0] + inward[0] * depth, b[1] + inward[1] * depth},
            d{a[0] + inward[0] * depth, a[1] + inward[1] * depth};
        float shade = light * (.80f + detail * .019f);
        AddQuad(mesh, {a, b, c, d}, {.28f * shade, .34f * shade, .32f * shade, 1});
        AddQuad(mesh,
                {d,
                 c,
                 {c[0] + inward[0] * .24f, c[1] + inward[1] * .24f},
                 {d[0] + inward[0] * .24f, d[1] + inward[1] * .24f}},
                {.10f * shade, .16f * shade, .20f * shade, 1});
        if (detail > 3)
        {
            Point foamA{d[0] + inward[0] * .39f, d[1] + inward[1] * .39f};
            Point foamB{c[0] + inward[0] * .39f, c[1] + inward[1] * .39f};
            AddQuad(mesh,
                    {foamA,
                     foamB,
                     {foamB[0] + inward[0] * .19f, foamB[1] + inward[1] * .19f},
                     {foamA[0] + inward[0] * .19f, foamA[1] + inward[1] * .19f}},
                    {.43f, .80f, .74f, .52f});
        }
    }
}

void AddLake(std::vector<RenderBatch::Vertex> &surface, std::vector<RenderBatch::Vertex> &shore,
             const Lake &lake)
{
    auto waterVertex = [](float x, float y) {
        auto p = Project(x, y);
        return RenderBatch::Vertex{p[0], p[1], x * WaterUvScale, y * WaterUvScale, .99f, .99f, .99f, 1};
    };
    auto shoreline = [&lake](int step, float radius) {
        float angle = Turn * step / LakeSegments;
        // Carve shallow coves inside the collision boundary, leaving visible rock shelves.
        radius -=
            .095f - std::sin(angle * 3) * .045f - std::cos(angle * 5) * .030f - std::sin(angle * 11) * .015f;
        return Point{lake.x + std::cos(angle) * lake.radiusX * radius,
                     lake.y + std::sin(angle) * lake.radiusY * radius};
    };
    auto edge = [&shoreline](int step, float radius) {
        const auto p = shoreline(step, radius);
        return Project(p[0], p[1]);
    };
    auto bank = [&lake](int step) {
        float angle = Turn * step / LakeSegments;
        const float radius =
            std::max(1.005f, 1.018f + std::sin(angle * 5) * .012f + std::cos(angle * 9) * .008f);
        return Project(lake.x + std::cos(angle) * lake.radiusX * radius,
                       lake.y + std::sin(angle) * lake.radiusY * radius);
    };
    const float centerY = Project(lake.x, lake.y)[1];
    auto bankHeight = [centerY](const Point &point) {
        return 18.f * std::clamp((centerY - point[1]) / 105.f, 0.f, 1.f);
    };
    for (int i = 0; i < LakeSegments; ++i)
    {
        surface.push_back(waterVertex(lake.x, lake.y));
        for (int point = i; point <= i + 1; ++point)
        {
            const auto p = shoreline(point, 1);
            surface.push_back(waterVertex(p[0], p[1]));
        }
        unsigned bits = unsigned(i) * 0x9e3779b9u;
        float facet = float((bits >> 25) & 15) / 15;
        Point a = bank(i), b = bank(i + 1);
        const Point c = edge(i + 1, .982f), d = edge(i, .982f);
        const float heightA = bankHeight(d), heightB = bankHeight(c);
        const Point lipA{d[0], d[1] - heightA}, lipB{c[0], c[1] - heightB};
        const float light = .86f + facet * .14f;
        // The distant bank exposes a stone face down to the water plane.
        AddQuad(shore, {a, b, lipB, lipA}, {.31f * light, .37f * light, .36f * light, 1});
        if (heightA + heightB > .1f)
        {
            const Point seamA{d[0], d[1] - heightA * .3f}, seamB{c[0], c[1] - heightB * .3f};
            AddQuad(shore, {lipA, lipB, seamB, seamA}, {.14f * light, .21f * light, .26f * light, 1});
            AddQuad(shore, {seamA, seamB, c, d}, {.07f * light, .13f * light, .17f * light, 1});
        }
        if (i % 3 != 0)
        {
            Point foam = edge(i, .925f);
            const float length = 5 + facet * 9;
            AddQuad(shore,
                    {{foam[0] - length, foam[1] + 6},
                     {foam[0] + length, foam[1] + 6},
                     {foam[0] + length - 3, foam[1] + 7.5f},
                     {foam[0] - length + 2, foam[1] + 7.5f}},
                    {.35f, .61f, .58f, .22f});
        }
        if (i % 8 == 0)
        {
            const auto p = bank(i);
            AddQuad(shore,
                    {{p[0] - 10, p[1]}, {p[0] - 5, p[1] - 5}, {p[0] + 8, p[1] - 4}, {p[0] + 6, p[1] + 3}},
                    {.26f, .38f, .40f, 1});
            for (int blade = 0; blade < 3; ++blade)
            {
                const float x = p[0] + blade * 4 - 5, y = p[1] + 1;
                const float tip = x - 4 + blade * 2, height = 9 + facet * 7 - blade * 2;
                AddQuad(shore, {{x, y}, {x + 2, y}, {tip + 1, y - height}, {tip, y - height}},
                        {.25f, .43f, .39f, 1});
            }
        }
    }
}
} // namespace

void Map::Clear()
{
    for (auto &chunk : chunks_)
        RenderBatch::DestroyGeometry(chunk.mesh);
    chunks_.clear();
    lake_ = {};
}
void Map::Build(const std::vector<Tile> &tiles, const Lake *lake)
{
    Profiler::Scope scope("terrain_chunk_build");
    Clear();
    std::map<std::array<int, 4>, std::vector<RenderBatch::Vertex>> grouped;
    std::set<std::pair<int, int>> water;
    for (const auto &tile : tiles)
        if (tile.material == WaterMaterial)
            water.emplace(tile.x, tile.y);
    size_t shoreEdges = 0;
    for (auto &tile : tiles)
    {
        int chunkX = int(std::floor(tile.x / 16.f)), chunkY = int(std::floor(tile.y / 16.f));
        int baseMaterial = tile.material, opaqueLayer = -1;
        for (size_t layer = 0; layer < tile.blends.size(); ++layer)
            if (tile.blends[layer].material >= 0 &&
                *std::min_element(tile.blends[layer].weights.begin(), tile.blends[layer].weights.end()) >
                    .999f)
            {
                baseMaterial = tile.blends[layer].material;
                opaqueLayer = int(layer);
            }
        auto &vertices = grouped[{chunkX, chunkY, 0, baseMaterial}];
        RenderBatch::Vertex quad[4];
        for (int i = 0; i < 4; ++i)
        {
            float x = float(tile.x + TileCornerX[i]), y = float(tile.y + TileCornerY[i]);
            auto p = Project(x, y);
            const auto uv = GroundUv(x, y, baseMaterial);
            // Shared vertex coordinates keep the soft terrain lighting continuous between chunks.
            const float exposure =
                .90f + .10f * std::sin(x * .19f + y * .11f) * std::cos(y * .23f - x * .09f);
            quad[i] = {p[0],
                       p[1],
                       uv[0],
                       uv[1],
                       tile.variation * exposure * tile.red,
                       tile.variation * exposure * tile.green,
                       tile.variation * exposure * tile.blue,
                       1};
        }
        for (int i : {0, 1, 2, 0, 2, 3})
            vertices.push_back(quad[i]);
        for (size_t layer = 0; layer < tile.blends.size(); ++layer)
        {
            const auto &blend = tile.blends[layer];
            if (int(layer) <= opaqueLayer || blend.material < 0 ||
                *std::max_element(blend.weights.begin(), blend.weights.end()) < .001f)
                continue;
            auto &overlay = grouped[{chunkX, chunkY, int(layer) + 1, blend.material}];
            for (int i : {0, 1, 2, 0, 2, 3})
            {
                auto vertex = quad[i];
                const auto uv =
                    GroundUv(float(tile.x + TileCornerX[i]), float(tile.y + TileCornerY[i]), blend.material);
                vertex.u = uv[0];
                vertex.v = uv[1];
                vertex.a = std::clamp(blend.weights[size_t(i)], 0.f, 1.f);
                overlay.push_back(vertex);
            }
            Profiler::Add("terrain_blend_tiles_built");
        }
        if (tile.material == WaterMaterial)
            for (int side = 0; side < 4; ++side)
                if (water.count({tile.x + NeighborX[side], tile.y + NeighborY[side]}) == 0)
                {
                    AddShore(grouped[{chunkX, chunkY, 0, ShoreMaterial}], tile.x, tile.y, side);
                    ++shoreEdges;
                }
    }
    if (lake)
    {
        lake_ = *lake;
        int chunkX = int(std::floor(lake->x / 16.f)), chunkY = int(std::floor(lake->y / 16.f));
        AddLake(grouped[{chunkX, chunkY, 0, WaterMaterial}], grouped[{chunkX, chunkY, 0, ShoreMaterial}],
                *lake);
        shoreEdges += LakeSegments;
    }
    for (auto &entry : grouped)
    {
        float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
        for (auto &v : entry.second)
        {
            left = std::min(left, v.x);
            top = std::min(top, v.y);
            right = std::max(right, v.x);
            bottom = std::max(bottom, v.y);
        }
        int material = entry.first[3];
        unsigned texture =
            material == ShoreMaterial ? Visuals::SolidTexture() : Visuals::MaterialTexture(material);
        if (material == ShoreMaterial)
        {
            std::vector<RenderBatch::Vertex> stone, foam;
            for (auto v : entry.second)
                if (v.a < .99f)
                    foam.push_back(v);
                else
                {
                    v.u = (v.x / 62 + v.y / 31) * .125f;
                    v.v = (v.y / 31 - v.x / 62) * .125f;
                    v.r = std::min(1.f, v.r * 2.2f + .15f);
                    v.g = std::min(1.f, v.g * 2.2f + .15f);
                    v.b = std::min(1.f, v.b * 2.2f + .15f);
                    stone.push_back(v);
                }
            if (!stone.empty())
                chunks_.push_back({material, RenderBatch::CreateGeometry(stone, Visuals::MaterialTexture(1)),
                                   left, top, right, bottom, 0});
            if (!foam.empty())
                chunks_.push_back(
                    {material, RenderBatch::CreateGeometry(foam, texture), left, top, right, bottom, 0});
        }
        else
            chunks_.push_back({material, RenderBatch::CreateGeometry(entry.second, texture), left, top, right,
                               bottom, entry.first[2]});
    }
    Profiler::Add("terrain_shore_edges_built", double(shoreEdges));
}
void Map::Draw(int width, int height, float time) const
{
    Profiler::Scope scope("terrain_submit_cpu");
    Profiler::GpuScope gpu("terrain");
    for (int pass = 0; pass < 6; ++pass)
    {
        if (pass == 4)
            Visuals::BeginWater(time, lake_.x, lake_.y, lake_.radiusX, lake_.radiusY);
        for (auto &chunk : chunks_)
        {
            int chunkPass = chunk.material == ShoreMaterial   ? 5
                            : chunk.material == WaterMaterial ? 4
                                                              : chunk.blendLayer;
            if (chunkPass != pass)
                continue;
            Profiler::Add("terrain_chunks_tested");
            if (!RenderBatch::VisibleRect(chunk.left, chunk.top, chunk.right, chunk.bottom, width, height))
            {
                Profiler::Add("terrain_chunks_culled");
                continue;
            }
            Profiler::Add("terrain_chunks_visible");
            RenderBatch::Geometry(chunk.mesh);
        }
        if (pass == 4)
            Visuals::EndEffect();
    }
}
} // namespace TerrainBatch
