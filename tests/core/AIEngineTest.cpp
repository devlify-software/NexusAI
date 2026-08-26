#include <gtest/gtest.h>
#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/ai/MockAIProvider.hpp"

#include <future>

TEST(AIEngineTest, RegisterAndRetrieveActiveProvider) {
    nexus::core::ai::AIEngine engine;
    
    auto providers = engine.registeredProviders();
    ASSERT_GE(providers.size(), 6u);

    engine.setActiveProvider("GoogleGemini");
    auto activeGemini = engine.activeProvider();
    ASSERT_NE(activeGemini, nullptr);
    EXPECT_EQ(activeGemini->providerName(), "GoogleGemini");

    engine.setActiveProvider("DeepSeek");
    auto activeDeepSeek = engine.activeProvider();
    ASSERT_NE(activeDeepSeek, nullptr);
    EXPECT_EQ(activeDeepSeek->providerName(), "DeepSeek");

    engine.setActiveProvider("Groq");
    auto activeGroq = engine.activeProvider();
    ASSERT_NE(activeGroq, nullptr);
    EXPECT_EQ(activeGroq->providerName(), "Groq");
}

TEST(AIEngineTest, SynchronousGenerationReturnsResponse) {
    nexus::core::ai::AIEngine engine;
    engine.setActiveProvider("MockAI");
    
    nexus::core::ai::CompletionRequest req;
    req.prompt = "Write a C++ program";
    req.model = "nexus-mock-v1";

    auto resp = engine.generate(req);
    EXPECT_TRUE(resp.success);
    EXPECT_EQ(resp.modelUsed, "nexus-mock-v1");
    EXPECT_FALSE(resp.content.empty());
}

TEST(AIEngineTest, AsynchronousStreamingGeneration) {
    nexus::core::ai::AIEngine engine;
    engine.setActiveProvider("MockAI");
    
    nexus::core::ai::CompletionRequest req;
    req.prompt = "Stream this text";

    std::promise<std::string> promise;
    auto future = promise.get_future();

    std::string accumulated;
    engine.generateAsync(req, [&](const std::string& chunk, bool isFinished) {
        accumulated += chunk;
        if (isFinished) {
            promise.set_value(accumulated);
        }
    });

    auto status = future.wait_for(std::chrono::seconds(2));
    ASSERT_EQ(status, std::future_status::ready);
    EXPECT_FALSE(future.get().empty());
}
