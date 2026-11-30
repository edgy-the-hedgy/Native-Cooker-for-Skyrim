#pragma once

#include <iosfwd>
#include <stop_token>
#include <nlohmann/json_fwd.hpp>

namespace cooker {
// Validates a supported tightly packed DDS resource and describes its exact
// subresource source ranges. Does not allocate GPU resources or write payloads.
nlohmann::json inspect_dds(std::istream& source, std::stop_token stop = {});
}
