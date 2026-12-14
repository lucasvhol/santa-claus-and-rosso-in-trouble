#include "hooks/hook_manager.hpp"
#include "hooks/x86_disasm_min.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstring>

namespace scit::hooks {

namespace {

bool EqualsIgnoreCase(const char* a, const char* b) {
    while (*a && *b) {
        if (std::tolower(static_cast<unsigned char>(*a)) !=
            std::tolower(static_cast<unsigned char>(*b))) {
            return false;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

bool WriteProtectedMemory(uintptr_t addr, const void* data, size_t len) {
    DWORD oldProt = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(addr), len, PAGE_EXECUTE_READWRITE, &oldProt)) {
        return false;
    }
    std::memcpy(reinterpret_cast<void*>(addr), data, len);
    DWORD dummy = 0;
    VirtualProtect(reinterpret_cast<void*>(addr), len, oldProt, &dummy);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<const void*>(addr), len);
    return true;
}

} // namespace

HookManager& HookManager::Instance() {
    static HookManager inst;
    return inst;
}

HookManager::~HookManager() {
    ShutdownAll();
}

size_t HookManager::Checkpoint() {
    std::lock_guard<std::mutex> lock(mutex_);
    return hooks_.size();
}

void HookManager::RollbackFrom(size_t checkpoint_index) {
    std::lock_guard<std::mutex> lock(mutex_);
    while (hooks_.size() > checkpoint_index) {
        UninstallRecord(hooks_.back());
        hooks_.pop_back();
    }
}

bool HookManager::InstallDetour(
    const std::string& id,
    const std::string& owner_feature,
    uintptr_t target,
    uintptr_t detour,
    void** out_trampoline) {
    if (!target || !detour || !out_trampoline) return false;

    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& h : hooks_) {
        if (h.id == id && h.active) return false;
    }

    const auto* code = reinterpret_cast<const uint8_t*>(target);
    const size_t stealLen = MeasurePrologueBytes(code, 5);
    if (stealLen < 5 || stealLen > 32) return false;

    // Refuse to relocate direct relative CALL/JMP inside stolen prologue for safety
    if (code[0] == 0xE8 || code[0] == 0xE9 || code[0] == 0xEB) {
        return false;
    }

    void* tramp = VirtualAlloc(nullptr, stealLen + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tramp) return false;

    auto* trampBytes = static_cast<uint8_t*>(tramp);
    std::memcpy(trampBytes, code, stealLen);

    // JMP back to target + stealLen
    trampBytes[stealLen] = 0xE9;
    const intptr_t backRel = static_cast<intptr_t>(target + stealLen) -
                             static_cast<intptr_t>(reinterpret_cast<uintptr_t>(trampBytes + stealLen + 5));
    std::memcpy(trampBytes + stealLen + 1, &backRel, 4);
    FlushInstructionCache(GetCurrentProcess(), tramp, stealLen + 5);

    HookRecord rec;
    rec.id = id;
    rec.owner_feature = owner_feature;
    rec.kind = HookKind::Detour;
    rec.target_address = target;
    rec.detour_address = detour;
    rec.trampoline = tramp;
    rec.saved_bytes.assign(code, code + stealLen);

    std::vector<uint8_t> patch(stealLen, 0x90);
    patch[0] = 0xE9;
    const intptr_t jmpRel = static_cast<intptr_t>(detour) - static_cast<intptr_t>(target + 5);
    std::memcpy(patch.data() + 1, &jmpRel, 4);

    if (!WriteProtectedMemory(target, patch.data(), patch.size())) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }

    rec.active = true;
    *out_trampoline = tramp;
    hooks_.push_back(std::move(rec));
    return true;
}

bool HookManager::InstallIatHook(
    const std::string& id,
    const std::string& owner_feature,
    uintptr_t module_base,
    const std::string& dll_name,
    const std::string& func_name,
    uintptr_t detour,
    uintptr_t* out_original) {
    if (!module_base || !detour || !out_original) return false;

    const auto* base = reinterpret_cast<const uint8_t*>(module_base);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) return false;

    const auto* desc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress);
    for (; desc->Name != 0; ++desc) {
        const char* modName = reinterpret_cast<const char*>(base + desc->Name);
        if (!EqualsIgnoreCase(modName, dll_name.c_str())) continue;

        auto* oft = reinterpret_cast<const IMAGE_THUNK_DATA32*>(
            base + (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        auto* ft = reinterpret_cast<IMAGE_THUNK_DATA32*>(
            const_cast<uint8_t*>(base) + desc->FirstThunk);

        for (; oft->u1.AddressOfData != 0; ++oft, ++ft) {
            if (IMAGE_SNAP_BY_ORDINAL32(oft->u1.Ordinal)) continue;
            const auto* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + oft->u1.AddressOfData);
            if (!EqualsIgnoreCase(ibn->Name, func_name.c_str())) continue;

            std::lock_guard<std::mutex> lock(mutex_);
            const uintptr_t slotAddr = reinterpret_cast<uintptr_t>(&ft->u1.Function);
            const uintptr_t orig = static_cast<uintptr_t>(ft->u1.Function);
            const uint32_t newVal = static_cast<uint32_t>(detour);

            if (!WriteProtectedMemory(slotAddr, &newVal, sizeof(newVal))) {
                return false;
            }

            HookRecord rec;
            rec.id = id;
            rec.owner_feature = owner_feature;
            rec.kind = HookKind::Iat;
            rec.target_address = slotAddr;
            rec.detour_address = detour;
            rec.out_original = out_original;
            rec.original_value = orig;
            rec.active = true;

            *out_original = orig;
            hooks_.push_back(std::move(rec));
            return true;
        }
    }
    return false;
}

