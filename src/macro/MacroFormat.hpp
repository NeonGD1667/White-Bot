#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <cstdint>

using namespace geode::prelude;

struct WBRInput {
    uint32_t frame = 0;
    uint8_t  button = 1;
    uint8_t  player2 = 0;
    uint8_t  down = 1;
    uint8_t  reserved = 0;
};

struct MacroData {
    float framerate = 240.f;
    std::string description;
    std::vector<WBRInput> inputs;
    std::vector<uint8_t> raw;
};

class MacroFormat {
public:
    virtual ~MacroFormat() = default;

    virtual std::string_view id() const = 0;
    virtual std::string_view name() const = 0;
    virtual std::string_view extension() const = 0;
    virtual std::vector<std::string> aliases() const { return {}; }

    virtual bool canLoad(std::string_view path) const = 0;
    virtual Result<MacroData> load(std::string_view path) = 0;
    virtual Result<> save(const MacroData& data, std::string_view path) = 0;
};

class MacroFormatRegistry {
public:
    static MacroFormatRegistry& get() {
        static MacroFormatRegistry instance;
        return instance;
    }

    void registerFormat(std::unique_ptr<MacroFormat> format);

    template <typename T, typename... Args>
    T* emplace(Args&&... args) {
        auto ptr = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = ptr.get();
        registerFormat(std::move(ptr));
        return raw;
    }

    MacroFormat* findByExtension(std::string_view ext);
    MacroFormat* findById(std::string_view id);
    MacroFormat* detect(std::string_view path);

    const std::vector<MacroFormat*>& all() const { return m_ordered; }

private:
    std::unordered_map<std::string, std::unique_ptr<MacroFormat>> m_formats;
    std::vector<MacroFormat*> m_ordered;
};

#define REGISTER_MACRO_FORMAT(ClassName) \
    $execute { \
        MacroFormatRegistry::get().emplace<ClassName>(); \
    }
