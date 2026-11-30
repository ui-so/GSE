#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <gl/GL.h>
#include "DrawStats.h"
#include "RenderBatch.h"
#include "Profiler.h"
#include "SceneModels.h"
#include "AssetCache.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace SceneModels
{
namespace
{
struct Primitive
{
    std::uint32_t shape = 0;
    float x = 0, y = 0, w = 0, h = 0, u = 0, v = 0, r = 0, g = 0, b = 0, a = 1;
    std::uint32_t animated = 0;
};
struct Model
{
    std::uint32_t count = 0;
    std::array<Primitive, 96> parts{};
};
std::array<Model, static_cast<int>(Kind::Count)> models;
std::array<unsigned, static_cast<int>(Kind::Count)> meshIds{};
Model Generate(Kind kind)
{
    Model model{};
    auto Add = [&](std::uint32_t shape, float x, float y, float w, float h, float r, float g, float b,
                   std::uint32_t animated = 0) {
        Primitive p{};
        p.shape = shape;
        p.x = x;
        p.y = y;
        p.w = w;
        p.h = h;
        p.r = r;
        p.g = g;
        p.b = b;
        p.animated = animated;
        model.parts[model.count++] = p;
    };
    auto Triangle = [&](float x, float y, float u, float v, float w, float h, float r, float g, float b) {
        Add(2, x, y, w, h, r, g, b);
        model.parts[model.count - 1].u = u;
        model.parts[model.count - 1].v = v;
    };
    switch (kind)
    {
    case Kind::Crystal:
        Triangle(0, -70, -18, -16, 0, 0, .28f, .72f, .81f);
        Triangle(0, -70, 0, 0, 22, -18, .48f, .34f, .78f);
        Triangle(0, -70, -4, -22, 6, -30, .75f, .93f, .85f);
        Triangle(-18, -16, 0, 0, -5, -17, .17f, .42f, .57f);
        break;
    case Kind::Tree:
        Triangle(-13, -1, -4, -36, 2, -3, .24f, .32f, .36f);
        Triangle(-4, -36, 5, -34, 13, 1, .10f, .16f, .23f);
        for (int i = 0; i < 4; i++)
        {
            float y = -15.f - i * 21, w = 35.f - i * 6;
            Triangle(2, y - 40, -w, y - 2, -6, y + 5, .14f + i * .015f, .26f + i * .015f, .29f);
            Triangle(2, y - 40, -6, y + 5, w, y, .085f, .16f + i * .012f, .23f);
            Triangle(2, y - 40, -w * .76f, y - 9, -3, y - 11, .23f + i * .015f, .38f + i * .012f, .37f);
            Triangle(-4, y - 11, w * .76f, y - 7, 6, y + 3, .11f, .23f, .27f);
        }
        break;
    case Kind::Rock:
        Add(0, 0, -8, 21, 11, .14f, .23f, .31f);
        Triangle(-18, -12, -5, -26, 16, -12, .36f, .47f, .46f);
        Triangle(-5, -26, 21, -11, 5, -6, .24f, .34f, .40f);
        break;
    case Kind::Boar:
        for (int i = 0; i < 4; i++)
            Add(1, -15.f + i * 9, -16, 4, 16, .17f, .13f, .12f, 1 + std::uint32_t(i % 2));
        Add(0, 0, -20, 23, 13, .37f, .24f, .18f);
        Add(0, -2, -26, 17, 7, .46f, .31f, .23f);
        Add(0, 22, -24, 11, 9, .38f, .25f, .19f);
        Triangle(14, -28, 16, -42, 25, -31, .29f, .20f, .16f);
        Add(0, 29, -23, 6, 5, .26f, .17f, .15f);
        Add(0, 25, -28, 2, 2, .85f, .38f, .16f);
        Triangle(28, -18, 35, -15, 34, -25, .81f, .75f, .61f);
        break;
    case Kind::Wraith:
        Triangle(0, -60, -19, -3, 20, -3, .28f, .37f, .35f);
        Triangle(0, -52, 0, -4, 20, -3, .13f, .23f, .24f);
        Add(0, 0, -48, 11, 14, .42f, .48f, .42f);
        Add(0, -4, -50, 3, 3, .55f, .87f, .81f);
        Add(0, 5, -50, 3, 3, .55f, .87f, .81f);
        Add(1, -5, -39, 10, 2, .11f, .19f, .18f);
        Add(1, 16, -34, 5, 19, .39f, .36f, .29f, 1);
        break;
    case Kind::Potion:
        Add(1, -3, -22, 6, 7, .50f, .40f, .23f);
        Add(0, 0, -9, 8, 10, .19f, .48f, .39f);
        Add(0, -2, -12, 3, 5, .45f, .79f, .62f);
        Add(1, -5, -12, 10, 5, .58f, .61f, .43f);
        break;
    case Kind::Coin:
        Add(0, 0, -5, 9, 5, .71f, .50f, .18f);
        Add(0, 0, -7, 8, 4, .94f, .74f, .35f);
        Add(1, -1, -10, 2, 6, .63f, .39f, .11f);
        break;
    case Kind::Brazier:
        Add(1, -17, -6, 34, 5, .20f, .14f, .09f);
        Add(0, 0, -7, 20, 7, .25f, .23f, .21f);
        Add(0, 0, -10, 15, 5, .09f, .08f, .075f);
        break;
    case Kind::FoxCompanion:
        Add(0, -18, -3, 17, 7, .17f, .55f, .76f, 1);
        Add(0, -27, -5, 9, 5, .65f, .88f, .98f, 1);
        Add(0, -3, -5, 13, 8, .20f, .62f, .83f);
        Add(0, 1, -2, 8, 5, .70f, .90f, .96f);
        Add(0, 11, -11, 9, 8, .28f, .68f, .88f);
        Triangle(3, -16, 5, -29, 12, -17, .26f, .61f, .83f);
        Triangle(12, -18, 20, -29, 20, -13, .22f, .58f, .81f);
        Triangle(7, -17, 7, -25, 11, -17, .62f, .82f, .94f);
        Triangle(14, -17, 19, -24, 18, -15, .62f, .82f, .94f);
        Triangle(12, -9, 25, -6, 16, -2, .76f, .91f, .97f);
        Add(0, 23, -6, 2, 2, .08f, .19f, .29f);
        Add(0, 13, -12, 2, 2, .05f, .16f, .23f);
        Add(0, 0, 3, 4, 3, .71f, .89f, .97f);
        Add(0, 9, 2, 4, 3, .71f, .89f, .97f);
        break;
    case Kind::MercenaryKit:
        Triangle(-9, -35, -17, -3, 17, -6, .17f, .23f, .25f);
        Triangle(-17, -3, -8, -11, -3, -4, .13f, .18f, .20f);
        Add(1, 9, -29, 10, 17, .31f, .24f, .17f);
        Add(1, 9, -24, 10, 2, .49f, .39f, .24f);
        Add(1, -12, -22, 6, 3, .76f, .74f, .63f);
        Add(1, 8, -17, 6, 3, .76f, .74f, .63f);
        Triangle(-14, -2, -10, -31, -7, -29, .45f, .49f, .48f);
        Add(1, -12, -34, 8, 3, .64f, .48f, .23f);
        break;
    default:
        break;
    }
    return model;
}
} // namespace
void Initialize()
{
    for (int i = 0; i < static_cast<int>(Kind::Count); i++)
    {
        const auto kind = static_cast<Kind>(i);
        const auto key = kind == Kind::Tree || kind == Kind::Rock ? "moonlit-model-" + std::to_string(i)
                                                                  : "model-" + std::to_string(i);
        auto bytes = AssetCache::LoadOrCreate(key, sizeof(Model), [kind]() {
            Model model = Generate(kind);
            AssetCache::Bytes data(sizeof(Model));
            std::memcpy(data.data(), &model, sizeof(Model));
            return data;
        });
        if (bytes.size() == sizeof(Model))
            std::memcpy(&models[i], bytes.data(), sizeof(Model));
        std::vector<RenderBatch::ModelVertex> vertices;
        auto Emit = [&](const Primitive &p, float x, float y) {
            vertices.push_back({x, y, p.r, p.g, p.b, p.a, float(p.animated)});
        };
        for (unsigned part = 0; part < models[i].count; ++part)
        {
            const auto &p = models[i].parts[part];
            if (p.shape == 0)
            {
                for (int j = 0; j < 32; ++j)
                {
                    float a = j * 6.2831853f / 32, b = (j + 1) * 6.2831853f / 32;
                    Emit(p, p.x, p.y);
                    Emit(p, p.x + std::cos(a) * p.w, p.y + std::sin(a) * p.h);
                    Emit(p, p.x + std::cos(b) * p.w, p.y + std::sin(b) * p.h);
                }
            }
            else if (p.shape == 1)
            {
                Emit(p, p.x, p.y);
                Emit(p, p.x + p.w, p.y);
                Emit(p, p.x + p.w, p.y + p.h);
                Emit(p, p.x, p.y);
                Emit(p, p.x + p.w, p.y + p.h);
                Emit(p, p.x, p.y + p.h);
            }
            else
            {
                Emit(p, p.x, p.y);
                Emit(p, p.u, p.v);
                Emit(p, p.w, p.h);
            }
        }
        meshIds[i] = RenderBatch::CreateMesh(vertices);
    }
}
void Draw(Kind kind, float x, float y, float scale, float phase, bool flash)
{
    RenderBatch::Mesh(meshIds[static_cast<int>(kind)], x, y, scale, phase, flash);
}
} // namespace SceneModels
