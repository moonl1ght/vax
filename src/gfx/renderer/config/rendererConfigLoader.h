#pragma once

namespace vax::gfx {

class RendererConfigLoader final {
  public:
    explicit RendererConfigLoader() noexcept {};

    ~RendererConfigLoader() = default;

    RendererConfigLoader(const RendererConfigLoader&) = delete;
    RendererConfigLoader(RendererConfigLoader&&) = delete;
    RendererConfigLoader& operator=(const RendererConfigLoader&) = delete;
    RendererConfigLoader& operator=(RendererConfigLoader&&) = delete;

    void loadConfig(const std::string& configPath);
};

} // namespace vax::gfx