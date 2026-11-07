#pragma once
#include <string>
#include "pathos/graph.hpp"
#include "pathos/jsonparse.hpp"
namespace pathos {
struct EngineContext { const Graph& g; };
std::string handle_json_command(const EngineContext& ctx, const std::string& line);
}  // namespace pathos
