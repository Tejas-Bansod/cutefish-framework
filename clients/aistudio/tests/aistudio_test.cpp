// SPDX-FileCopyrightText: 2026 Cutefish OS Contributors
// SPDX-License-Identifier: BSD-3-Clause

#include <gtest/gtest.h>

#include "base/dbus.h"
#include "base/event_loop.h"
#include "base/json.h"
#include "cutefish/aistudio/aistudio.h"

using namespace cutefish::base;
namespace json = cutefish::base::json;

TEST(AIStudioClientTest, ReadsServicePropertiesAndModels)
{
    EventLoop loop;
    auto* bus = dbus::Connection::session(&loop);
    if (!bus)
        GTEST_SKIP() << "Session D-Bus unavailable in this environment";

    dbus::Object mockService(bus, "/org/cutefish/AIStudio", "org.cutefish.AIStudio");
    std::string activeModel = "qwen2.5-3b-q4";
    bool isLoaded = true;

    mockService.addMethod("ListModels", [&]() -> std::string {
        return json::Value::Array{
            json::Value::object({
                {"id", "qwen2.5-3b-q4"},
                {"path", "/models/qwen2.5-3b-q4.gguf"},
                {"sizeBytes", int64_t(1024)},
                {"loaded", true},
            }),
        }
            .serialize(true);
    });
    mockService.addMethod("LoadModel", [&](const std::string& id) -> std::tuple<bool, std::string> {
        activeModel = id;
        isLoaded = true;
        mockService.emitPropertiesChanged({"ActiveModel", "IsLoaded"});
        return {true, ""};
    });
    mockService.addMethod("UnloadModel", [&]() -> bool {
        activeModel.clear();
        isLoaded = false;
        mockService.emitPropertiesChanged({"ActiveModel", "IsLoaded"});
        return true;
    });
    mockService.addProperty("ActiveModel", [&]() { return activeModel; });
    mockService.addProperty("IsLoaded", [&]() { return isLoaded; });
    mockService.addProperty("Backend", []() { return std::string("mock"); });

    ASSERT_TRUE(mockService.publish());
    ASSERT_TRUE(bus->requestName("org.cutefish.AIStudio"));

    cutefish::aistudio::AIStudioClient client(bus);
    client.readyChanged.connect([&]() { loop.quit(); });
    loop.run();

    EXPECT_TRUE(client.isReady());
    EXPECT_EQ(client.backend(), "mock");
    EXPECT_TRUE(client.isLoaded());
    EXPECT_EQ(client.activeModel(), "qwen2.5-3b-q4");

    bus->releaseName("org.cutefish.AIStudio");
}
