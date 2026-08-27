#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <utility>

namespace nexus::core::di {

/// Thrown by ServiceContainer::resolve() when no registration (in this
/// container or any of its ancestors) exists for the requested type.
class ServiceNotRegisteredError final : public std::runtime_error {
public:
    explicit ServiceNotRegisteredError(std::type_index type)
        : std::runtime_error(std::string("No service registered for type: ") + type.name()) {}
};

/// Lightweight, thread-safe dependency injection container.
///
/// Lifetimes:
///   - Singleton: one instance per container in which it was registered,
///     shared by every scope descending from that container.
///   - Scoped:    one instance per *resolving* container (i.e. per scope
///     created via createScope()), even though the registration itself may
///     live on an ancestor.
///   - Transient: a new instance is constructed on every resolve() call.
///
/// Not copyable. A container's child scopes are independent objects owned
/// by the caller (createScope() returns a std::unique_ptr); destroying a
/// scope has no effect on its parent.
class ServiceContainer final {
public:
    enum class Lifetime { Singleton, Scoped, Transient };

    ServiceContainer() = default;
    ~ServiceContainer() = default;

    ServiceContainer(const ServiceContainer&) = delete;
    ServiceContainer& operator=(const ServiceContainer&) = delete;
    ServiceContainer(ServiceContainer&&) = delete;
    ServiceContainer& operator=(ServiceContainer&&) = delete;

    /// Registers a pre-built instance as a Singleton for Interface.
    template <typename Interface>
    void registerSingleton(std::shared_ptr<Interface> instance) {
        auto captured = std::move(instance);
        registerErased(std::type_index(typeid(Interface)), Lifetime::Singleton,
                       [captured]() -> std::shared_ptr<void> {
                           return std::static_pointer_cast<void>(captured);
                       });
    }

    /// Registers a factory function for Interface with the given lifetime.
    /// FactoryFn must be callable as `std::shared_ptr<Interface>()`.
    template <typename Interface, typename FactoryFn>
    void registerFactory(FactoryFn factory, Lifetime lifetime = Lifetime::Transient) {
        registerErased(std::type_index(typeid(Interface)), lifetime,
                       [factory = std::move(factory)]() -> std::shared_ptr<void> {
                           return std::static_pointer_cast<void>(factory());
                       });
    }

    /// Resolves an instance of Interface.
    /// @throws ServiceNotRegisteredError if nothing satisfies Interface
    ///         anywhere in this container's ancestry.
    template <typename Interface>
    [[nodiscard]] std::shared_ptr<Interface> resolve() {
        auto erased = resolveErased(std::type_index(typeid(Interface)));
        return std::static_pointer_cast<Interface>(erased);
    }

    /// True if Interface can be resolved (locally or via an ancestor).
    template <typename Interface>
    [[nodiscard]] bool isRegistered() const {
        return isRegisteredErased(std::type_index(typeid(Interface)));
    }

    /// Creates a child scope. The returned container delegates unresolved
    /// lookups to `this`, but maintains its own cache for Scoped services.
    /// The parent must outlive any scope created from it.
    [[nodiscard]] std::unique_ptr<ServiceContainer> createScope();

private:
    struct ServiceEntry {
        Lifetime lifetime;
        std::function<std::shared_ptr<void>()> factory;
        std::shared_ptr<void> singleton; // populated lazily for Singleton
    };

    void registerErased(std::type_index type, Lifetime lifetime,
                         std::function<std::shared_ptr<void>()> factory);
    std::shared_ptr<void> resolveErased(std::type_index type);
    bool isRegisteredErased(std::type_index type) const;

    std::unordered_map<std::type_index, ServiceEntry> services_;
    std::unordered_map<std::type_index, std::shared_ptr<void>> scopeCache_;
    ServiceContainer* parent_ = nullptr;
    mutable std::mutex mutex_;
};

} // namespace nexus::core::di
