#include <NativeCooker/Inventory.h>
#include "loose_asset_provider.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>

int wmain(int argc, wchar_t** argv)
{
    if (argc == 2 && std::wstring_view(argv[1]) == L"--help") {
        std::cout << "Native Cooker 0.5.0\n"
            "Usage: native-cooker <resolve-pg|inspect-pg> --data <effective Data directory>\n"
            "Writes a JSON-lines root inventory to stdout.\n"
            "Exit: 0 supported inventory complete, 2 incomplete, 3 cancelled, 1 fatal error.\n";
        return 0;
    }
    if (argc != 4 || (std::wstring_view(argv[1]) != L"resolve-pg" &&
        std::wstring_view(argv[1]) != L"inspect-pg") ||
        std::wstring_view(argv[2]) != L"--data") {
        std::cerr << "Usage: native-cooker <resolve-pg|inspect-pg> --data <effective Data directory>\n";
        return 1;
    }
    try {
        cooker::LooseAssetProvider provider{std::filesystem::path(argv[3])};
        return cooker::resolve_pg_roots(provider, std::cout,
            std::wstring_view(argv[1]) == L"inspect-pg");
    } catch (const std::exception& e) {
        std::cerr << "Native Cooker: " << e.what() << '\n';
        return 1;
    }
}
