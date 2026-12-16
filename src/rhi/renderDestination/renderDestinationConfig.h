#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

#include "jsonOptional.h"

namespace vax::rhi {

struct RenderDestinationConfig {
    struct Attachment final {
        std::string name;
        std::optional<std::string> colorBlendStateName;
    };

    std::optional<Attachment> swapchainAttachment;
    std::vector<Attachment> attachments;
    std::optional<Attachment> depthAttachment;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::RenderDestinationConfig::Attachment, name, colorBlendStateName
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::RenderDestinationConfig, swapchainAttachment, attachments, depthAttachment
)

} // namespace vax::rhi