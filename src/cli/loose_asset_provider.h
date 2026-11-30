#pragma once

#include <NativeCooker/AssetProvider.h>
#include <filesystem>

namespace cooker {
class LooseAssetProvider final : public IAssetProvider {
public:
    explicit LooseAssetProvider(const std::filesystem::path& data_directory);
    ProfileSnapshot profile() const override;
    OpenedAsset open(std::string_view canonical_path) override;
    bool profile_is_current() const override;
private:
    std::filesystem::path root;
};
}
