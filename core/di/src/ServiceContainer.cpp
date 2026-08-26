#include "nexus/core/di/ServiceContainer.hpp"

namespace nexus::core::di {

void ServiceContainer::registerErased(std::type_index type, Lifetime lifetime,
                                       std::function<std::shared_ptr<void>()> factory) {
    std::scoped_lock lock(mutex_);
    services_[type] = ServiceEntry{lifetime, std::move(factory), nullptr};
}

std::shared_ptr<void> ServiceContainer::resolveErased(std::type_index type) {
    // Walk this container's ancestry to find the registration. Singleton
    // instances are cached on the container that owns the registration;
    // Scoped instances are always cached on `this` (the resolving scope),
    // regardless of which ancestor holds the registration.
    //
    // Factories are always invoked *outside* any lock, so a factory that
    // itself calls resolve() on this same container (constructor
    // injection of a sibling service) cannot self-deadlock.
    for (ServiceContainer* container = this; container != nullptr; container = container->parent_) {
        Lifetime lifetime{};
        std::function<std::shared_ptr<void>()> factoryCopy;
        std::shared_ptr<void> cachedSingleton;
        bool found = false;

        {
            std::scoped_lock lock(container->mutex_);
            auto it = container->services_.find(type);
            if (it == container->services_.end()) {
                continue;
            }
            found = true;
            lifetime = it->second.lifetime;
            factoryCopy = it->second.factory;
            cachedSingleton = it->second.singleton;
        }

        if (!found) {
            continue;
        }

        if (lifetime == Lifetime::Transient) {
            return factoryCopy();
        }

        if (lifetime == Lifetime::Singleton) {
            if (cachedSingleton) {
                return cachedSingleton;
            }
            auto instance = factoryCopy();
            std::scoped_lock lock(container->mutex_);
            auto it = container->services_.find(type);
            if (it != container->services_.end()) {
                if (!it->second.singleton) {
                    it->second.singleton = instance;
                }
                return it->second.singleton;
            }
            return instance;
        }

        // Lifetime::Scoped — cache lives on `this`, never on an ancestor.
        {
            std::scoped_lock lock(mutex_);
            auto cacheIt = scopeCache_.find(type);
            if (cacheIt != scopeCache_.end()) {
                return cacheIt->second;
            }
        }
        auto instance = factoryCopy();
        {
            std::scoped_lock lock(mutex_);
            auto [insertedIt, inserted] = scopeCache_.try_emplace(type, instance);
            (void)inserted;
            return insertedIt->second;
        }
    }

    throw ServiceNotRegisteredError(type);
}

bool ServiceContainer::isRegisteredErased(std::type_index type) const {
    for (const ServiceContainer* container = this; container != nullptr; container = container->parent_) {
        std::scoped_lock lock(container->mutex_);
        if (container->services_.contains(type)) {
            return true;
        }
    }
    return false;
}

std::unique_ptr<ServiceContainer> ServiceContainer::createScope() {
    auto scope = std::make_unique<ServiceContainer>();
    scope->parent_ = this;
    return scope;
}

} // namespace nexus::core::di
