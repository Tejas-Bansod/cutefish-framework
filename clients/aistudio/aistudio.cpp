// SPDX-FileCopyrightText: 2026 Cutefish OS Contributors
// SPDX-License-Identifier: BSD-3-Clause

#include "cutefish/aistudio/aistudio.h"

#include "base/json.h"

using namespace cutefish::base::dbus;
namespace json = cutefish::base::json;

namespace cutefish::aistudio {

static constexpr const char* kService = "org.cutefish.AIStudio";
static constexpr const char* kPath = "/org/cutefish/AIStudio";

AIStudioClient::AIStudioClient(Connection* bus)
    : m_daemon(bus, kService, kPath, kService)
{
    m_propertiesMatch = m_daemon.onPropertiesChanged(
        [this](const VariantMap& changed, const std::vector<std::string>&) {
            updateProperties(changed);
        });

    if (bus) {
        m_nameWatch = bus->watchName(kService, [this](const std::string& owner) {
            const bool available = !owner.empty();
            if (available != m_serviceAvailable) {
                m_serviceAvailable = available;
                serviceAvailableChanged.emit();
            }
            if (available) {
                refresh();
            }
        });
    }

    refresh();
}

AIStudioClient::~AIStudioClient() = default;

void AIStudioClient::refresh()
{
    loadProperties();
    loadModelsList();
}

void AIStudioClient::loadProperties()
{
    m_propsCall = m_daemon.getAllAsync([this](const Reply& reply) {
        if (const auto props = reply.value<VariantMap>())
            updateProperties(*props);
        if (!m_ready) {
            m_ready = true;
            readyChanged.emit();
        }
    });
}

void AIStudioClient::loadModelsList()
{
    m_modelsCall = m_daemon.callAsync("ListModels", [this](const Reply& reply) {
        if (reply.isError())
            return;
        auto raw = reply.value<std::string>();
        if (!raw)
            return;
        auto parsed = json::Value::parse(*raw);
        if (!parsed || !parsed->isArray())
            return;

        std::vector<RemoteModelInfo> next;
        for (const auto& item : parsed->toArray()) {
            if (!item.isObject())
                continue;
            RemoteModelInfo info;
            info.id = item["id"].toString();
            info.path = item["path"].toString();
            info.sizeBytes = item["sizeBytes"].toInt(0);
            info.loaded = item["loaded"].toBool(false);
            next.push_back(std::move(info));
        }

        if (next != m_models) {
            m_models = std::move(next);
            modelsChanged.emit();
        }
    });
}

void AIStudioClient::loadModel(const std::string& idOrPath, std::function<void(bool ok, const std::string& error)> done)
{
    m_actionCall = m_daemon.callAsync(
        "LoadModel",
        [this, done = std::move(done)](const Reply& reply) {
            bool ok = false;
            std::string err;
            if (reply.isError()) {
                err = reply.error().message;
            } else {
                reply.read(ok, err);
            }
            if (ok)
                refresh();
            if (done)
                done(ok, err);
        },
        idOrPath);
}

void AIStudioClient::unloadModel(std::function<void(bool ok)> done)
{
    m_actionCall = m_daemon.callAsync("UnloadModel", [this, done = std::move(done)](const Reply& reply) {
        bool ok = !reply.isError() && reply.value<bool>().value_or(false);
        if (ok)
            refresh();
        if (done)
            done(ok);
    });
}

void AIStudioClient::updateProperties(const VariantMap& properties)
{
    if (const auto it = properties.find("ActiveModel"); it != properties.end()) {
        const std::string val = it->second.value<std::string>();
        if (val != m_activeModel) {
            m_activeModel = val;
            activeModelChanged.emit();
        }
    }

    if (const auto it = properties.find("IsLoaded"); it != properties.end()) {
        const bool val = it->second.value<bool>();
        if (val != m_isLoaded) {
            m_isLoaded = val;
            loadedChanged.emit();
        }
    }

    if (const auto it = properties.find("Backend"); it != properties.end()) {
        const std::string val = it->second.value<std::string>();
        if (val != m_backend) {
            m_backend = val;
            backendChanged.emit();
        }
    }
}

} // namespace cutefish::aistudio