bool HookManager::InstallIatOrdinalHook(
    const std::string& id,
    const std::string& owner_feature,
    uintptr_t module_base,
    const std::string& dll_name,
    uint16_t ordinal,
    uintptr_t detour,
    uintptr_t* out_original) {
    if (!module_base || !detour || !out_original) return false;

    const auto* base = reinterpret_cast<const uint8_t*>(module_base);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) return false;

    const auto* desc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress);
    for (; desc->Name != 0; ++desc) {
        const char* modName = reinterpret_cast<const char*>(base + desc->Name);
        if (!EqualsIgnoreCase(modName, dll_name.c_str())) continue;

        auto* oft = reinterpret_cast<const IMAGE_THUNK_DATA32*>(
            base + (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        auto* ft = reinterpret_cast<IMAGE_THUNK_DATA32*>(
            const_cast<uint8_t*>(base) + desc->FirstThunk);

        for (; oft->u1.AddressOfData != 0; ++oft, ++ft) {
            if (!IMAGE_SNAP_BY_ORDINAL32(oft->u1.Ordinal)) continue;
            if (IMAGE_ORDINAL32(oft->u1.Ordinal) != ordinal) continue;

            std::lock_guard<std::mutex> lock(mutex_);
            const uintptr_t slotAddr = reinterpret_cast<uintptr_t>(&ft->u1.Function);
            const uintptr_t orig = static_cast<uintptr_t>(ft->u1.Function);
            const uint32_t newVal = static_cast<uint32_t>(detour);

            if (!WriteProtectedMemory(slotAddr, &newVal, sizeof(newVal))) {
                return false;
            }

            HookRecord rec;
            rec.id = id;
            rec.owner_feature = owner_feature;
            rec.kind = HookKind::Iat;
            rec.target_address = slotAddr;
            rec.detour_address = detour;
            rec.out_original = out_original;
            rec.original_value = orig;
            rec.active = true;

            *out_original = orig;
            hooks_.push_back(std::move(rec));
            return true;
        }
    }
    return false;
}

bool HookManager::InstallVtableHook(
    const std::string& id,
    const std::string& owner_feature,
    void** vtable,
    size_t index,
    uintptr_t detour,
    uintptr_t* out_original) {
    if (!vtable || !detour || !out_original) return false;

    std::lock_guard<std::mutex> lock(mutex_);
    const uintptr_t slotAddr = reinterpret_cast<uintptr_t>(&vtable[index]);
    const uintptr_t orig = reinterpret_cast<uintptr_t>(vtable[index]);
    const uint32_t newVal = static_cast<uint32_t>(detour);

    if (!WriteProtectedMemory(slotAddr, &newVal, sizeof(newVal))) {
        return false;
    }

    HookRecord rec;
    rec.id = id;
    rec.owner_feature = owner_feature;
    rec.kind = HookKind::Vtable;
    rec.target_address = slotAddr;
    rec.detour_address = detour;
    rec.out_original = out_original;
    rec.original_value = orig;
    rec.active = true;

    *out_original = orig;
    hooks_.push_back(std::move(rec));
    return true;
}

bool HookManager::UninstallRecord(HookRecord& rec) {
    if (!rec.active) return true;
    bool ok = true;
    if (rec.kind == HookKind::Detour) {
        ok = WriteProtectedMemory(rec.target_address, rec.saved_bytes.data(), rec.saved_bytes.size());
        if (rec.trampoline) {
            VirtualFree(rec.trampoline, 0, MEM_RELEASE);
            rec.trampoline = nullptr;
        }
    } else {
        const uint32_t origVal = static_cast<uint32_t>(rec.original_value);
        ok = WriteProtectedMemory(rec.target_address, &origVal, sizeof(origVal));
    }
    rec.active = false;
    return ok;
}

bool HookManager::RemoveHook(const std::string& id) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = hooks_.begin(); it != hooks_.end(); ++it) {
        if (it->id == id) {
            bool ok = UninstallRecord(*it);
            hooks_.erase(it);
            return ok;
        }
    }
    return false;
}

void HookManager::ShutdownAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = hooks_.rbegin(); it != hooks_.rend(); ++it) {
        UninstallRecord(*it);
    }
    hooks_.clear();
}

std::vector<HookRecord> HookManager::GetSnapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return hooks_;
}

} // namespace scit::hooks
