#pragma once

#include "AssetProvider.h"
#include <iosfwd>

namespace cooker {
// Performs the existing PG inventory through the host's effective sources.
// 0: supported inventory complete; 2: incomplete; fatal input errors throw.
// Neither result certifies full dependency closure or produces an archive.
int resolve_pg_roots(IAssetProvider& provider, std::ostream& output,
    bool inspect_shapes = false);
}
