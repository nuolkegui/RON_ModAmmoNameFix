// RoN_ModAmmoNameFix v1.1
// Makes modded ammunition rows visible to the game's loadout UI.
// The game's loadout looks up ammo rows in the base AmmoDataTable, so rows
// that only exist in a mod's own AmmoDataTableMODGUN are shown as empty names.
// This mod copies every AmmoTypeData row that is missing from the base table
// into the base table at runtime. No assets are distributed.
//
// Injected rows are owned by the base DataTable's RowMap. UE frees RowMap rows
// when the table is emptied/destroyed, so this mod does not free them itself.

#include <Mod/CppUserModBase.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UFunction.hpp>
#include <Unreal/UObject.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/CoreUObject/UObject/UnrealType.hpp>
#include <Unreal/Core/Containers/Map.hpp>
#include <Unreal/FMemory.hpp>
#include <Helpers/String.hpp>

#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

static std::ofstream g_log;

static void log_line(const std::string& s)
{
    if (!g_log.is_open())
    {
        g_log.open("ModAmmoNameFix.log", std::ios::trunc);
    }
    if (g_log.is_open())
    {
        g_log << s << "\n";
        g_log.flush();
    }
}

static std::string utf8(const std::wstring& s)
{
    return RC::to_string(s);
}

static std::string obj_name(RC::Unreal::UObject* o)
{
    if (!o) return "null";
    try { return utf8(o->GetName()); } catch (...) { return "?"; }
}

static RC::Unreal::UObject* find_base_table(const std::vector<RC::Unreal::UObject*>& tables)
{
    for (auto* t : tables)
    {
        if (!t) continue;
        try { if (obj_name(t) == "AmmoDataTable") return t; } catch (...) {}
    }
    return nullptr;
}

static RC::Unreal::UScriptStruct* get_row_struct(RC::Unreal::UObject* table)
{
    if (!table) return nullptr;
    auto* rsp = table->GetPropertyByNameInChain(L"RowStruct");
    if (!rsp) return nullptr;
    return *reinterpret_cast<RC::Unreal::UScriptStruct**>(reinterpret_cast<unsigned char*>(table) + rsp->GetOffset_Internal());
}

static RC::Unreal::TMap<RC::Unreal::FName, unsigned char*>* get_row_map(RC::Unreal::UObject* table)
{
    if (!table) return nullptr;
    // FScriptMap layout in UE5.3: row data pointer map at offset 0x30 of UDataTable.
    return reinterpret_cast<RC::Unreal::TMap<RC::Unreal::FName, unsigned char*>*>(reinterpret_cast<unsigned char*>(table) + 0x30);
}

static int compute_row_size(RC::Unreal::UScriptStruct* rs)
{
    if (!rs) return 0;
    int max_end = 0;
    for (auto* p : rs->ForEachPropertyInChain())
    {
        if (!p) continue;
        const int end = p->GetOffset_Internal() + p->GetSize();
        if (end > max_end) max_end = end;
    }
    if (max_end <= 0 || max_end > 4096) return 0;
    return (max_end + 15) & ~15;
}

static uint64_t name_key(const RC::Unreal::FName& name)
{
    return (static_cast<uint64_t>(name.GetComparisonIndex().ToUnstableInt()) << 32) |
           static_cast<uint32_t>(name.GetNumber());
}

class ModAmmoNameFixMod : public RC::CppUserModBase
{
  public:
    ModAmmoNameFixMod()
    {
        ModName = STR("RoN_ModAmmoNameFix");
        ModVersion = STR("1.1");
        ModDescription = STR("Copy modded ammo rows into the base AmmoDataTable so loadout names resolve");
        ModAuthors = STR("dsh");
    }

    ~ModAmmoNameFixMod() override
    {
        if (g_log.is_open()) g_log.close();
    }

    auto on_update() -> void override
    {
        static int ticks = 0;
        ticks++;
        if (ticks % 300 != 0) return; // every ~5 seconds

        std::vector<RC::Unreal::UObject*> tables;
        try { RC::Unreal::UObjectGlobals::FindAllOf(L"DataTable", tables); } catch (...) { return; }
        auto* base = find_base_table(tables);
        if (!base) return;

        auto* base_rs = get_row_struct(base);
        auto* base_rm = get_row_map(base);
        if (!base_rs || !base_rm) return;
        if (utf8(base_rs->GetName()) != "AmmoTypeData") return;

        if (base != m_base)
        {
            m_base = base;
            m_row_size = compute_row_size(base_rs);
            m_source_by_row.clear();
            log_line("base AmmoDataTable: " + obj_name(base) + " row_size=" + std::to_string(m_row_size));
        }
        if (m_row_size <= 0) return;

        for (auto* t : tables)
        {
            if (!t || t == base) continue;
            auto* rs = get_row_struct(t);
            if (!rs) continue;
            if (utf8(rs->GetName()) != "AmmoTypeData") continue;
            auto* rm = get_row_map(t);
            if (!rm) continue;

            for (auto& pair : *rm)
            {
                auto* src = pair.Value;
                if (!src) continue;
                RC::Unreal::FName name = pair.Key;
                const uint64_t key = name_key(name);

                auto* existing = base_rm->Find(name);
                auto it = m_source_by_row.find(key);
                if (existing)
                {
                    if (it != m_source_by_row.end() && it->second == t)
                    {
                        // Keep our injected row in sync with its source table.
                        if (std::memcmp(*existing, src, static_cast<size_t>(m_row_size)) != 0)
                        {
                            std::memcpy(*existing, src, static_cast<size_t>(m_row_size));
                        }
                    }
                    continue;
                }

                if (it != m_source_by_row.end() && it->second != t) continue;
                void* copy = RC::Unreal::FMemory::Malloc(static_cast<size_t>(m_row_size));
                if (!copy) continue;
                std::memcpy(copy, src, static_cast<size_t>(m_row_size));
                base_rm->Add(name, static_cast<unsigned char*>(copy));
                m_source_by_row[key] = t;
                std::string ns;
                try { ns = utf8(name.ToString()); } catch (...) {}
                log_line("injected " + ns + " from " + obj_name(t));
            }
        }
    }

  private:
    RC::Unreal::UObject* m_base = nullptr;
    int m_row_size = 0;
    std::unordered_map<uint64_t, RC::Unreal::UObject*> m_source_by_row;
};

extern "C"
{
    __declspec(dllexport) RC::CppUserModBase* start_mod()
    {
        return new ModAmmoNameFixMod();
    }

    __declspec(dllexport) void uninstall_mod(RC::CppUserModBase* mod)
    {
        delete mod;
    }
}
