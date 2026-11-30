#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <gl/GL.h>
#include "JournalArt.h"
#include "EmbeddedImage.h"
#include "RenderBatch.h"
#include "Profiler.h"
#include <algorithm>
#include <vector>
namespace JournalArt
{
namespace
{
constexpr int Pages = 6;
unsigned textures[Pages]{}, ending = 0, endingWidth = 0, endingHeight = 0;
void Upload(unsigned &texture, int width, int height, const unsigned char *pixels)
{
    if (!texture)
        glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
}
void Quad(unsigned texture, float x, float y, float w, float h, bool flip, float opacity)
{
    RenderBatch::Enable(GL_TEXTURE_2D);
    RenderBatch::BindTexture(GL_TEXTURE_2D, texture);
    RenderBatch::Color4f(1, 1, 1, opacity);
    RenderBatch::Begin(GL_QUADS);
    RenderBatch::TexCoord2f(0, flip ? 1.f : 0.f);
    RenderBatch::Vertex2f(x, y);
    RenderBatch::TexCoord2f(1, flip ? 1.f : 0.f);
    RenderBatch::Vertex2f(x + w, y);
    RenderBatch::TexCoord2f(1, flip ? 0.f : 1.f);
    RenderBatch::Vertex2f(x + w, y + h);
    RenderBatch::TexCoord2f(0, flip ? 0.f : 1.f);
    RenderBatch::Vertex2f(x, y + h);
    RenderBatch::End();
    RenderBatch::Disable(GL_TEXTURE_2D);
}
} // namespace
bool Initialize()
{
    Profiler::Scope scope("journal_art_load");
    std::vector<unsigned char> pixels;
    if (!EmbeddedImage::Decode(4301, pixels, endingWidth, endingHeight))
    {
        Profiler::Event("journal_art_load_failed", "v3_ending");
        return false;
    }
    Upload(ending, int(endingWidth), int(endingHeight), pixels.data());
    return true;
}
void Shutdown()
{
    glDeleteTextures(Pages, textures);
    glDeleteTextures(1, &ending);
    for (auto &texture : textures)
        texture = 0;
    ending = 0;
}
void Capture(int page, int width, int height)
{
    if (page < 0 || page >= Pages || width <= 0 || height <= 0)
        return;
    Profiler::Scope scope("journal_capture");
    RenderBatch::Flush();
    std::vector<unsigned char> pixels(size_t(width) * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    Upload(textures[page], width, height, pixels.data());
    Profiler::Add("journal_capture_bytes", double(pixels.size()));
}
bool Draw(int page, float x, float y, float width, float height)
{
    if (page < 0 || page >= Pages || !textures[page])
        return false;
    Profiler::Scope scope("journal_art_submit");
    Profiler::Add("journal_images_drawn");
    Quad(textures[page], x, y, width, height, true, 1);
    return true;
}
void DrawEnding(int width, int height, float opacity)
{
    if (!ending || !endingWidth || !endingHeight)
        return;
    float scale = std::min(float(width) / endingWidth, float(height) / endingHeight);
    float w = endingWidth * scale, h = endingHeight * scale;
    Quad(ending, (width - w) * .5f, (height - h) * .5f, w, h, false, opacity);
}
bool RunTests(std::string &report)
{
    std::vector<unsigned char> pixels;
    unsigned width = 0, height = 0;
    if (!EmbeddedImage::Decode(4301, pixels, width, height) || width < 1024 || height < 768 ||
        pixels.size() != size_t(width) * height * 4)
    {
        report += "FAIL: v3 ending resource decode.\n";
        return false;
    }
    report += "PASS: v3 final still illustration is embedded and decodes offline.\n";
    return true;
}
} // namespace JournalArt
