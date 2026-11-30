#pragma once

#include <filesystem>
#include <iosfwd>

namespace cooker {
// Reports verified loose PG roots, not compiled assets or dependency closure.
// 0: supported root discovery succeeded; 2: incomplete root discovery.
// Fatal input errors are reported to the caller.
int resolve_pg_roots(const std::filesystem::path& data_directory, std::ostream& output, bool inspect_shapes = false);
}
