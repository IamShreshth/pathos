#include "pathos/commands.hpp"
#include "pathos/json.hpp"
namespace pathos {
std::string handle_json_command(const EngineContext&, const std::string& line) {
    JsonWriter j;
    j.begin_object().field("ok", false).field("error", "unsupported command: " + line).end_object();
    return j.str();
}
}  // namespace pathos
