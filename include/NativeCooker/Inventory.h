#pragma once

#include "AssetProvider.h"
#include <functional>
#include <iosfwd>
#include <stop_token>

namespace cooker {
enum class InventoryStage { discovering, inspecting_roots, emitting_dependencies, finished };
struct InventoryProgress {
    InventoryStage stage{};
    std::uint64_t completed{};
    std::uint64_t total{}; // Zero if unknown.
};
struct InventoryOptions {
    bool inspect_shapes = false;
    std::stop_token stop;
    std::function<void(const InventoryProgress&)> progress;
};
// Synchronous, serial work. A host owns the worker lifetime and supplies a
// stop token. 0 = supported inventory, 2 = incomplete, 3 = cancelled.
// Fatal input/output errors throw. A cancelled report is never complete.
int resolve_pg_roots(IAssetProvider& provider, std::ostream& output,
    const InventoryOptions& options);
inline int resolve_pg_roots(IAssetProvider& provider, std::ostream& output,
    bool inspect_shapes = false)
{
    InventoryOptions options;
    options.inspect_shapes = inspect_shapes;
    return resolve_pg_roots(provider, output, options);
}
}
