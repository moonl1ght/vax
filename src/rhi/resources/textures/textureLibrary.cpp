#include "textureLibrary.h"

using namespace vax::rhi;

std::optional<TextureLibrary::TextureHandle> TextureLibrary::addTexture(std::unique_ptr<Texture> texture) noexcept {
    auto [iter, success] = _textures.try_emplace(texture->id(), std::move(texture));
    if (!success) {
        _logger.error("Failed to add into library texture with id: ", texture->id());
        return std::nullopt;
    }
    return TextureHandle{
        .id = iter->first,
        .texture = iter->second.get(),
    };
}

void TextureLibrary::removeTexture(const std::string& id) noexcept { _textures.erase(id); }

TextureLibrary::Stats TextureLibrary::getStats() const noexcept {
    Stats stats;
    stats.textures = _textures.size();
    for (const auto& texture : _textures) {
        Stats::TextureInfo textureInfo{
            .id = texture.first,
            .name = texture.second->name(),
            .format = texture.second->getFormat(),
            .size = texture.second->size(),
            .sizeInBytes = texture.second->getSizeInBytes(),
        };
        stats.textureInfos.push_back(textureInfo);
    }
    return stats;
}

void TextureLibrary::cleanup() noexcept { _textures.clear(); }