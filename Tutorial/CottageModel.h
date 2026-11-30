#pragma once
#include "RenderBatch.h"
#include <string>
#include <vector>

namespace CottageModel
{
std::vector<RenderBatch::ModelVertex> Load(int region = 0, int role = 6);
bool RunTests(std::string &report);
} // namespace CottageModel
