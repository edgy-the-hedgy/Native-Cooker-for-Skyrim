#include "pg_resolver.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>

int wmain(int argc, wchar_t** argv)
{
    if (argc == 2 && std::wstring_view(argv[1]) == L"--help") {
        std::cout << "Native Cooker 0.1.0\n"
            "Usage: native-cooker resolve-pg --data <effective Data directory>\n"
            "Writes a JSON-lines root inventory to stdout.\n"
            "Exit: 0 supported inventory complete, 2 incomplete, 1 fatal error.\n";
        return 0;
    }
    if (argc != 4 || std::wstring_view(argv[1]) != L"resolve-pg" ||
        std::wstring_view(argv[2]) != L"--data") {
        std::cerr << "Usage: native-cooker resolve-pg --data <effective Data directory>\n";
        return 1;
    }
    try {
        return cooker::resolve_pg_roots(std::filesystem::path(argv[3]), std::cout);
    } catch (const std::exception& e) {
        std::cerr << "Native Cooker: " << e.what() << '\n';
        return 1;
    }
}
