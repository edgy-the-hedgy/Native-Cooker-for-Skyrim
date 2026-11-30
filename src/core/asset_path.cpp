#include <NativeCooker/AssetProvider.h>
#include <Windows.h>
#include <algorithm>
#include <filesystem>
#include <limits>
#include <stdexcept>

namespace cooker {
namespace {
namespace fs = std::filesystem;
std::string utf8(const fs::path& path)
{
    const auto value = path.generic_u8string();
    return {reinterpret_cast<const char*>(value.data()), value.size()};
}

fs::path from_utf8(std::string_view value)
{
    return fs::path(std::u8string(
        reinterpret_cast<const char8_t*>(value.data()), value.size()));
}


}
std::string normalize_asset_path(std::string value)
{
    std::replace(value.begin(), value.end(), '\\', '/');
    if (value.empty() || value.front() == '/' || value.back() == '/')
        throw std::runtime_error("invalid relative asset path");
    if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
            static_cast<int>(value.size()), nullptr, 0))
        throw std::runtime_error("invalid asset path encoding");
    auto wide = from_utf8(value).wstring();
    if (wide.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::runtime_error("asset path too long");
    const auto count = static_cast<int>(wide.size());
    const int required = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE,
        wide.data(), count, nullptr, 0, nullptr, nullptr, 0);
    if (required <= 0)
        throw std::runtime_error("cannot normalize asset path");
    std::wstring folded(static_cast<std::size_t>(required), L'\0');
    if (LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, wide.data(), count,
        folded.data(), required, nullptr, nullptr, 0) != required)
        throw std::runtime_error("cannot normalize asset path");

    // Reject traversal, Windows stream syntax, device aliases and trailing
    // spaces/dots, which otherwise can alias distinct logical asset paths.
    std::wstring_view rest(folded);
    while (!rest.empty()) {
        const auto slash = rest.find(L'/');
        const auto part = rest.substr(0, slash);
        if (part.empty() || part == L"." || part == L".." ||
            part.back() == L'.' || part.back() == L' ')
            throw std::runtime_error("invalid asset path component");
        for (const auto ch : part)
            if (ch < 32 || std::wstring_view(L"<>:\"|?*\\").find(ch) != std::wstring_view::npos)
                throw std::runtime_error("invalid asset path character");
        auto stem = part.substr(0, part.find(L'.'));
        while (!stem.empty() && stem.back() == L' ') stem.remove_suffix(1);
        if (stem == L"con" || stem == L"prn" || stem == L"aux" || stem == L"nul" ||
            stem == L"conin$" || stem == L"conout$" ||
            (stem.size() == 4 && (stem.starts_with(L"com") || stem.starts_with(L"lpt")) &&
                std::wstring_view(L"123456789\u00b9\u00b2\u00b3").find(stem[3]) != std::wstring_view::npos))
            throw std::runtime_error("reserved asset path component");
        if (slash == std::wstring_view::npos) break;
        rest.remove_prefix(slash + 1);
    }
    return utf8(fs::path(folded));
}


}
