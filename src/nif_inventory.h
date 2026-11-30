#pragma once

#include <filesystem>
#include <nlohmann/json_fwd.hpp>

namespace cooker {
// Read-only metadata for supported SSE blocks. No geometry compilation or
// static eligibility certification is performed.
nlohmann::json inspect_nif(const std::filesystem::path& path);
}
