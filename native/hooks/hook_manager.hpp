#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace scit::hooks {

enum class HookKind {
    Detour,
    Iat,
    Vtable,
};

struct HookRecord {
    std::string id;
    std::string owner_feature;
    HookKind kind = HookKind::Detour;
    uintptr_t target_address = 0;
    uintptr_t detour_address = 0;
    uintptr_t* out_original = nullptr;
    uintptr_t original_value = 0;
    void* trampoline = nullptr;
    std::vector<uint8_t> saved_bytes;
    bool active = false;
};

class HookManager {
public:
    static HookManager& Instance();

    bool InstallDetour(
        const std::string& id,
        const std::string& owner_feature,
        uintptr_t target,
        uintptr_t detour,
        void** out_trampoline);

    bool InstallIatHook(
        const std::string& id,
        const std::string& owner_feature,
        uintptr_t module_base,
        const std::string& dll_name,
        const std::string& func_name,
        uintptr_t detour,
        uintptr_t* out_original);

    bool InstallIatOrdinalHook(
        const std::string& id,
        const std::string& owner_feature,
        uintptr_t module_base,
        const std::string& dll_name,
        uint16_t ordinal,
        uintptr_t detour,
        uintptr_t* out_original);

    bool InstallVtableHook(
        const std::string& id,
        const std::string& owner_feature,
        void** vtable,
        size_t index,
        uintptr_t detour,
        uintptr_t* out_original);

    bool RemoveHook(const std::string& id);
    void RollbackFrom(size_t checkpoint_index);
    size_t Checkpoint();
    void ShutdownAll();

    std::vector<HookRecord> GetSnapshot() const;

private:
    HookManager() = default;
    ~HookManager();

    bool UninstallRecord(HookRecord& rec);

    mutable std::mutex mutex_;
    std::vector<HookRecord> hooks_;
};

} // namespace scit::hooks
