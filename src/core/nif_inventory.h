#pragma once

#include <iosfwd>
#include <stop_token>
#include <nlohmann/json_fwd.hpp>

namespace cooker {
// Read-only metadata for supported SSE blocks. No geometry compilation or
// static eligibility certification is performed.
nlohmann::json inspect_nif(std::istream& source, std::stop_token stop = {});
}
