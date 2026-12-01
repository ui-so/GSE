#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <gl/GL.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "DrawStats.h"
#include "RenderBatch.h"
#include "Profiler.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstdint>
#include <fstream>
#include <map>
#include <string>
#include "Visuals.h"
#include "AssetCache.h"
#include "EmbeddedImage.h"
#include "CottageModel.h"
#include "TerrainBatch.h"
#include "CharacterMotion.h"
#include "LocomotionRig.h"
#include "Isometric.h"
namespace Visuals
{
namespace
{
GLuint materials[12]{}, sprites[4]{}, shadow = 0, scene = 0, program = 0, effectsProgram = 0;
constexpr unsigned ScenerySide = 384;
constexpr unsigned SceneryCell = ScenerySide + 2;
constexpr unsigned SceneryAtlasWidth = SceneryCell;
constexpr unsigned SceneryAtlasHeight = 2 * SceneryCell;
constexpr int SceneryResourceIds[] = {4909};
std::vector<RenderBatch::ModelVertex> cottageVertices;
unsigned cottageGeometryIds[2]{};
GLuint sceneryAtlas = 0, buildingDetail = 0;
unsigned paintedTextures[6]{};
struct SpriteCell
{
    float u = 0, v = 0, w = 0, h = 0, aspect = 1, heightRatio = 1, footX = .5f, footY = 1;
};
struct CharacterSheet
{
    unsigned textures[2]{};
    std::array<SpriteCell, 256> cells{};
};
CharacterSheet hwiSheet, residentSheet, residentSheetB, attackSheet, monsterSheet, heroWalkSheet,
    wildlifeSheet, puppetSheet;
std::array<bool, 64> puppetMirrors{};
struct SceneryCellSize
{
    unsigned width = 0, height = 0;
};
SceneryCellSize scenerySizes[1];
int sceneW = 0, sceneH = 0;
using GenFramebuffersT = void(APIENTRY *)(GLsizei, GLuint *);
using BindFramebufferT = void(APIENTRY *)(GLenum, GLuint);
using AttachTextureT = void(APIENTRY *)(GLenum, GLenum, GLenum, GLuint, GLint);
using CheckFramebufferT = GLenum(APIENTRY *)(GLenum);
using DeleteFramebuffersT = void(APIENTRY *)(GLsizei, const GLuint *);
using ActiveTextureT = void(APIENTRY *)(GLenum);
GenFramebuffersT genFramebuffers = nullptr;
BindFramebufferT bindFramebuffer = nullptr;
AttachTextureT attachTexture = nullptr;
CheckFramebufferT checkFramebuffer = nullptr;
DeleteFramebuffersT deleteFramebuffers = nullptr;
ActiveTextureT activeTexture = nullptr;
GLuint sceneFbo = 0, bloomFbo = 0, bloomTexture = 0;
bool sceneTarget = false;
using CreateShaderT = GLuint(APIENTRY *)(GLenum);
using ShaderSourceT = void(APIENTRY *)(GLuint, GLsizei, const char *const *, const GLint *);
using CompileShaderT = void(APIENTRY *)(GLuint);
using GetShaderivT = void(APIENTRY *)(GLuint, GLenum, GLint *);
using CreateProgramT = GLuint(APIENTRY *)();
using AttachShaderT = void(APIENTRY *)(GLuint, GLuint);
using LinkProgramT = void(APIENTRY *)(GLuint);
using GetProgramivT = void(APIENTRY *)(GLuint, GLenum, GLint *);
using UseProgramT = void(APIENTRY *)(GLuint);
using DeleteShaderT = void(APIENTRY *)(GLuint);
using DeleteProgramT = void(APIENTRY *)(GLuint);
using Uniform1iT = void(APIENTRY *)(GLint, GLint);
using Uniform1fT = void(APIENTRY *)(GLint, GLfloat);
using Uniform2fT = void(APIENTRY *)(GLint, GLfloat, GLfloat);
using GetUniformT = GLint(APIENTRY *)(GLuint, const char *);
CreateShaderT createShader;
ShaderSourceT shaderSource;
CompileShaderT compileShader;
GetShaderivT getShaderiv;
CreateProgramT createProgram;
AttachShaderT attachShader;
LinkProgramT linkProgram;
GetProgramivT getProgramiv;
UseProgramT useProgram;
DeleteShaderT deleteShader;
DeleteProgramT deleteProgram;
Uniform1iT uniform1i;
Uniform1fT uniform1f;
Uniform2fT uniform2f;
GetUniformT getUniform;
GLint Uniform(GLuint id, const char *name)
{
    static std::map<std::pair<GLuint, std::string>, GLint> locations;
    auto key = std::make_pair(id, std::string(name));
    auto found = locations.find(key);
    if (found != locations.end())
        return found->second;
    return locations[key] = getUniform(id, name);
}
float noise(int x, int y)
{
    unsigned n = unsigned(x) * 374761393u + unsigned(y) * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return float(n & 65535) / 65535.f;
}
float TextureField(float x, float y, int period)
{
    int ix = int(x), iy = int(y);
    float u = x - ix, v = y - iy;
    u = u * u * (3 - 2 * u);
    v = v * v * (3 - 2 * v);
    float top = noise(ix % period, iy % period) * (1 - u) + noise((ix + 1) % period, iy % period) * u;
    float bottom =
        noise(ix % period, (iy + 1) % period) * (1 - u) + noise((ix + 1) % period, (iy + 1) % period) * u;
    return top * (1 - v) + bottom * v;
}
std::array<float, 3> MaterialColor(int type, int x, int y)
{
    // Broad painted clusters share the slate and moss values used by the scenery.
    x = (x / 2) * 2;
    y = (y / 2) * 2;
    const float field = TextureField(x / 32.f, y / 32.f, 4);
    const float fleck = TextureField(x / 8.f, y / 8.f, 16);
    if (type == 0)
    {
        const float tone = .85f + field * .3f;
        if (fleck > .72f && x % 19 < 3 && y % 23 < 5)
            return {.26f, .38f, .29f};
        return {.15f * tone, .285f * tone, .25f * tone};
    }
    if (type == 3)
        return {.045f, .24f, .30f};
    if (type == 8)
    {
        float shade = .85f + field * .14f;
        return {.61f * shade, .73f * shade, .77f * shade};
    }
    const float px = x / 32.f, py = y / 32.f;
    const int cx = int(px), cy = int(py);
    float best = 20, next = 20, stone = 0, facing = 0;
    for (int j = cy - 1; j <= cy + 1; ++j)
        for (int i = cx - 1; i <= cx + 1; ++i)
        {
            int sx = (i + 4) % 4, sy = (j + 4) % 4;
            float dx = px - (i + .20f + noise(sx + 6, sy) * .60f);
            float dy = py - (j + .20f + noise(sx, sy + 5) * .60f);
            float distance = dx * dx + dy * dy;
            if (distance < best)
            {
                next = best;
                best = distance;
                stone = noise(sx + 19, sy + 9);
                facing = dx + dy;
            }
            else
                next = std::min(next, distance);
        }
    const float edge = next - best;
    if (type == 9)
    {
        float tone = .76f + stone * .23f;
        if (edge < .045f)
            return {.19f, .20f, .23f};
        if (edge < .13f)
            return {.58f * tone, .43f * tone, .29f * tone};
        return {.49f * tone, .35f * tone, .25f * tone};
    }
    if (type == 2 && (stone < .57f || edge < .08f))
    {
        if (field > .65f)
            return {.25f, .34f, .35f};
        return field > .40f ? std::array<float, 3>{.23f, .31f, .34f} : std::array<float, 3>{.20f, .28f, .32f};
    }
    if (edge < .026f)
        return {.18f, .25f, .28f};
    if (edge < .080f)
        return facing < 0 ? std::array<float, 3>{.34f, .43f, .43f} : std::array<float, 3>{.22f, .30f, .34f};
    if (stone < .35f)
        return {.265f, .35f, .385f};
    return stone > .72f ? std::array<float, 3>{.32f, .415f, .43f} : std::array<float, 3>{.285f, .39f, .43f};
}
GLuint upload(int w, int h, const std::vector<unsigned char> &pixels, bool repeat = false)
{
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : 0x812F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : 0x812F);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    return id;
}
void quad(float x, float y, float w, float h, float u, float v, float uw, float vh)
{
    RenderBatch::Begin(GL_QUADS);
    RenderBatch::TexCoord2f(u, v);
    RenderBatch::Vertex2f(x, y);
    RenderBatch::TexCoord2f(u + uw, v);
    RenderBatch::Vertex2f(x + w, y);
    RenderBatch::TexCoord2f(u + uw, v + vh);
    RenderBatch::Vertex2f(x + w, y + h);
    RenderBatch::TexCoord2f(u, v + vh);
    RenderBatch::Vertex2f(x, y + h);
    RenderBatch::End();
}
void LoadScenery()
{
    Profiler::Scope scope("scenery_atlas_load");
    std::vector<unsigned char> atlas(size_t(SceneryAtlasWidth) * SceneryAtlasHeight * 4);
    for (unsigned slot = 0; slot < std::size(SceneryResourceIds); ++slot)
    {
        std::vector<unsigned char> pixels;
        auto &size = scenerySizes[slot];
        if (!EmbeddedImage::Decode(SceneryResourceIds[slot], pixels, size.width, size.height, ScenerySide))
        {
            size = {};
            Profiler::Event("scenery_asset_load_failed", std::to_string(SceneryResourceIds[slot]));
            continue;
        }
        unsigned left = size.width, top = size.height, right = 0, bottom = 0;
        for (unsigned y = 0; y < size.height; ++y)
            for (unsigned x = 0; x < size.width; ++x)
                if (pixels[(size_t(y) * size.width + x) * 4 + 3] > 100)
                {
                    left = std::min(left, x);
                    top = std::min(top, y);
                    right = std::max(right, x);
                    bottom = std::max(bottom, y);
                }
        if (right > left && bottom > top)
        {
            unsigned w = right - left + 1, h = bottom - top + 1;
            std::vector<unsigned char> trimmed(size_t(w) * h * 4);
            for (unsigned y = 0; y < h; ++y)
                std::copy_n(pixels.data() + (size_t(y + top) * size.width + left) * 4, size_t(w) * 4,
                            trimmed.data() + size_t(y) * w * 4);
            pixels = std::move(trimmed);
            size = {w, h};
        }
        for (unsigned y = 0; y < size.height; ++y)
            for (unsigned x = 0; x < size.width; ++x)
            {
                const auto *source = &pixels[(size_t(y) * size.width + x) * 4];
                auto *color = &atlas[(size_t(y + 1) * SceneryAtlasWidth + slot * SceneryCell + x + 1) * 4];
                auto *gray = color + size_t(SceneryCell) * SceneryAtlasWidth * 4;
                std::copy_n(source, 4, color);
                auto luminance =
                    static_cast<unsigned char>(source[0] * .299f + source[1] * .587f + source[2] * .114f);
                gray[0] = gray[1] = gray[2] = luminance;
                gray[3] = source[3];
            }
    }
    sceneryAtlas = upload(SceneryAtlasWidth, SceneryAtlasHeight, atlas);
    Profiler::Event("scenery_atlas_upload_bytes", std::to_string(atlas.size()));
}
// Extract whole connected silhouettes before assigning cells: a source may cross its nominal row.
// Repacking with transparent gutters removes neighbouring heads/boots and linear-filter bleeding.
bool PrepareCharacterSheet(CharacterSheet &sheet, std::vector<unsigned char> &pixels, int resource, int rows,
                           int columns, bool characterBlocks, int &aw, int &ah)
{
    Profiler::Scope scope("character_sheet_load");
    std::vector<unsigned char> source;
    unsigned width = 0, height = 0;
    if (!EmbeddedImage::Decode(resource, source, width, height, 1024))
    {
        Profiler::Event("character_sheet_load_failed", std::to_string(resource));
        return false;
    }
    struct Component
    {
        int left, top, right, bottom;
        std::vector<int> pixels;
    };
    std::vector<int> labels(size_t(width) * height, -1);
    std::vector<Component> components;
    const int cw = int(width) / columns, ch = int(height) / rows;
    std::array<int, 64> selected;
    selected.fill(-1);
    for (int y = 0; y < int(height); ++y)
        for (int x = 0; x < int(width); ++x)
        {
            int seed = y * int(width) + x;
            if (labels[size_t(seed)] >= 0 || source[size_t(seed) * 4 + 3] < 48)
                continue;
            int label = int(components.size());
            Component part{x, y, x, y, {seed}};
            labels[size_t(seed)] = label;
            for (size_t head = 0; head < part.pixels.size(); ++head)
            {
                int index = part.pixels[head], px = index % int(width), py = index / int(width);
                part.left = std::min(part.left, px);
                part.right = std::max(part.right, px);
                part.top = std::min(part.top, py);
                part.bottom = std::max(part.bottom, py);
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx)
                    {
                        int nx = px + dx, ny = py + dy;
                        if (nx < 0 || ny < 0 || nx >= int(width) || ny >= int(height))
                            continue;
                        int next = ny * int(width) + nx;
                        if (labels[size_t(next)] < 0 && source[size_t(next) * 4 + 3] >= 48)
                        {
                            labels[size_t(next)] = label;
                            part.pixels.push_back(next);
                        }
                    }
            }
            int col = std::clamp((part.left + part.right) / 2 / cw, 0, columns - 1);
            int row = std::clamp((part.top + part.bottom) / 2 / ch, 0, rows - 1);
            int &best = selected[size_t(row * columns + col)];
            if (best < 0 || part.pixels.size() > components[size_t(best)].pixels.size())
                best = label;
            components.push_back(std::move(part));
        }
    int side = 8;
    std::array<float, 8> reference{};
    for (int i = 0; i < columns * rows; ++i)
        if (selected[size_t(i)] >= 0)
        {
            const auto &part = components[size_t(selected[size_t(i)])];
            side = std::max({side, part.right - part.left + 5, part.bottom - part.top + 5});
            int actor = characterBlocks ? (i / columns / 4) * 2 + (i % columns / 4) : 0;
            reference[size_t(actor)] = std::max(reference[size_t(actor)], float(part.bottom - part.top + 1));
        }
    aw = side * columns;
    ah = side * rows;
    pixels.assign(size_t(aw) * ah * 4, 0);
    for (int i = 0; i < columns * rows; ++i)
    {
        if (selected[size_t(i)] < 0)
            continue;
        const auto &part = components[size_t(selected[size_t(i)])];
        const int fw = part.right - part.left + 1, fh = part.bottom - part.top + 1;
        const int ox = (i % columns) * side + 2, oy = (i / columns) * side + 2;
        double footSum = 0, torsoSum = 0;
        int torsoSamples = 0;
        int footSamples = 0;
        for (int sy = part.top; sy <= part.bottom; ++sy)
            for (int sx = part.left; sx <= part.right; ++sx)
            {
                size_t index = size_t(sy) * width + sx;
                // Interior detached details are allowed; components outside the silhouette bounds are not.
                if (labels[index] != selected[size_t(i)] && source[index * 4 + 3] < 160)
                    continue;
                size_t out = (size_t(oy + sy - part.top) * aw + ox + sx - part.left) * 4;
                std::copy_n(source.data() + index * 4, 4, pixels.data() + out);
                if (sy > part.top + fh * .3f && sy < part.top + fh * .6f &&
                    labels[index] == selected[size_t(i)])
                {
                    torsoSum += sx - part.left + .5;
                    ++torsoSamples;
                }
                if (sy >= part.bottom - 2 && labels[index] == selected[size_t(i)])
                {
                    footSum += sx - part.left + .5;
                    ++footSamples;
                }
            }
        int actor = characterBlocks ? (i / columns / 4) * 2 + (i % columns / 4) : 0;
        sheet.cells[size_t(i)] = {float(ox) / aw,
                                  float(oy) / ah,
                                  float(fw) / aw,
                                  float(fh) / ah,
                                  float(fw) / fh,
                                  fh / std::max(1.f, reference[size_t(actor)]),
                                  torsoSamples  ? float(torsoSum / torsoSamples / fw)
                                  : footSamples ? float(footSum / footSamples / fw)
                                                : .5f};
    }
    return true;
}
[[maybe_unused]] void LoadCharacterSheet(CharacterSheet &sheet, int resource, int rows = 4, int columns = 8,
                                         bool characterBlocks = true)
{
    std::vector<unsigned char> pixels;
    int aw = 0, ah = 0;
    if (!PrepareCharacterSheet(sheet, pixels, resource, rows, columns, characterBlocks, aw, ah))
        return;
    sheet.textures[0] = upload(aw, ah, pixels);
    for (size_t i = 0; i < pixels.size(); i += 4)
    {
        auto gray =
            static_cast<unsigned char>(pixels[i] * .299f + pixels[i + 1] * .587f + pixels[i + 2] * .114f);
        pixels[i] = pixels[i + 1] = pixels[i + 2] = gray;
    }
    sheet.textures[1] = upload(aw, ah, pixels);
    Profiler::Event("character_sheet_loaded",
                    "resource=" + std::to_string(resource) +
                        ";isolated_foot_pivots=1;upload_bytes=" + std::to_string(pixels.size() * 2));
}
void LoadBakedSheet(CharacterSheet &sheet, int resource, int columns = 8, int rows = 8)
{
    Profiler::Scope scope("quarterview_sprite_load");
    std::vector<unsigned char> pixels;
    unsigned width = 0, height = 0;
    if (!EmbeddedImage::Decode(resource, pixels, width, height, 2048))
    {
        Profiler::Event("quarterview_sprite_failed", std::to_string(resource));
        return;
    }
    for (int row = 0; row < rows; ++row)
        for (int col = 0; col < columns; ++col)
            sheet.cells[size_t(row * columns + col)] = {
                float(col) / columns, float(row) / rows, 1.f / columns, 1.f / rows, .8f, 1, .5f, .82005f};
    sheet.textures[0] = upload(int(width), int(height), pixels);
    for (size_t i = 0; i < pixels.size(); i += 4)
    {
        auto gray =
            static_cast<unsigned char>(pixels[i] * .299f + pixels[i + 1] * .587f + pixels[i + 2] * .114f);
        pixels[i] = pixels[i + 1] = pixels[i + 2] = gray;
    }
    sheet.textures[1] = upload(int(width), int(height), pixels);
    Profiler::Event(
        "quarterview_sprite_loaded",
        "resource=" + std::to_string(resource) + ";camera_elevation_deg=30;fixed_root=1;registration=" +
            std::string(resource == 4901 || resource == 4902 || resource == 4903 || resource == 4905
                            ? "stable_v11"
                            : "native_v10") +
            ";upload_bytes=" + std::to_string(pixels.size() * 2));
}
void LoadPuppet()
{
    Profiler::Scope scope("player_puppet_load");
    std::vector<unsigned char> pixels;
    unsigned width = 0, height = 0;
    if (!EmbeddedImage::Decode(4920, pixels, width, height, 2048) || width != 1024 || height != 1024)
    {
        Profiler::Event("player_puppet_load_failed", "expected=1024x1024");
        return;
    }
    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 8; ++col)
        {
            int left = 128, top = 128, right = 0, bottom = 0;
            for (int y = 0; y < 128; ++y)
                for (int x = 0; x < 128; ++x)
                    if (pixels[(size_t(row * 128 + y) * width + col * 128 + x) * 4 + 3] > 32)
                    {
                        left = std::min(left, x);
                        top = std::min(top, y);
                        right = std::max(right, x + 1);
                        bottom = std::max(bottom, y + 1);
                    }
            if (right <= left || bottom <= top)
            {
                Profiler::Event("player_puppet_load_failed", "empty_part=" + std::to_string(row * 8 + col));
                return;
            }
            auto &cell = puppetSheet.cells[size_t(row * 8 + col)];
            cell = {float(col * 128 + left + .5f) / width, float(row * 128 + top + .5f) / height,
                    float(right - left - 1) / width, float(bottom - top - 1) / height,
                    float(right - left) / float(bottom - top)};
            if (col >= 6)
            {
                double upper = 0, lower = 0, upperA = 0, lowerA = 0;
                for (int y = top; y < bottom; ++y)
                    for (int x = left; x < right; ++x)
                    {
                        const auto a = pixels[(size_t(row * 128 + y) * width + col * 128 + x) * 4 + 3];
                        if (y < top + (bottom - top) * .35f)
                        {
                            upper += x * a;
                            upperA += a;
                        }
                        if (y > bottom - (bottom - top) * .35f)
                        {
                            lower += x * a;
                            lowerA += a;
                        }
                    }
                float desired = (row == 1 || row == 4 || row == 6)   ? -1.f
                                : (row == 2 || row == 5 || row == 7) ? 1.f
                                                                     : 0;
                if (row == 0)
                    desired = col == 6 ? 1.f : -1.f;
                puppetMirrors[size_t(row * 8 + col)] =
                    upperA > 0 && lowerA > 0 && desired * (lower / lowerA - upper / upperA) < -1;
            }
        }
    puppetSheet.textures[0] = upload(int(width), int(height), pixels);
    for (size_t i = 0; i < pixels.size(); i += 4)
        pixels[i] = pixels[i + 1] = pixels[i + 2] =
            static_cast<unsigned char>(pixels[i] * .299f + pixels[i + 1] * .587f + pixels[i + 2] * .114f);
    puppetSheet.textures[1] = upload(int(width), int(height), pixels);
    Profiler::Event("player_puppet_loaded", "parts=64;independent_legs=2;walk_run_torsos=2;upload_bytes=" +
                                                std::to_string(pixels.size() * 2));
}
struct RigPoint
{
    float x, y;
};
void PuppetSegment(int index, RigPoint a, RigPoint b, float width, bool mirror = false)
{
    const auto &cell = puppetSheet.cells[size_t(index)];
    if (index % 8 >= 2 && index % 8 <= 5)
    {
        const float span = std::max(.001f, std::hypot(b.x - a.x, b.y - a.y));
        const float ex = (b.x - a.x) / span * 1.6f, ey = (b.y - a.y) / span * 1.6f;
        a.x -= ex;
        a.y -= ey;
        b.x += ex;
        b.y += ey;
    }
    const float length = std::max(.001f, std::hypot(b.x - a.x, b.y - a.y));
    const float nx = (b.y - a.y) / length * width * .5f, ny = -(b.x - a.x) / length * width * .5f;
    const float u = mirror ? cell.u + cell.w : cell.u, w = mirror ? -cell.w : cell.w;
    RenderBatch::Begin(GL_QUADS);
    RenderBatch::TexCoord2f(u, cell.v);
    RenderBatch::Vertex2f(a.x - nx, a.y - ny);
    RenderBatch::TexCoord2f(u + w, cell.v);
    RenderBatch::Vertex2f(a.x + nx, a.y + ny);
    RenderBatch::TexCoord2f(u + w, cell.v + cell.h);
    RenderBatch::Vertex2f(b.x + nx, b.y + ny);
    RenderBatch::TexCoord2f(u, cell.v + cell.h);
    RenderBatch::Vertex2f(b.x - nx, b.y - ny);
    RenderBatch::End();
}
void DrawPuppet(float x, float y, int facing, int action, float phase, float fade,
                const LocomotionRig::State *motion)
{
    Profiler::Scope scope("player_puppet_submit");
    constexpr float c = .70710678f;
    constexpr float dx[] = {c, -c, c, -c, 0, 1, -1, 0}, dy[] = {c, c, -c, -c, 1, 0, 0, -1};
    const int face = std::clamp(facing, 0, 7);
    const float cycle = motion ? motion->cycle : phase / 1.6f;
    const float run = motion ? motion->runWeight : action == 4 ? 1.f : 0.f;
    const float weight = motion ? motion->moveWeight : (action == 1 || action == 4) ? 1.f : 0.f;
    const float hipHeight = 27 + weight * ((1 - run) * (-.6f * std::cos(cycle * LocomotionRig::Pi * 4)) +
                                           run * (1.2f + 2.5f * std::cos(cycle * LocomotionRig::Pi * 4)));
    struct Leg
    {
        RigPoint hip, knee, ankle, sole;
        int side;
        bool contact;
        float groundDepth;
    };
    std::array<Leg, 2> legs{};
    auto project = [&](float forward, float side, float elevation) {
        const auto p = Isometric::Project(dx[face] * forward - dy[face] * side,
                                          dy[face] * forward + dx[face] * side, elevation);
        return RigPoint{x + p.x, y + p.y};
    };
    for (int side = 0; side < 2; ++side)
    {
        auto foot = LocomotionRig::FootAt(cycle + side * .5f, run);
        foot.forward *= weight;
        foot.lift *= weight;
        const float lateral = side == 0 ? -.135f : .135f;
        // Pose the knee toward travel while pinning the independent sole to its stance trajectory.
        // A supported leg stays nearly straight; the recovering leg folds without a rigid hinge silhouette.
        const float flex = !foot.contact ? (.12f + .16f * run) * weight : .015f * weight;
        const float kneeForward = foot.forward * .5f + flex;
        const float kneeHeight = (hipHeight + foot.lift + 8) * .5f + (!foot.contact ? foot.lift * .18f : 0);
        legs[size_t(side)] = {project(0, lateral, hipHeight),
                              project(kneeForward, lateral, kneeHeight),
                              project(foot.forward, lateral, foot.lift + 8),
                              project(foot.forward, lateral, foot.lift),
                              side,
                              foot.contact || weight < .02f,
                              project(foot.forward, lateral, 0).y};
        if (foot.contact || weight < .02f)
            SoftShadow(legs[size_t(side)].sole.x, legs[size_t(side)].sole.y + 1, 5, .28f, .28f);
    }
    if (legs[0].groundDepth > legs[1].groundDepth)
        std::swap(legs[0], legs[1]);
    RenderBatch::Enable(GL_TEXTURE_2D);
    for (int pass = 0; pass < (fade > 0 ? 2 : 1); ++pass)
    {
        RenderBatch::BindTexture(GL_TEXTURE_2D, puppetSheet.textures[pass]);
        for (size_t layer = 0; layer < legs.size(); ++layer)
        {
            const auto &leg = legs[layer];
            const float shade = layer == 0 ? .84f : 1.f;
            RenderBatch::Color4f(shade, shade, shade, pass ? std::clamp(fade, 0.f, 1.f) : 1.f);
            PuppetSegment(face * 8 + 2 + leg.side, leg.hip, leg.knee, 11.f);
            PuppetSegment(face * 8 + 4 + leg.side, leg.knee, leg.ankle, 9.f);
            const int index = face * 8 + 6 + leg.side;
            PuppetSegment(index, {leg.sole.x, leg.sole.y - 9.5f}, leg.sole,
                          9.5f * puppetSheet.cells[size_t(index)].aspect, puppetMirrors[size_t(index)]);
        }
        RenderBatch::Color4f(1, 1, 1, pass ? std::clamp(fade, 0.f, 1.f) : 1.f);
        const int torso = face * 8 + (run > .5f ? 1 : 0);
        const auto hip = project(0, 0, hipHeight);
        const auto lean = Isometric::Project(dx[face] * .10f * run, dy[face] * .10f * run, 0);
        PuppetSegment(torso, {hip.x + lean.x, hip.y - 50 + lean.y}, hip,
                      50 * puppetSheet.cells[size_t(torso)].aspect);
    }
    RenderBatch::Disable(GL_TEXTURE_2D);
    Profiler::Add("player_run_weight", run);
    Profiler::Add("player_left_foot_lift", LocomotionRig::FootAt(cycle, run).lift * weight);
    Profiler::Add("player_right_foot_lift", LocomotionRig::FootAt(cycle + .5f, run).lift * weight);
    Profiler::Add("player_puppet_parts", 7 * (fade > 0 ? 2 : 1));
    Profiler::Add(run > .5f ? "player_run_poses" : "player_walk_poses");
    Profiler::Add("player_left_foot_forward", LocomotionRig::FootAt(cycle, run).forward * weight);
    Profiler::Add("player_right_foot_forward", LocomotionRig::FootAt(cycle + .5f, run).forward * weight);
}
constexpr float BakedHeight = 100.84f;
void DrawCell(const CharacterSheet &sheet, int index, float x, float y, float height, float fade,
              bool mirror = false, float bend = 0)
{
    const auto &cell = sheet.cells[size_t(index)];
    height *= cell.heightRatio;
    const float width = height * cell.aspect;
    const float foot = mirror ? 1 - cell.footX : cell.footX;
    const float u = mirror ? cell.u + cell.w : cell.u, uw = mirror ? -cell.w : cell.w;
    RenderBatch::Enable(GL_TEXTURE_2D);
    for (int pass = 0; pass < (fade > 0 ? 2 : 1); ++pass)
    {
        RenderBatch::BindTexture(GL_TEXTURE_2D, sheet.textures[pass]);
        RenderBatch::Color4f(1, 1, 1, pass ? std::clamp(fade, 0.f, 1.f) : 1.f);
        const int strips = std::abs(bend) > .01f ? 4 : 1;
        for (int strip = 0; strip < strips; ++strip)
        {
            float a = float(strip) / strips, b = float(strip + 1) / strips;
            float ax = std::sin(a * 3.14159265f) * bend, bx = std::sin(b * 3.14159265f) * bend;
            float left = x - width * foot, top = y - height * cell.footY + .5f;
            RenderBatch::Begin(GL_QUADS);
            RenderBatch::TexCoord2f(u, cell.v + cell.h * a);
            RenderBatch::Vertex2f(left + ax, top + height * a);
            RenderBatch::TexCoord2f(u + uw, cell.v + cell.h * a);
            RenderBatch::Vertex2f(left + width + ax, top + height * a);
            RenderBatch::TexCoord2f(u + uw, cell.v + cell.h * b);
            RenderBatch::Vertex2f(left + width + bx, top + height * b);
            RenderBatch::TexCoord2f(u, cell.v + cell.h * b);
            RenderBatch::Vertex2f(left + bx, top + height * b);
            RenderBatch::End();
        }
    }
    RenderBatch::Disable(GL_TEXTURE_2D);
    Profiler::Add("character_sprites_drawn");
}
[[maybe_unused]] void DrawCharacter(const CharacterSheet &sheet, float x, float y, float height, int face,
                                    int frame, float fade, int actor = 0, float bend = 0)
{
    const int row = (actor / 2) * 8 + std::clamp(face, 0, 7), col = (actor % 2) * 4 + frame % 4;
    DrawCell(sheet, row * 8 + col, x, y, height, fade, false, bend);
}
void LoadWorldPaintings()
{
    Profiler::Scope scope("painted_world_load");
    for (int atlas = 0; atlas < 3; ++atlas)
    {
        std::vector<unsigned char> pixels;
        unsigned width = 0, height = 0;
        if (!EmbeddedImage::Decode(atlas == 2 ? 4918 : 4907 + atlas, pixels, width, height, 2048))
        {
            Profiler::Event("painted_art_failed", "atlas=" + std::to_string(atlas));
            continue;
        }
        paintedTextures[atlas * 2] = upload(int(width), int(height), pixels);
        for (size_t i = 0; i < pixels.size(); i += 4)
            pixels[i] = pixels[i + 1] = pixels[i + 2] =
                static_cast<unsigned char>(pixels[i] * .299f + pixels[i + 1] * .587f + pixels[i + 2] * .114f);
        paintedTextures[atlas * 2 + 1] = upload(int(width), int(height), pixels);
        Profiler::Event("painted_world_atlas_loaded", "atlas=" + std::to_string(atlas) + ";upload_bytes=" +
                                                          std::to_string(pixels.size() * 2));
    }
}
void LoadPaintedMaterials()
{
    Profiler::Scope scope("painted_material_load");
    constexpr int side = 256;
    for (int type : {0, 1, 2, 3, 8, 9})
    {
        auto pixels = AssetCache::LoadOrCreate(
            "reference-ground-v13-" + std::to_string(type), side * side * 4, [type, side] {
                AssetCache::Bytes data;
                unsigned imageWidth = 0, imageHeight = 0;
                const int resource = type == 0   ? 4910
                                     : type == 1 ? 4911
                                     : type == 2 ? 4912
                                     : type == 3 ? 4917
                                     : type == 8 ? 4913
                                                 : 4914;
                if (EmbeddedImage::Decode(resource, data, imageWidth, imageHeight, side) &&
                    imageWidth == unsigned(side) && imageHeight == unsigned(side))
                    return data;
                Profiler::Event("painted_art_failed", "terrain_resource=" + std::to_string(resource));
                data.resize(side * side * 4);
                for (int y = 0; y < side; ++y)
                    for (int x = 0; x < side; ++x)
                    {
                        auto color = MaterialColor(type, x / 2, y / 2);
                        size_t i = size_t(y * side + x) * 4;
                        for (int c = 0; c < 3; ++c)
                            data[i + c] =
                                static_cast<unsigned char>(std::clamp(color[size_t(c)], 0.f, 1.f) * 255);
                        data[i + 3] = 255;
                    }
                return data;
            });
        if (materials[type])
            glDeleteTextures(1, &materials[type]);
        materials[type] = upload(side, side, pixels, true);
        if (type < 3)
        {
            for (size_t i = 0; i < pixels.size(); i += 4)
            {
                auto gray = static_cast<unsigned char>(pixels[i] * .299f + pixels[i + 1] * .587f +
                                                       pixels[i + 2] * .114f);
                pixels[i] = pixels[i + 1] = pixels[i + 2] = gray;
            }
            if (materials[type + 4])
                glDeleteTextures(1, &materials[type + 4]);
            materials[type + 4] = upload(side, side, pixels, true);
        }
    }
    Profiler::Event("painted_materials_loaded", "style=v13_reference_painted;cached=1;side=256");
}
void DrawResident(float x, float y, int palette, int facing, int action, float distance, bool frozen)
{
    int actor = std::clamp(palette - 1, 0, 7);
    float stride = actor == 6 ? .648f : .9f;
    int frame = action == 1 ? CharacterMotion::WalkFrame(distance, stride, 4) : 4;
    int row = (actor % 4 / 2) * 8 + std::clamp(facing, 0, 7), col = (actor % 2) * 5 + frame;
    DrawCell(actor < 4 ? residentSheet : residentSheetB, row * 10 + col, x, y,
             actor == 6 ? BakedHeight * .72f : BakedHeight, frozen ? 1.f : 0.f);
}
struct Pixel
{
    unsigned char r, g, b, a;
};
// Rasterize actual animation frames once; gameplay selects atlas cells, not stick-figure transforms.
const int FW = 64, FH = 80, COLS = 8, ROWS = 16, AW = FW * COLS, AH = FH * ROWS;
std::vector<unsigned char> atlasPreview;
std::vector<unsigned char> bakeSprite(int palette)
{
    std::vector<unsigned char> pixels(AW * AH * 4, 0);
    const Pixel outfits[] = {{55, 63, 82, 255},  {113, 87, 65, 255},  {79, 108, 112, 255},
                             {75, 92, 113, 255}, {100, 86, 116, 255}, {161, 125, 81, 255},
                             {74, 112, 90, 255}, {174, 169, 146, 255}};
    for (int action = 0; action < 4; action++)
        for (int face = 0; face < 4; face++)
            for (int frame = 0; frame < 8; frame++)
            {
                int ox = frame * FW, oy = (action * 4 + face) * FH;
                auto put = [&](int x, int y, Pixel c) {
                    if (x < 0 || x >= FW || y < 0 || y >= FH)
                        return;
                    size_t i = size_t((oy + y) * AW + ox + x) * 4;
                    pixels[i] = c.r;
                    pixels[i + 1] = c.g;
                    pixels[i + 2] = c.b;
                    pixels[i + 3] = c.a;
                };
                auto box = [&](int x, int y, int w, int h, Pixel c) {
                    for (int yy = y; yy < y + h; yy++)
                        for (int xx = x; xx < x + w; xx++)
                            put(xx, yy, c);
                };
                auto oval = [&](int x, int y, int rx, int ry, Pixel c) {
                    for (int yy = -ry; yy <= ry; yy++)
                        for (int xx = -rx; xx <= rx; xx++)
                            if (float(xx * xx) / (rx * rx) + float(yy * yy) / (ry * ry) <= 1)
                                put(x + xx, y + yy, c);
                };
                float phase = frame * 6.2831853f / 8;
                int swing = action == 1 ? int(sinf(phase) * 5) : 0,
                    bob = action == 1 ? int(fabsf(sinf(phase)) * 2) : frame / 4;
                Pixel dark{26, 31, 31, 255}, leather{66, 49, 38, 255}, skin{191, 155, 117, 255},
                    cloth = outfits[palette];
                // Boots, trousers, split cloak, tunic, belt, shoulder panels, gloves, hood and facial
                // direction.
                box(23, 57 + swing, 7, 16 - swing, dark);
                box(35, 57 - swing, 7, 16 + swing, dark);
                box(21, 70 + swing / 2, 10, 5, leather);
                box(35, 70 - swing / 2, 10, 5, leather);
                for (int y = 29; y < 64; y++)
                {
                    int spread = 9 + (y - 29) / 5;
                    for (int x = 32 - spread; x <= 32 + spread; x++)
                    {
                        Pixel c = cloth;
                        const int fold = std::abs(x - 32 + (y - 32) / 7);
                        float shade = .61f + float(32 + spread - x) / (spread * 2) * .42f;
                        shade += fold % 7 < 2 ? -.10f : .04f;
                        if (x == 32 - spread || x == 32 + spread || y == 63)
                            shade *= .61f;
                        c.r = static_cast<unsigned char>(c.r * shade);
                        c.g = static_cast<unsigned char>(c.g * shade);
                        c.b = static_cast<unsigned char>(c.b * shade);
                        put(x, y - bob, c);
                    }
                }
                box(23, 48 - bob, 19, 4, leather);
                box(23, 47 - bob, 19, 1, {109, 77, 49, 255});
                box(31, 48 - bob, 4, 4, {187, 151, 82, 255});
                oval(21, 33 - bob, 5, 6, cloth);
                oval(43, 33 - bob, 5, 6, cloth);
                int hand = action == 3   ? int(12 + 12 * sinf(phase))
                           : action == 2 ? int(9 + 5 * sinf(phase))
                                         : swing;
                box(17, 36 - bob, 5, 13 + hand / 2, leather);
                oval(19, 50 - bob + hand / 2, 3, 4, skin);
                box(44, 36 - bob - hand, 5, 14, leather);
                oval(46, 50 - bob - hand, 3, 4, skin);
                oval(32, 22 - bob, 11, 13, dark);
                oval(32, 19 - bob, 10, 11, cloth);
                oval(29, 15 - bob, 7, 5,
                     {static_cast<unsigned char>(cloth.r * .9f), static_cast<unsigned char>(cloth.g * .91f),
                      static_cast<unsigned char>(cloth.b * .94f), 255});
                if (face != 3)
                {
                    int shift = face == 1 ? -3 : face == 2 ? 3 : 0;
                    oval(32 + shift, 25 - bob, 7, 8, skin);
                    box(27 + shift, 27 - bob, 2, 3, {223, 174, 122, 255});
                    box(26 + shift, 18 - bob, 13, 4, leather);
                    box(29 + shift, 25 - bob, 2, 2, dark);
                    if (face == 0)
                        box(35, 25 - bob, 2, 2, dark);
                    box(31 + shift, 30 - bob, 4, 1, leather);
                }
                box(29, 35 - bob, 3, 11, {156, 135, 94, 255});
                box(38, 36 - bob, 2, 10, {51, 47, 38, 255});
                if (action == 3)
                {
                    box(46, 29 - bob - hand, 3, 25, {169, 178, 174, 255});
                    box(42, 48 - bob - hand, 11, 3, {139, 106, 52, 255});
                }
                if (palette == 1)
                {
                    box(24, 39 - bob, 16, 23, {91, 67, 46, 255});
                    box(26, 42 - bob, 12, 2, {132, 109, 75, 255});
                }
                if (palette == 2)
                {
                    box(18, 43 - bob, 7, 15, {110, 77, 45, 255});
                    box(16, 42 - bob, 12, 3, {177, 144, 91, 255});
                }
                if (palette == 3)
                {
                    oval(32, 17 - bob, 13, 7, {97, 111, 124, 255});
                    box(20, 20 - bob, 24, 2, {156, 166, 164, 255});
                }
                if (palette == 4)
                {
                    box(19, 40 - bob, 10, 15, {98, 67, 60, 255});
                    box(20, 42 - bob, 8, 1, {196, 173, 116, 255});
                }
                if (palette == 5)
                {
                    oval(32, 15 - bob, 12, 5, {177, 135, 79, 255});
                    box(18, 17 - bob, 28, 2, {95, 68, 42, 255});
                }
                if (palette == 6)
                {
                    box(18, 42 - bob, 6, 14, {92, 110, 63, 255});
                    box(38, 38 - bob, 6, 10, {95, 120, 67, 255});
                }
                if (palette == 7)
                {
                    box(30, 35 - bob, 5, 25, {189, 171, 122, 255});
                    box(28, 39 - bob, 9, 2, {214, 194, 143, 255});
                }
                if (palette == 0)
                {
                    box(23, 14 - bob, 8, 4, {209, 215, 213, 255});
                    box(33, 14 - bob, 8, 4, {232, 233, 222, 255});
                    if (face == 3)
                        oval(32, 23 - bob, 4, 6, {201, 212, 213, 255});
                    box(18, 32 - bob, 8, 3, {137, 155, 155, 255});
                    box(20, 35 - bob, 5, 2, {83, 109, 117, 255});
                    box(26, 42 - bob, 3, 12, {192, 161, 110, 255});
                    box(48, 49 - bob - hand, 6, 9, {218, 163, 71, 255});
                    box(50, 51 - bob - hand, 2, 5, {255, 232, 162, 255});
                }
            }
    return pixels;
}
GLuint shader(GLenum type, const char *src)
{
    GLuint id = createShader(type);
    shaderSource(id, 1, &src, nullptr);
    compileShader(id);
    GLint ok = 0;
    getShaderiv(id, 0x8B81, &ok);
    if (!ok)
    {
        deleteShader(id);
        return 0;
    }
    return id;
}
void loadPost()
{
#define LOAD(v, t, n)                                                                                        \
    v = reinterpret_cast<t>(glfwGetProcAddress(n));                                                          \
    if (!v || reinterpret_cast<uintptr_t>(v) <= 3 || reinterpret_cast<intptr_t>(v) == -1)                    \
    return
    LOAD(createShader, CreateShaderT, "glCreateShader");
    LOAD(shaderSource, ShaderSourceT, "glShaderSource");
    LOAD(compileShader, CompileShaderT, "glCompileShader");
    LOAD(getShaderiv, GetShaderivT, "glGetShaderiv");
    LOAD(createProgram, CreateProgramT, "glCreateProgram");
    LOAD(attachShader, AttachShaderT, "glAttachShader");
    LOAD(linkProgram, LinkProgramT, "glLinkProgram");
    LOAD(getProgramiv, GetProgramivT, "glGetProgramiv");
    LOAD(useProgram, UseProgramT, "glUseProgram");
    LOAD(deleteShader, DeleteShaderT, "glDeleteShader");
    LOAD(deleteProgram, DeleteProgramT, "glDeleteProgram");
    LOAD(uniform1i, Uniform1iT, "glUniform1i");
    LOAD(uniform1f, Uniform1fT, "glUniform1f");
    LOAD(uniform2f, Uniform2fT, "glUniform2f");
    LOAD(getUniform, GetUniformT, "glGetUniformLocation");
#undef LOAD
    const char *vs = "#version 120\nvarying vec2 uv;void "
                     "main(){gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;uv=gl_MultiTexCoord0.xy;}";
    const char *fs = R"GLSL(#version 120
uniform sampler2D scene;uniform sampler2D bloomImage;uniform int pass;uniform int bloomReady;uniform vec2 pixel;varying vec2 uv;
vec3 bright(vec2 p){vec3 s=texture2D(scene,p).rgb;return s*smoothstep(0.54,0.91,max(max(s.r,s.g),s.b));}
void main(){vec3 c=texture2D(scene,uv).rgb;
 vec3 bloom=vec3(0);if(pass==1||bloomReady==0)bloom=(bright(uv+vec2(pixel.x*6.0,0.0))+bright(uv-vec2(pixel.x*6.0,0.0))+bright(uv+vec2(0.0,pixel.y*6.0))+bright(uv-vec2(0.0,pixel.y*6.0)))*0.25;
 if(pass==1){gl_FragColor=vec4(bloom,1);return;}
 if(bloomReady==1)bloom=texture2D(bloomImage,uv).rgb;
 float light=dot(c,vec3(0.299,0.587,0.114));
 c=mix(vec3(light),c,1.025);
 float chroma=max(max(c.r,c.g),c.b)-min(min(c.r,c.g),c.b);
 c+=(1.0-smoothstep(0.05,0.56,light))*smoothstep(0.02,0.1,chroma)*vec3(-0.012,0.004,0.031);
 c=(c+bloom*0.24)*(1.15-c*0.15);
 vec2 d=(uv-0.5)*vec2(1.0,0.84);c*=1.0-0.62*dot(d,d);
 // Very restrained, stable two-pixel pigment clusters. World only: HUD is drawn after this pass.
 vec2 pigment=floor(gl_FragCoord.xy/2.0);
 float grain=fract(dot(pigment,vec2(0.06711056,0.00583715)))-0.5;
 vec3 pigmentColor=floor(clamp(c+grain*0.007,0.0,1.0)*63.0+0.5)/63.0;
 c=mix(c,pigmentColor,0.22);
 gl_FragColor=vec4(clamp(c,0.0,1.0),1.0);})GLSL";
    GLuint a = shader(0x8B31, vs), b = shader(0x8B30, fs);
    if (!a || !b)
    {
        if (a)
            deleteShader(a);
        if (b)
            deleteShader(b);
        return;
    }
    program = createProgram();
    attachShader(program, a);
    attachShader(program, b);
    linkProgram(program);
    GLint ok = 0;
    getProgramiv(program, 0x8B82, &ok);
    deleteShader(a);
    deleteShader(b);
    if (!ok)
    {
        deleteProgram(program);
        program = 0;
    }
}
void loadEffects()
{
    if (!program)
        return;
    const char *vertex = R"GLSL(#version 120
varying vec2 uv;varying vec2 world;varying vec4 tint;
void main(){gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;uv=gl_MultiTexCoord0.xy;world=gl_Vertex.xy;tint=gl_Color;})GLSL";
    const char *fragment = R"GLSL(#version 120
