#pragma once

#include <cassert>
#include <cstdint>
#include <tuple>
#include <vector>

#include "componentPool.h"
#include "entity.h"
#include "logger.h"

namespace vax::ecs {

class World final {
  public:
    template <typename... ComponentTypes> struct Include {};
    template <typename... ComponentTypes> struct Exclude {};

    World() = default;
    ~World() = default;

    World(const World& other) = delete;
    World& operator=(const World& other) = delete;
    World(World&& other) noexcept = delete;
    World& operator=(World&& other) noexcept = delete;

    Entity createEntity();

    bool isEntityAlive(Entity entity) const;

    template <typename ComponentType, typename... Args> ComponentType* addComponentFor(Entity entity, Args&&... args) {
        if (!isEntityAlive(entity) || hasComponent<ComponentType>(entity)) [[unlikely]] {
            return nullptr;
        }
        auto* component = &_findComponentPool<ComponentType>().emplace(entity.index, std::forward<Args>(args)...);
        if constexpr (std::is_same_v<ComponentType, DrawableModelComponent>) {
            if (component->model < _drawableModelsInstanceCounts.size()) {
                ++_drawableModelsInstanceCounts[component->model];
            }
        }
        return component;
    }

    template <typename ComponentType> void removeComponentFor(Entity entity) {
        if (!isEntityAlive(entity) || !hasComponent<ComponentType>(entity)) {
            return;
        }
        auto& pool = _findComponentPool<ComponentType>();
        if constexpr (std::is_same_v<ComponentType, DrawableModelComponent>) {
            auto component = pool.get(entity.index);
            if (component->model < _drawableModelsInstanceCounts.size()) {
                --_drawableModelsInstanceCounts[component->model];
            }
        }
        pool.remove(entity.index);
    }

    template <typename ComponentType> bool hasComponent(Entity entity) const {
        const auto& pool = _findComponentPool<ComponentType>();
        return isEntityAlive(entity) && pool.contains(entity.index);
    }

    template <typename ComponentType> ComponentType* getComponentFor(Entity entity) {
        if (!isEntityAlive(entity)) {
            return nullptr;
        }
        auto& pool = _findComponentPool<ComponentType>();
        return pool.get(entity.index);
    }

    template <typename ComponentType> const ComponentType* getComponentFor(Entity entity) const {
        if (!isEntityAlive(entity)) {
            return nullptr;
        }
        const auto& pool = _findComponentPool<ComponentType>();
        return pool.get(entity.index);
    }

    template <typename... ComponentTypes, typename Function>
    void eachComponentEntity(this auto&& self, Function&& function) {
        self.eachComponentEntity(Include<ComponentTypes...>{}, Exclude<>{}, std::forward<Function>(function));
    }

    template <typename... ComponentTypes, typename... ExcludedTypes, typename Function>
    void
    eachComponentEntity(this auto&& self, Include<ComponentTypes...>, Exclude<ExcludedTypes...>, Function&& function) {
        static_assert(sizeof...(ComponentTypes) > 0, "eachCoreComponent requires at least one component type");
        auto pools = std::make_tuple(&self.template _findComponentPool<ComponentTypes>()...);
        auto excludedPools = std::make_tuple(&self.template _findComponentPool<ExcludedTypes>()...);
        const IComponentPool* smallestPool = std::apply(
            [](auto*... pool) {
                const IComponentPool* smallest = nullptr;
                ((smallest = (smallest == nullptr || pool->size() < smallest->size())
                                 ? static_cast<const IComponentPool*>(pool)
                                 : smallest),
                 ...);
                return smallest;
            },
            pools
        );
        for (uint32_t index : smallestPool->entities()) {
            bool hasAllComponents =
                std::apply([index](auto*... pool) { return (pool->contains(index) && ...); }, pools);
            if (!hasAllComponents) {
                continue;
            }
            bool hasExcludedComponent =
                std::apply([&](auto*... pool) { return (pool->contains(index) || ...); }, excludedPools);
            if (hasExcludedComponent) {
                continue;
            }
            Entity entity{.index = index, .generation = self._generations[index]};
            std::apply([&](auto*... pool) { function(entity, *pool->get(index)...); }, pools);
        }
    }

    void updateDrawableModelsSize(size_t size) noexcept { _drawableModelsInstanceCounts.resize(size); }

    size_t getDrawableModelsSize() const noexcept { return _drawableModelsInstanceCounts.size(); }

    std::span<const uint32_t> getDrawableModelsInstanceCounts() const noexcept { return _drawableModelsInstanceCounts; }

  private:
    dev::Logger _logger = dev::Logger("ECS_World");

    std::vector<uint32_t> _generations;
    std::vector<uint32_t> _freeIndices;

    CoreComponentPools _pools;
    std::vector<uint32_t> _drawableModelsInstanceCounts;

    template <typename ComponentType> ComponentPool<ComponentType>& _findComponentPool() {
        return std::get<ComponentPool<ComponentType>>(_pools);
    }

    template <typename ComponentType> const ComponentPool<ComponentType>& _findComponentPool() const {
        return std::get<ComponentPool<ComponentType>>(_pools);
    }
};

} // namespace vax::ecs
