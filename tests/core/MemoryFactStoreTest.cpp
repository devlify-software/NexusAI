#include "nexus/core/reminders/MemoryFactStore.hpp"

#include <gtest/gtest.h>

using nexus::core::reminders::MemoryFactStore;

namespace {

class MemoryFactStoreTest : public ::testing::Test {
protected:
    MemoryFactStore store;
};

TEST_F(MemoryFactStoreTest, RememberThenRecallReturnsValue) {
    store.remember("favorite_editor", "Vim");
    auto value = store.recall("favorite_editor");

    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, "Vim");
}

TEST_F(MemoryFactStoreTest, RecallUnknownKeyReturnsNullopt) {
    EXPECT_FALSE(store.recall("nope").has_value());
}

TEST_F(MemoryFactStoreTest, RememberSameKeyOverwritesValue) {
    store.remember("theme", "Dark");
    store.remember("theme", "Light");

    EXPECT_EQ(store.recall("theme"), "Light");
    EXPECT_EQ(store.listAll().size(), 1u);
}

TEST_F(MemoryFactStoreTest, ForgetRemovesFact) {
    store.remember("temp", "value");
    store.forget("temp");

    EXPECT_FALSE(store.recall("temp").has_value());
}

TEST_F(MemoryFactStoreTest, ForgetAllClearsEverything) {
    store.remember("a", "1");
    store.remember("b", "2");
    store.forgetAll();

    EXPECT_TRUE(store.listAll().empty());
}

} // namespace