uniform sampler2D image;uniform float clock;uniform int mode;uniform vec2 lakeCenter;uniform vec2 lakeRadii;varying vec2 uv;varying vec2 world;varying vec4 tint;
void main(){
 if(mode==0){
  vec2 p=floor(world*0.5)*2.0;
  vec2 flow=uv+vec2(clock*0.004,-clock*0.003);
  vec3 base=texture2D(image,flow).rgb;
  vec2 position=vec2(p.x/62.0+p.y/31.0,-p.x/62.0+p.y/31.0);
  float rim=0.0;
  if(lakeRadii.x>0.0){
   float radius=length((position-lakeCenter)/lakeRadii);
   rim=smoothstep(0.48,0.98,radius);
  }
  vec3 c=base*1.25+vec3(0.015,0.04,0.05);
  c=mix(c,base*0.55+vec3(0.045,0.24,0.25),smoothstep(0.5,0.98,rim)*0.55);
  vec2 cell=floor(p/vec2(27.0,12.0));
  float random=fract(sin(dot(cell,vec2(127.1,311.7)))*43758.5453);
  float phase=fract(clock*0.15+random);
  float stripe=step(0.78,fract((p.y+floor(clock*2.0))/12.0));
  float fragment=step(0.86,random)*step(0.14,fract(p.x/27.0+phase*0.15));
  float reflection=stripe*fragment*(0.3+rim*0.35);
  c+=vec3(0.18,0.43,0.36)*reflection;
  float glint=step(0.995,random)*step(0.91,sin(clock*1.6+random*20.0));
  c+=vec3(0.34,0.62,0.49)*glint*stripe;
  gl_FragColor=vec4(c*tint.rgb,1.0);
 }else{
  float y=1.0-uv.y;float bend=sin(y*10.0-clock*6.0)*0.08*y+sin(clock*9.0+y*17.0)*0.025;
  float x=abs(uv.x-0.5-bend);float radius=(1.0-y)*0.30*(0.8+0.2*sin(clock*7.0+y*11.0));
  float shape=(1.0-smoothstep(radius*0.65,radius+0.045,x))*smoothstep(0.0,0.10,y)*(1.0-smoothstep(0.8,1.0,y));
  float core=1.0-smoothstep(0.0,radius+0.01,x);vec3 c=mix(vec3(1.0,0.16,0.025),vec3(1.0,0.85,0.28),core*(1.0-y));
  float spark=step(0.992,fract(sin(floor(uv.x*31.0)*17.13+floor((uv.y+clock*.45)*24.0)*41.71)*437.5))*smoothstep(.4,.9,y)*.45;
  if(mode==2)c=vec3(dot(c,vec3(0.299,0.587,0.114)));
  gl_FragColor=vec4(c,max(shape,spark));
 }
})GLSL";
    GLuint v = shader(0x8B31, vertex), f = shader(0x8B30, fragment);
    if (!v || !f)
    {
        if (v)
            deleteShader(v);
        if (f)
            deleteShader(f);
        return;
    }
    effectsProgram = createProgram();
    attachShader(effectsProgram, v);
    attachShader(effectsProgram, f);
    linkProgram(effectsProgram);
    GLint okay = 0;
    getProgramiv(effectsProgram, 0x8B82, &okay);
    deleteShader(v);
    deleteShader(f);
    if (!okay)
    {
        deleteProgram(effectsProgram);
        effectsProgram = 0;
    }
}
} // namespace
bool Initialize()
{
    LoadScenery();
    LoadWorldPaintings();
    for (int type = 0; type < 4; type++)
    {
        auto data =
            AssetCache::LoadOrCreate("moonlit-material-v4-" + std::to_string(type), 128 * 128 * 4, [type]() {
                std::vector<unsigned char> data(128 * 128 * 4);
                for (int y = 0; y < 128; y++)
                    for (int x = 0; x < 128; x++)
                    {
                        const auto rgb = MaterialColor(type, x, y);
                        size_t i = size_t(y * 128 + x) * 4;
                        for (size_t channel = 0; channel < rgb.size(); ++channel)
                            data[i + channel] =
                                static_cast<unsigned char>(std::clamp(rgb[channel], 0.f, 1.f) * 255);
                        data[i + 3] = 255;
                    }
                return data;
            });
        materials[type] = upload(128, 128, data, true);
        for (size_t i = 0; i < data.size(); i += 4)
        {
            auto gray =
                static_cast<unsigned char>(data[i] * .299f + data[i + 1] * .587f + data[i + 2] * .114f);
            data[i] = data[i + 1] = data[i + 2] = gray;
        }
        materials[type + 4] = upload(128, 128, data, true);
    }
    LoadPaintedMaterials();
    LoadBakedSheet(residentSheet, 4902, 10, 16);
    LoadBakedSheet(residentSheetB, 4903, 10, 16);
    LoadBakedSheet(hwiSheet, 4904, 9, 8);
    LoadBakedSheet(heroWalkSheet, 4901, 9, 8);
    LoadPuppet();
    LoadBakedSheet(attackSheet, 4905);
    LoadBakedSheet(monsterSheet, 4906, 4, 4);
    LoadBakedSheet(wildlifeSheet, 4916, 4, 3);
    if (!residentSheet.textures[0])
    {
        std::vector<unsigned char> spriteAtlas(size_t(AW * 4) * AH * 2 * 4);
        for (int i = 0; i < 8; ++i)
        {
            auto pixels = AssetCache::LoadOrCreate(("regional-resident-sprite-v4-" + std::to_string(i)),
                                                   AW * AH * 4, [i]() { return bakeSprite(i); });
            for (int y = 0; y < AH; ++y)
                std::copy_n(pixels.data() + size_t(y) * AW * 4, AW * 4,
                            spriteAtlas.data() + (size_t(y + (i / 4) * AH) * AW * 4 + (i % 4) * AW) * 4);
            if (i == 0)
                atlasPreview = pixels;
        }
        sprites[0] = upload(AW * 4, AH * 2, spriteAtlas);
        for (size_t i = 0; i < spriteAtlas.size(); i += 4)
        {
            auto gray = static_cast<unsigned char>(spriteAtlas[i] * .299f + spriteAtlas[i + 1] * .587f +
                                                   spriteAtlas[i + 2] * .114f);
            spriteAtlas[i] = spriteAtlas[i + 1] = spriteAtlas[i + 2] = gray;
        }
        sprites[1] = upload(AW * 4, AH * 2, spriteAtlas);
    }
    auto pixels = AssetCache::LoadOrCreate("shadow", 128 * 128 * 4, []() {
        std::vector<unsigned char> pixels(128 * 128 * 4);
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++)
            {
                float d = std::sqrt(powf((x - 63.5f) / 64, 2) + powf((y - 63.5f) / 64, 2));
                int i = (y * 128 + x) * 4;
                pixels[i] = 7;
                pixels[i + 1] = 13;
                pixels[i + 2] = 18;
                pixels[i + 3] = static_cast<unsigned char>(std::max(0.f, 1 - d) * std::max(0.f, 1 - d) * 220);
            }
        return pixels;
    });
    // One texture for soft shadows, tinted light pools and solid geometry.
    std::vector<unsigned char> shadowAtlas(384 * 128 * 4, 255);
    for (int y = 0; y < 128; ++y)
    {
        auto *row = shadowAtlas.data() + y * 384 * 4;
        std::copy_n(pixels.data() + y * 128 * 4, 128 * 4, row);
        for (int x = 0; x < 128; ++x)
            row[(x + 128) * 4 + 3] = pixels[(y * 128 + x) * 4 + 3];
    }
    shadow = upload(384, 128, shadowAtlas);
    RenderBatch::SetSolidTexture(shadow, .75f, .5f);
    cottageVertices = CottageModel::Load();
    std::vector<RenderBatch::Vertex> cottageGeometry;
    for (const auto &vertex : cottageVertices)
        cottageGeometry.push_back({vertex.x, vertex.y, .75f, .5f, vertex.r, vertex.g, vertex.b, 1});
    cottageGeometryIds[0] = RenderBatch::CreateGeometry(cottageGeometry, shadow);
    for (auto &vertex : cottageGeometry)
        vertex.r = vertex.g = vertex.b = vertex.r * .299f + vertex.g * .587f + vertex.b * .114f;
    cottageGeometryIds[1] = RenderBatch::CreateGeometry(cottageGeometry, shadow);
    glGenTextures(1, &scene);
    loadPost();
    loadEffects();
    genFramebuffers = reinterpret_cast<GenFramebuffersT>(glfwGetProcAddress("glGenFramebuffers"));
    bindFramebuffer = reinterpret_cast<BindFramebufferT>(glfwGetProcAddress("glBindFramebuffer"));
    attachTexture = reinterpret_cast<AttachTextureT>(glfwGetProcAddress("glFramebufferTexture2D"));
    checkFramebuffer = reinterpret_cast<CheckFramebufferT>(glfwGetProcAddress("glCheckFramebufferStatus"));
    deleteFramebuffers = reinterpret_cast<DeleteFramebuffersT>(glfwGetProcAddress("glDeleteFramebuffers"));
    activeTexture = reinterpret_cast<ActiveTextureT>(glfwGetProcAddress("glActiveTexture"));
    if (genFramebuffers && bindFramebuffer && attachTexture && checkFramebuffer && deleteFramebuffers &&
        activeTexture)
    {
        genFramebuffers(1, &sceneFbo);
        genFramebuffers(1, &bloomFbo);
        glGenTextures(1, &bloomTexture);
    }
    else
        Profiler::Event("postprocess_fallback", "framebuffer_objects_unavailable");
    return program != 0;
}
unsigned MaterialTexture(int material)
{
    return materials[material];
}
unsigned BuildingDetailTexture()
{
    return buildingDetail;
}
void Cave(float x, float y)
{
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, paintedTextures[4]);
    RenderBatch::Color4f(1, 1, 1, 1);
    quad(x - 70, y - 90, 140, 90, 0, 0, 1, 1);
    RenderBatch::Disable(GL_TEXTURE_2D);
}
unsigned PaintedTexture(bool buildings, bool frozen)
{
    return paintedTextures[(buildings ? 0 : 2) + (frozen ? 1 : 0)];
}
unsigned SolidTexture()
{
    return shadow;
}
bool DrawScenery(Scenery kind, float x, float y, float scale, float opacity, bool frozen)
{
    if (kind == Scenery::Cottage)
    {
        Profiler::Add("cottage_models_drawn");
        RenderBatch::Disable(GL_TEXTURE_2D);
        if (opacity >= 1)
        {
            RenderBatch::PushMatrix();
            RenderBatch::Translatef(x, y, 0);
            RenderBatch::Scalef(scale, scale, 1);
            RenderBatch::Geometry(cottageGeometryIds[frozen ? 1 : 0]);
            RenderBatch::PopMatrix();
        }
        else
        {
            RenderBatch::Begin(GL_TRIANGLES);
            for (auto vertex : cottageVertices)
            {
                if (frozen)
                    vertex.r = vertex.g = vertex.b = vertex.r * .299f + vertex.g * .587f + vertex.b * .114f;
                RenderBatch::Color4f(vertex.r, vertex.g, vertex.b, opacity);
                RenderBatch::Vertex2f(x + vertex.x * scale, y + vertex.y * scale);
            }
            RenderBatch::End();
        }
        return !cottageVertices.empty();
    }
    constexpr unsigned slot = 0;
    const auto &size = scenerySizes[slot];
    if (!size.width)
        return false;
    const float h = 126.f * scale;
    const float w = h * size.width / size.height;
    const float foot = 0;
    const float u = (slot * SceneryCell + 1.5f) / SceneryAtlasWidth;
    const float v = ((frozen ? SceneryCell : 0) + 1.5f) / SceneryAtlasHeight;
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, sceneryAtlas);
    RenderBatch::Color4f(1, 1, 1, opacity);
    quad(x - w * .5f, y + foot - h, w, h, u, v, (size.width - 1.f) / SceneryAtlasWidth,
         (size.height - 1.f) / SceneryAtlasHeight);
    RenderBatch::Disable(GL_TEXTURE_2D);
    return true;
}
bool RunTests(std::string &report)
{
    for (int resource : SceneryResourceIds)
    {
        std::vector<unsigned char> pixels;
        unsigned width = 0, height = 0;
        if (!EmbeddedImage::Decode(resource, pixels, width, height, ScenerySide) ||
            std::max(width, height) != ScenerySide || pixels.size() != size_t(width) * height * 4)
        {
            report += "FAIL: embedded scenery PNG decode or atlas dimensions.\n";
            return false;
        }
        size_t transparent = 0, solid = 0;
        for (size_t i = 3; i < pixels.size(); i += 4)
        {
            transparent += pixels[i] < 16;
            solid += pixels[i] > 240;
        }
        if (transparent < pixels.size() / 40 || solid < pixels.size() / 16)
        {
            report += "FAIL: embedded scenery PNG alpha.\n";
            return false;
        }
    }
    report += "PASS: embedded tree decodes with alpha into the scenery atlas.\n";
    for (int resource : {4501, 4502, 4503})
    {
        std::vector<unsigned char> pixels;
        unsigned w = 0, h = 0;
        if (!EmbeddedImage::Decode(resource, pixels, w, h) || w < 700 || h < 700 || pixels[3] > 16)
        {
            report += "FAIL: character sheet decode or transparent corner.\n";
            return false;
        }
        const int cols = 8, rows = resource == 4501 ? 4 : 8, cw = int(w) / cols, ch = int(h) / rows;
        for (int row = 0; row < rows; ++row)
            for (int col = 0; col < cols; ++col)
            {
                int opaque = 0;
                for (int y = 1; y < ch - 1; y += 3)
                    for (int x = 1; x < cw - 1; x += 3)
                        if (pixels[(size_t(row * ch + y) * w + col * cw + x) * 4 + 3] > 160)
                            ++opaque;
                if (opaque < 30)
                {
                    report += "FAIL: empty animation cell.\n";
                    return false;
                }
            }
    }
    for (int resource : {4501, 4502, 4503, 4504, 4505, 4701})
    {
        CharacterSheet sheet;
        std::vector<unsigned char> pixels;
        int aw = 0, ah = 0;
        int rows = resource == 4502 || resource == 4503 ? 8 : 4;
        int columns = resource >= 4504 && resource != 4701 ? 4 : 8;
        if (!PrepareCharacterSheet(sheet, pixels, resource, rows, columns, columns == 8 && resource != 4701,
                                   aw, ah))
            return false;
        int side = aw / columns;
        for (int i = 0; i < rows * columns; ++i)
        {
            const auto &cell = sheet.cells[size_t(i)];
            if (cell.w <= 0 || cell.h <= 0 || cell.heightRatio <= 0 || cell.heightRatio > 1 ||
                cell.footX < 0 || cell.footX > 1)
            {
                report += "FAIL: isolated animation frame or foot pivot.\n";
                return false;
            }
            for (int y = 0; y < side; ++y)
                for (int x = 0; x < side; ++x)
                    if ((x < 2 || y < 2 || x >= side - 2 || y >= side - 2) &&
                        pixels[(size_t(i / columns * side + y) * aw + i % columns * side + x) * 4 + 3])
                    {
                        report += "FAIL: sprite frame gutter contamination.\n";
                        return false;
                    }
        }
    }
    report += "PASS: isolated silhouettes, transparent gutters and grounded foot pivots for every walk, "
              "sword and monster frame.\n";
    report += "PASS: embedded Hwi, Hwa and resident animation cells decode with transparent corners.\n";
    for (int resource : {4901, 4902, 4903, 4904, 4905, 4906})
    {
        std::vector<unsigned char> pixels;
        unsigned w = 0, h = 0;
        if (!EmbeddedImage::Decode(resource, pixels, w, h) || pixels[3] != 0 || w < 384 || h < 480)
        {
            report += "FAIL: baked quarterview atlas.\n";
            return false;
        }
    }
    report +=
        "PASS: fixed-root 30 degree quarterview atlases for player, residents, companion and monsters.\n";
    for (int resource = 4907; resource <= 4918; ++resource)
    {
        std::vector<unsigned char> pixels;
        unsigned w = 0, h = 0;
        if (!EmbeddedImage::Decode(resource, pixels, w, h) || pixels.size() != size_t(w) * h * 4)
        {
            report += "FAIL: painted world material, prop or wildlife decode.\n";
            return false;
        }
    }
    report += "PASS: reference painted v13 building, prop, tree, material, water and wildlife resources "
              "decode.\n";
    return CottageModel::RunTests(report);
}
void MaterialQuad(int material, const float *xy, float variation, float time)
{
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, materials[material]);
    RenderBatch::Color4f(variation, variation, variation, 1);
    float t = material == 3 ? time * .024f : 0;
    RenderBatch::Begin(GL_QUADS);
    for (int i = 0; i < 4; i++)
    {
        RenderBatch::TexCoord2f((i == 1 || i == 2 ? 1.f : 0) + t, (i >= 2 ? 1.f : 0) + t * .5f);
        RenderBatch::Vertex2f(xy[i * 2], xy[i * 2 + 1]);
    }
    RenderBatch::End();
    RenderBatch::Disable(GL_TEXTURE_2D);
}
void Sprite(float x, float y, int palette, int facing, int action, float phase, bool frozen, float fade,
            const LocomotionRig::State *motion)
{
    if (palette == 0 && hwiSheet.textures[0])
    {
        if (puppetSheet.textures[0] && action != 3)
        {
            DrawPuppet(x, y, facing, action, phase, frozen ? 1.f : fade, motion);
            Profiler::Add("character_sprites_drawn");
            return;
        }
        const int walkFrame = action == 1 ? CharacterMotion::WalkFrame(phase, 1.6f, 8) : 8;
        if (action == 3 && attackSheet.textures[0])
        {
            const int frame = std::clamp(int(phase * 8), 0, 7);
            DrawCell(attackSheet, std::clamp(facing, 0, 7) * 8 + frame, x, y, BakedHeight, frozen ? 1 : fade);
            Profiler::Add("sword_attack_sprites_drawn");
        }
        else
            DrawCell(heroWalkSheet, std::clamp(facing, 0, 7) * 9 + walkFrame, x, y, BakedHeight,
                     frozen ? 1 : fade, false, 0);
        return;
    }
    if (palette > 0 && residentSheet.textures[0])
    {
        DrawResident(x, y, palette, facing, action, phase, frozen);
        return;
    }
    palette %= 8;
    int frame = int(phase * 8) % 8;
    int row = std::clamp(action, 0, 3) * 4 + std::clamp(facing, 0, 3);
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, sprites[frozen ? 1 : 0]);
    RenderBatch::Color4f(1, 1, 1, 1);
    quad(x - 25, y - 59, 50, 62, (frame / 8.f + (palette % 4)) * .25f, (row / 16.f + (palette / 4)) * .5f,
         1 / 32.f, 1 / 32.f);
    if (!frozen && fade > 0)
    {
        RenderBatch::BindTexture(GL_TEXTURE_2D, sprites[1]);
        RenderBatch::Color4f(1, 1, 1, std::clamp(fade, 0.f, 1.f));
        quad(x - 25, y - 59, 50, 62, (frame / 8.f + (palette % 4)) * .25f, (row / 16.f + (palette / 4)) * .5f,
             1 / 32.f, 1 / 32.f);
    }
    RenderBatch::Disable(GL_TEXTURE_2D);
}
void Monster(float x, float y, int kind, float phase, bool flash, bool left, float scale)
{
    Profiler::Scope scope("monster_sprite_submit");
    int row = std::clamp(kind, 0, 3), frame = int(phase * 6) % 4;
    DrawCell(monsterSheet, row * 4 + frame, x, y, BakedHeight * scale, flash ? .7f : 0.f, left);
    Profiler::Add("monster_sprites_drawn");
}
void Wildlife(float x, float y, int kind, float phase, bool left, bool frozen)
{
    constexpr int rows[] = {0, 2, 1};
    int row = rows[std::clamp(kind, 0, 2)], frame = int(phase) % 4;
    DrawCell(wildlifeSheet, row * 4 + frame, x, y, BakedHeight, frozen ? 1.f : 0.f, left);
    Profiler::Add("wildlife_sprites_drawn");
}
void Companion(float x, float y, int facing, float phase, bool wary, float bank)
{
    if (!hwiSheet.textures[0])
        return;
    RenderBatch::PushMatrix();
    RenderBatch::Translatef(x, y - 4, 0);
    const float angle = bank * .0174532925f, c = std::cos(angle), sn = std::sin(angle);
    const GLfloat rotation[] = {c, sn, 0, 0, -sn, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    RenderBatch::MultMatrixf(rotation);
    RenderBatch::Translatef(-x, -y + 4, 0);
    DrawCell(hwiSheet, std::clamp(facing, 0, 7) * 9 + 8, x, y + 14, BakedHeight, 0, false,
             std::sin(phase * (wary ? 1.7f : 2.3f)) * .45f);
    RenderBatch::PopMatrix();
}
void GroundContacts(float x, float y, int palette, int facing, int action, float distance)
{
    constexpr float c = .70710678f;
    constexpr float dx[] = {c, -c, c, -c, 0, 1, -1, 0}, dy[] = {c, c, -c, -c, 1, 0, 0, -1};
    facing = std::clamp(facing, 0, 7);
    float scale = palette == 7 ? .72f : 1.f;
    float stride = palette == 0 ? 1.6f : palette == 7 ? .648f : .9f;
    int frames = palette == 0 ? 8 : 4;
    float phase = float(CharacterMotion::WalkFrame(distance, stride, frames)) / frames;
    SoftShadow(x, y + 1, 17 * scale, .24f, .45f);
    if (palette == 0 && puppetSheet.textures[0])
        return;
    for (int side : {-1, 1})
    {
        auto foot = action == 1
                        ? CharacterMotion::FootAt(phase + (side > 0 ? .5f : 0), palette == 0 ? 1.6f : .9f)
                        : CharacterMotion::Foot{};
        if (action == 3)
            foot.forward = .07f * side;
        if (!foot.contact)
            continue;
        float f = (foot.forward + .045f) * scale, r = side * .10f * scale;
        auto offset = Isometric::Project(dx[facing] * f - dy[facing] * r, dy[facing] * f + dx[facing] * r);
        SoftShadow(x + offset.x, y + offset.y + 1, 6 * scale, .35f, .45f);
    }
}
void SoftShadow(float x, float y, float radius, float stretch, float opacity)
{
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, shadow);
    RenderBatch::Color4f(1, 1, 1, opacity);
    quad(x - radius, y - radius * stretch, radius * 2, radius * stretch * 2, .5f / 384, 0, 127.f / 384, 1);
    RenderBatch::Disable(GL_TEXTURE_2D);
}
void LightPool(float x, float y, float radius, float stretch, float r, float g, float b, float opacity)
{
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, shadow);
    RenderBatch::Color4f(r, g, b, opacity);
    quad(x - radius, y - radius * stretch, radius * 2, radius * stretch * 2, 128.5f / 384, 0, 127.f / 384, 1);
    RenderBatch::Disable(GL_TEXTURE_2D);
}
bool PostAvailable()
{
    return program != 0;
}
void BeginScene(int width, int height, bool enabled)
{
    Profiler::Scope scope("render_target_setup");
    RenderBatch::Flush();
    sceneTarget = false;
    if (!program || !enabled)
    {
        if (bindFramebuffer)
            bindFramebuffer(0x8D40, 0);
        return;
    }
    if (width != sceneW || height != sceneH)
    {
        sceneW = width;
        sceneH = height;
        for (int i = 0; i < (sceneFbo ? 2 : 1); ++i)
        {
            GLuint textureId = i == 0 ? scene : bloomTexture;
            glBindTexture(GL_TEXTURE_2D, textureId);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, i == 0 ? width : std::max(1, width / 2),
                         i == 0 ? height : std::max(1, height / 2), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            if (sceneFbo)
            {
                bindFramebuffer(0x8D40, i == 0 ? sceneFbo : bloomFbo);
                attachTexture(0x8D40, 0x8CE0, GL_TEXTURE_2D, textureId, 0);
                if (checkFramebuffer(0x8D40) != 0x8CD5)
                {
                    Profiler::Event("postprocess_fallback", "framebuffer_incomplete");
                    deleteFramebuffers(1, &sceneFbo);
                    deleteFramebuffers(1, &bloomFbo);
                    sceneFbo = bloomFbo = 0;
                    break;
                }
            }
        }
    }
    if (sceneFbo)
    {
        bindFramebuffer(0x8D40, sceneFbo);
        sceneTarget = true;
        glClear(GL_COLOR_BUFFER_BIT);
    }
    else if (bindFramebuffer)
        bindFramebuffer(0x8D40, 0);
}
void PostProcess(int width, int height, bool enabled)
{
    Profiler::Scope scope("postprocess_cpu");
    Profiler::GpuScope gpu("postprocess");
    RenderBatch::Flush();
    if (!program || !enabled)
        return;
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, scene);
    RenderBatch::Disable(GL_BLEND);
    useProgram(program);
    uniform1i(Uniform(program, "scene"), 0);
    uniform1i(Uniform(program, "bloomImage"), 1);
    uniform2f(Uniform(program, "pixel"), 1.f / width, 1.f / height);
    uniform1i(Uniform(program, "bloomReady"), sceneTarget ? 1 : 0);
    if (sceneTarget)
    {
        bindFramebuffer(0x8D40, bloomFbo);
        glViewport(0, 0, std::max(1, width / 2), std::max(1, height / 2));
        uniform1i(Uniform(program, "pass"), 1);
        quad(0, 0, float(width), float(height), 0, 1, 1, -1);
        RenderBatch::Flush();
        bindFramebuffer(0x8D40, 0);
        glViewport(0, 0, width, height);
        activeTexture(0x84C1);
        glBindTexture(GL_TEXTURE_2D, bloomTexture);
        activeTexture(0x84C0);
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, scene);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width, height);
        Profiler::Add("framebuffer_copy_bytes", double(width) * height * 4);
    }
    uniform1i(Uniform(program, "pass"), 0);
    RenderBatch::Color4f(1, 1, 1, 1);
    quad(0, 0, float(width), float(height), 0, 1, 1, -1);
    RenderBatch::Flush();
    useProgram(0);
    RenderBatch::Disable(GL_TEXTURE_2D);
    RenderBatch::Enable(GL_BLEND);
}
void SaveAtlas(const char *path)
{
    auto data = atlasPreview;
    unsigned w = AW, h = AH;
    if (data.empty() && !EmbeddedImage::Decode(4501, data, w, h))
        return;
    BITMAPFILEHEADER f{};
    BITMAPINFOHEADER b{};
    f.bfType = 0x4D42;
    f.bfOffBits = sizeof(f) + sizeof(b);
    f.bfSize = f.bfOffBits + w * h * 4;
    b.biSize = sizeof(b);
    b.biWidth = static_cast<LONG>(w);
    b.biHeight = -static_cast<LONG>(h);
    b.biPlanes = 1;
    b.biBitCount = 32;
    for (size_t i = 0; i < data.size(); i += 4)
        std::swap(data[i], data[i + 2]);
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(&f), sizeof(f));
    out.write(reinterpret_cast<const char *>(&b), sizeof(b));
    out.write(reinterpret_cast<const char *>(data.data()), data.size());
}
void BeginWater(float time, float x, float y, float radiusX, float radiusY)
{
    if (!effectsProgram)
        return;
    RenderBatch::Flush();
    useProgram(effectsProgram);
    uniform1i(Uniform(effectsProgram, "image"), 0);
    uniform1i(Uniform(effectsProgram, "mode"), 0);
    uniform2f(Uniform(effectsProgram, "lakeCenter"), x, y);
    uniform2f(Uniform(effectsProgram, "lakeRadii"), radiusX, radiusY);
    uniform1f(Uniform(effectsProgram, "clock"), time);
}
void EndEffect()
{
    if (!effectsProgram)
        return;
    RenderBatch::Flush();
    useProgram(0);
}
bool EffectsAvailable()
{
    return effectsProgram != 0;
}
void Flame(float x, float y, float scale, float time, bool frozen)
{
    if (!effectsProgram)
        return;
    RenderBatch::Flush();
    useProgram(effectsProgram);
    uniform1i(Uniform(effectsProgram, "mode"), frozen ? 2 : 1);
    uniform1f(Uniform(effectsProgram, "clock"), frozen ? 0.f : time);
    // The procedural flame consumes UV even though it does not sample this texture.
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, shadow);
    RenderBatch::Color4f(1, 1, 1, 1);
    quad(x - 22 * scale, y - 47 * scale, 44 * scale, 53 * scale, 0, 0, 1, 1);
    RenderBatch::Flush();
    useProgram(0);
    RenderBatch::Disable(GL_TEXTURE_2D);
}
void Shutdown()
{
    glDeleteTextures(2, wildlifeSheet.textures);
    glDeleteTextures(6, paintedTextures);
    glDeleteTextures(2, heroWalkSheet.textures);
    glDeleteTextures(2, attackSheet.textures);
    glDeleteTextures(2, monsterSheet.textures);
    if (sceneFbo)
        deleteFramebuffers(1, &sceneFbo);
    if (bloomFbo)
        deleteFramebuffers(1, &bloomFbo);
    if (bloomTexture)
        glDeleteTextures(1, &bloomTexture);
    glDeleteTextures(2, hwiSheet.textures);
    glDeleteTextures(2, puppetSheet.textures);
    glDeleteTextures(2, residentSheetB.textures);
    glDeleteTextures(2, residentSheet.textures);
    glDeleteTextures(12, materials);
    glDeleteTextures(4, sprites);
    glDeleteTextures(1, &shadow);
    glDeleteTextures(1, &sceneryAtlas);
    glDeleteTextures(1, &buildingDetail);
    glDeleteTextures(1, &scene);
    if (program)
        deleteProgram(program);
    if (effectsProgram)
        deleteProgram(effectsProgram);
    effectsProgram = 0;
    program = 0;
    atlasPreview.clear();
    cottageVertices.clear();
    RenderBatch::DestroyGeometry(cottageGeometryIds[0]);
    RenderBatch::DestroyGeometry(cottageGeometryIds[1]);
    cottageGeometryIds[0] = cottageGeometryIds[1] = 0;
}
} // namespace Visuals
