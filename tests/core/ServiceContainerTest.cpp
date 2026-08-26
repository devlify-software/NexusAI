#include "nexus/core/di/ServiceContainer.hpp"

#include <gtest/gtest.h>

using nexus::core::di::ServiceContainer;
using nexus::core::di::ServiceNotRegisteredError;

namespace {

struct IGreeter {
    virtual ~IGreeter() = default;
    virtual std::string greet() const = 0;
};

struct EnglishGreeter final : IGreeter {
    std::string greet() const override { return "Hello"; }
};

int g_constructionCount = 0;

struct CountingService final : IGreeter {
    CountingService() { ++g_constructionCount; }
    std::string greet() const override { return "Counting"; }
};

class ServiceContainerTest : public ::testing::Test {
protected:
    void SetUp() override { g_constructionCount = 0; }
};

TEST_F(ServiceContainerTest, ResolvesRegisteredSingletonInstance) {
    ServiceContainer container;
    container.registerSingleton<IGreeter>(std::make_shared<EnglishGreeter>());

    auto greeter = container.resolve<IGreeter>();
    ASSERT_NE(greeter, nullptr);
    EXPECT_EQ(greeter->greet(), "Hello");
}

TEST_F(ServiceContainerTest, SingletonFactoryIsInvokedOnlyOnce) {
    ServiceContainer container;
    container.registerFactory<IGreeter>(
        []() -> std::shared_ptr<IGreeter> { return std::make_shared<CountingService>(); },
        ServiceContainer::Lifetime::Singleton);

    auto first = container.resolve<IGreeter>();
    auto second = container.resolve<IGreeter>();

    EXPECT_EQ(first, second);
    EXPECT_EQ(g_constructionCount, 1);
}

TEST_F(ServiceContainerTest, TransientFactoryIsInvokedEveryTime) {
    ServiceContainer container;
    container.registerFactory<IGreeter>(
        []() -> std::shared_ptr<IGreeter> { return std::make_shared<CountingService>(); },
        ServiceContainer::Lifetime::Transient);

    auto first = container.resolve<IGreeter>();
    auto second = container.resolve<IGreeter>();

    EXPECT_NE(first, second);
    EXPECT_EQ(g_constructionCount, 2);
}

TEST_F(ServiceContainerTest, UnregisteredTypeThrows) {
    ServiceContainer container;
    EXPECT_THROW((void)container.resolve<IGreeter>(), ServiceNotRegisteredError);
}

TEST_F(ServiceContainerTest, IsRegisteredReflectsState) {
    ServiceContainer container;
    EXPECT_FALSE(container.isRegistered<IGreeter>());

    container.registerSingleton<IGreeter>(std::make_shared<EnglishGreeter>());
    EXPECT_TRUE(container.isRegistered<IGreeter>());
}

TEST_F(ServiceContainerTest, ScopeInheritsParentRegistrations) {
    ServiceContainer parent;
    parent.registerSingleton<IGreeter>(std::make_shared<EnglishGreeter>());

    auto scope = parent.createScope();
    auto greeter = scope->resolve<IGreeter>();

    ASSERT_NE(greeter, nullptr);
    EXPECT_EQ(greeter->greet(), "Hello");
}

TEST_F(ServiceContainerTest, ScopedLifetimeCachesPerScopeNotGlobally) {
    ServiceContainer parent;
    parent.registerFactory<IGreeter>(
        []() -> std::shared_ptr<IGreeter> { return std::make_shared<CountingService>(); },
        ServiceContainer::Lifetime::Scoped);

    auto scopeA = parent.createScope();
    auto scopeB = parent.createScope();

    auto a1 = scopeA->resolve<IGreeter>();
    auto a2 = scopeA->resolve<IGreeter>();
    auto b1 = scopeB->resolve<IGreeter>();

    EXPECT_EQ(a1, a2);       // same instance within scope A
    EXPECT_NE(a1, b1);       // different instance in scope B
    EXPECT_EQ(g_constructionCount, 2); // one per scope, not per resolve() call
}

} // namespace
