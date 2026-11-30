#pragma once
#include <vector>
namespace TerrainBatch
{
constexpr int SnowMaterial = 8, CanyonMaterial = 9, ShoreMaterial = 12;
static_assert(ShoreMaterial != SnowMaterial && ShoreMaterial != CanyonMaterial,
              "shore and biome material IDs must be distinct");
struct Tile
{
    int x, y, material;
    float variation = 1;
    float red = 1, green = 1, blue = 1;
};
struct Lake
{
    float x, y, radiusX, radiusY;
};
struct Chunk
{
    int material;
    unsigned mesh;
    float left, top, right, bottom;
};
class Map
{
  public:
    void Build(const std::vector<Tile> &tiles, const Lake *lake = nullptr);
    void Draw(int width, int height, float time) const;
    void Clear();
    bool Empty() const
    {
        return chunks_.empty();
    }

  private:
    std::vector<Chunk> chunks_;
    Lake lake_{};
};
} // namespace TerrainBatch
