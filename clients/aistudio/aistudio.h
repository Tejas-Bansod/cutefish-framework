// SPDX-FileCopyrightText: 2026 Cutefish OS Contributors
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "base/dbus.h"
#include "base/signal.h"

namespace cutefish::aistudio {

struct RemoteModelInfo
{
    std::string id;
    std::string path;
    int64_t sizeBytes = 0;
    bool loaded = false;

    bool operator==(const RemoteModelInfo& other) const = default;
};

// Asynchronous client for org.cutefish.AIStudio on the session D-Bus,
// with streaming chat completion helper against cutefish-aistudiod.
class AIStudioClient
{
public:
    explicit AIStudioClient(base::dbus::Connection* bus = base::dbus::Connection::session());
    ~AIStudioClient();

    AIStudioClient(const AIStudioClient&) = delete;
    AIStudioClient& operator=(const AIStudioClient&) = delete;

    bool isReady() const { return m_ready; }
    bool isServiceAvailable() const { return m_serviceAvailable; }

    const std::vector<RemoteModelInfo>& models() const { return m_models; }
    const std::string& activeModel() const { return m_activeModel; }
    const std::string& backend() const { return m_backend; }
    bool isLoaded() const { return m_isLoaded; }

    void refresh();
    void loadModel(const std::string& idOrPath, std::function<void(bool ok, const std::string& error)> done = {});
    void unloadModel(std::function<void(bool ok)> done = {});

    base::Signal<> readyChanged;
    base::Signal<> serviceAvailableChanged;
    base::Signal<> modelsChanged;
    base::Signal<> activeModelChanged;
    base::Signal<> loadedChanged;
    base::Signal<> backendChanged;

private:
    void loadProperties();
    void loadModelsList();
    void updateProperties(const base::dbus::VariantMap& properties);

    base::dbus::Proxy m_daemon;
    base::dbus::Match m_propertiesMatch;
    base::dbus::NameWatch m_nameWatch;
    base::dbus::PendingCall m_propsCall;
    base::dbus::PendingCall m_modelsCall;
    base::dbus::PendingCall m_actionCall;

    bool m_ready = false;
    bool m_serviceAvailable = false;
    bool m_isLoaded = false;
    std::vector<RemoteModelInfo> m_models;
    std::string m_activeModel;
    std::string m_backend;
};

} // namespace cutefish::aistudio
