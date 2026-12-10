#pragma once

#include "passNode.h"
#include <memory>

namespace vax::gfx {

class RenderPassGraph final {
  public:
    RenderPassGraph(std::unique_ptr<PassNode> rootNode)
        : _rootNode(std::move(rootNode)) {};

    RenderPassGraph(const RenderPassGraph&) = delete;
    RenderPassGraph(RenderPassGraph&&) = default;
    RenderPassGraph& operator=(const RenderPassGraph&) = delete;
    RenderPassGraph& operator=(RenderPassGraph&&) = default;

    ~RenderPassGraph() = default;

    void run(const PassNode::RunPassContext& context);

    PassNode* findNode(const std::string& name) const;

    void setNodeEnabled(const std::string& name, bool enabled);

  private:
    std::unique_ptr<PassNode> _rootNode;
};

} // namespace vax::gfx