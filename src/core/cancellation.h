#pragma once
#include <stop_token>

namespace cooker {
struct InventoryCancelled {};
inline void check_cancel(std::stop_token stop)
{
    if (stop.stop_requested()) throw InventoryCancelled{};
}
}
