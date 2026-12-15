// Hardware snapshot: hwinfo for the base data, Win32/WMI for the fields it
// does not expose (memory type, disk media/bus, NIC link speed, cache sizes).
#include "hw_info.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <dxgi1_2.h>
#include <wbemidl.h>
#include <oleauto.h>

#include <hwinfo/hwinfo.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace info {
namespace {

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

std::string wide_to_utf8(const wchar_t *text, int len) {
    if (!text || len <= 0) return std::string();
    int bytes = WideCharToMultiByte(CP_UTF8, 0, text, len, nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) return std::string();
    std::string out(static_cast<size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, len, out.data(), bytes, nullptr, nullptr);
    return out;
}

std::string wide_to_utf8(const std::wstring &text) {
    return wide_to_utf8(text.c_str(), static_cast<int>(text.size()));
}

std::string lower_ascii(std::string text) {
    for (char &c : text)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return text;
}

bool contains_ci(const std::string &haystack, const char *needle) {
    return lower_ascii(haystack).find(lower_ascii(needle)) != std::string::npos;
}

std::string format_double_trimmed(double value, int max_decimals) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", max_decimals, value);
    std::string text(buf);
    if (text.find('.') != std::string::npos) {
        while (!text.empty() && text.back() == '0') text.pop_back();
        if (!text.empty() && text.back() == '.') text.pop_back();
    }
    return text;
}

// ---------------------------------------------------------------------------
// WMI (COM) query helper: read a Win32 class into named VARIANT-ish rows.
// ---------------------------------------------------------------------------

struct WmiValue {
    enum Kind { NONE, STRING, INT, DOUBLE } kind = NONE;
    std::string str;
    long long integer = 0;
    double decimal = 0.0;

    long long as_int(long long fallback = 0) const {
        if (kind == INT) return integer;
        if (kind == DOUBLE) return static_cast<long long>(std::llround(decimal));
        if (kind == STRING) return std::strtoll(str.c_str(), nullptr, 10);
        return fallback;
    }
    double as_double(double fallback = 0.0) const {
        if (kind == DOUBLE) return decimal;
        if (kind == INT) return static_cast<double>(integer);
        if (kind == STRING) return std::strtod(str.c_str(), nullptr);
        return fallback;
    }
};

using WmiRow = std::map<std::wstring, WmiValue>;

long long variant_to_int(const VARIANT &v) {
    switch (v.vt) {
        case VT_I1: return v.cVal;
        case VT_UI1: return v.bVal;
        case VT_I2: return v.iVal;
        case VT_UI2: return v.uiVal;
        case VT_I4: return v.lVal;
        case VT_UI4: return v.ulVal;
        case VT_I8: return v.llVal;
        case VT_UI8: return static_cast<long long>(v.ullVal);
        case VT_BOOL: return v.boolVal != VARIANT_FALSE ? 1 : 0;
        case VT_R4: return static_cast<long long>(v.fltVal);
        case VT_R8: return static_cast<long long>(v.dblVal);
        default: return 0;
    }
}

double variant_to_double(const VARIANT &v) {
    switch (v.vt) {
        case VT_R4: return static_cast<double>(v.fltVal);
        case VT_R8: return v.dblVal;
        default: return static_cast<double>(variant_to_int(v));
    }
}

WmiValue value_from_variant(const VARIANT &var) {
    WmiValue value;
    switch (var.vt) {
        case VT_NULL:
        case VT_EMPTY:
            break;
        case VT_BSTR:
            value.kind = WmiValue::STRING;
            value.str = wide_to_utf8(var.bstrVal, SysStringLen(var.bstrVal));
            break;
        case VT_I1: case VT_UI1: case VT_I2: case VT_UI2: case VT_I4: case VT_UI4:
        case VT_I8: case VT_UI8: case VT_BOOL:
            value.kind = WmiValue::INT;
            value.integer = variant_to_int(var);
            break;
        case VT_R4: case VT_R8:
            value.kind = WmiValue::DOUBLE;
            value.decimal = variant_to_double(var);
            break;
        default: {
            VARIANT converted;
            VariantInit(&converted);
            if (SUCCEEDED(VariantChangeType(&converted, const_cast<VARIANT *>(&var), 0, VT_BSTR)) &&
                converted.vt == VT_BSTR) {
                value.kind = WmiValue::STRING;
                value.str = wide_to_utf8(converted.bstrVal, SysStringLen(converted.bstrVal));
            }
            VariantClear(&converted);
            break;
        }
    }
    return value;
}

class WmiConnection {
public:
    ~WmiConnection() { close(); }

    bool open(const wchar_t *wmi_namespace) {
        if (!com_ready()) return false;
        HRESULT hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_IWbemLocator, reinterpret_cast<void **>(&locator_));
        if (FAILED(hr) || !locator_) return false;

        BSTR ns = SysAllocString(wmi_namespace);
        hr = locator_->ConnectServer(ns, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &services_);
        SysFreeString(ns);
        if (FAILED(hr) || !services_) return false;

        // Local reads: impersonate the caller.
        hr = CoSetProxyBlanket(services_, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                               RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
        return SUCCEEDED(hr);
    }

    bool run(const wchar_t *wql) {
        if (!services_) return false;
        BSTR language = SysAllocString(L"WQL");
        BSTR query = SysAllocString(wql);
        HRESULT hr = services_->ExecQuery(
            language, query,
            WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
            nullptr, &enumerator_);
        SysFreeString(language);
        SysFreeString(query);
        return SUCCEEDED(hr) && enumerator_ != nullptr;
    }

    // Reads the next object into `row`. Returns false at the end of the result.
    bool next(WmiRow &row) {
        row.clear();
        if (!enumerator_) return false;
        IWbemClassObject *object = nullptr;
        ULONG got = 0;
        HRESULT hr = enumerator_->Next(WBEM_INFINITE, 1, &object, &got);
        if (FAILED(hr) || got == 0 || !object) return false;

        if (SUCCEEDED(object->BeginEnumeration(WBEM_FLAG_NONSYSTEM_ONLY))) {
            BSTR name = nullptr;
            VARIANT var;
            CIMTYPE type = 0;
            LONG flavor = 0;
            while (object->Next(0, &name, &var, &type, &flavor) == S_OK) {
                if (name) {
                    row[std::wstring(name, SysStringLen(name))] = value_from_variant(var);
                    SysFreeString(name);
                    name = nullptr;
                }
                VariantClear(&var);
            }
            object->EndEnumeration();
        }
        object->Release();
        return true;
    }

private:
    static bool com_ready() {
        static std::once_flag once;
        static bool ready = false;
        std::call_once(once, [] {
            HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return;
            // RPC_E_TOO_LATE is fine: somebody else already set the process default.
            CoInitializeSecurity(nullptr, -1, nullptr, nullptr, RPC_C_AUTHN_LEVEL_DEFAULT,
                                 RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE, nullptr);
            ready = true;
        });
        return ready;
    }

    void close() {
        if (enumerator_) { enumerator_->Release(); enumerator_ = nullptr; }
        if (services_) { services_->Release(); services_ = nullptr; }
        if (locator_) { locator_->Release(); locator_ = nullptr; }
    }

    IWbemLocator *locator_ = nullptr;
    IWbemServices *services_ = nullptr;
    IEnumWbemClassObject *enumerator_ = nullptr;
};

std::vector<WmiRow> wmi_rows(const wchar_t *wmi_namespace, const wchar_t *wql) {
    std::vector<WmiRow> rows;
    WmiConnection connection;
    if (!connection.open(wmi_namespace) || !connection.run(wql)) return rows;
    WmiRow row;
    while (connection.next(row)) rows.push_back(row);
    return rows;
}

const WmiValue *find_value(const WmiRow &row, const wchar_t *key) {
    auto it = row.find(key);
    return it == row.end() ? nullptr : &it->second;
}

long long row_int(const WmiRow &row, const wchar_t *key, long long fallback = 0) {
    const WmiValue *value = find_value(row, key);
    return value ? value->as_int(fallback) : fallback;
}

std::string row_str(const WmiRow &row, const wchar_t *key) {
    const WmiValue *value = find_value(row, key);
    return value ? value->str : std::string();
}

// ---------------------------------------------------------------------------
// Windows extras
// ---------------------------------------------------------------------------

uint64_t l1_cache_bytes() {
    DWORD length = 0;
    GetLogicalProcessorInformationEx(RelationCache, nullptr, &length);
    if (length == 0) return 0;
    std::vector<unsigned char> buffer(length);
    if (!GetLogicalProcessorInformationEx(RelationCache,
                                          reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data()),
                                          &length))
        return 0;
    uint64_t total = 0;
    size_t offset = 0;
    while (offset + sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX) <= length) {
        const auto *entry = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *>(buffer.data() + offset);
        if (entry->Relationship == RelationCache && entry->Cache.Level == 1 &&
            (entry->Cache.Type == CacheData || entry->Cache.Type == CacheInstruction))
            total += entry->Cache.CacheSize;
        if (entry->Size == 0) break;
        offset += entry->Size;
    }
    return total;
}

// DXGI reports the dedicated video memory, which is what the reference UI shows
// for integrated GPUs (hwinfo reports the shared aperture instead).
uint64_t dxgi_dedicated_memory(const std::string &gpu_name) {
    IDXGIFactory1 *factory = nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) || !factory) return 0;
    uint64_t found = 0;
    const std::string wanted = lower_ascii(gpu_name);
    for (UINT i = 0;; ++i) {
        IDXGIAdapter1 *adapter = nullptr;
        if (factory->EnumAdapters1(i, &adapter) == DXGI_ERROR_NOT_FOUND || !adapter) break;
        DXGI_ADAPTER_DESC1 desc{};
        if (SUCCEEDED(adapter->GetDesc1(&desc))) {
            std::string adapter_name = lower_ascii(wide_to_utf8(desc.Description));
            if (wanted.empty() || adapter_name.find(wanted) != std::string::npos ||
                wanted.find(adapter_name) != std::string::npos) {
                found = static_cast<uint64_t>(desc.DedicatedVideoMemory);
                adapter->Release();
                break;
            }
        }
        adapter->Release();
    }
    factory->Release();
    return found;
}

const char *memory_type_name(long long code) {
    switch (code) {
        case 20: return "DDR";
        case 21: return "DDR2";
        case 22: return "DDR2 FB-DIMM";
        case 24: return "DDR3";
        case 26: return "DDR4";
        case 27: return "LPDDR";
        case 28: return "LPDDR2";
        case 29: return "LPDDR3";
        case 30: return "LPDDR4";
        case 31: return "LPDDR4X";
        case 32: return "HBM";
        case 33: return "HBM2";
        case 34: return "DDR5";
        case 35: return "LPDDR5";
        case 36: return "HBM3";
        default: return "";
    }
}

const char *bus_type_name(long long code) {
    switch (code) {
        case 1: return "SCSI";
        case 2: return "ATAPI";
        case 3: return "ATA";
        case 4: return "1394";
        case 5: return "SSA";
        case 6: return "Fibre";
        case 7: return "USB";
        case 8: return "RAID";
        case 9: return "iSCSI";
        case 10: return "SAS";
        case 11: return "SATA";
        case 12: return "SD";
        case 13: return "MMC";
        case 14: return "Virtual";
        case 15: return "FileBacked";
        case 16: return "StorageSpaces";
        case 17: return "NVMe";
        case 18: return "SCM";
        case 19: return "UFS";
        default: return "";
    }
}

const char *media_type_name(long long code) {
    switch (code) {
        case 3: return "HDD";
        case 4: return "SSD";
        case 5: return "SCM";
        default: return "";
    }
}

bool looks_integrated_gpu(const GpuInfo &gpu) {
    const std::string name = lower_ascii(gpu.name);
    const std::string vendor = lower_ascii(gpu.vendor);
    if (name.find("uhd") != std::string::npos || name.find("iris") != std::string::npos) return true;
    if (vendor.find("intel") != std::string::npos && name.find("graphics") != std::string::npos) return true;
    return false;
}

bool keep_network(const NicInfo &nic) {
    const std::string description = lower_ascii(nic.description);
    if (description.empty()) return false;
    static const char *dropped[] = {
        "wan miniport", "hyper-v", "virtual", "fortinet", "wintun", "tunnel",
        "tap-", "vpn", "remote ndis", "bluetooth", "pseudo", "npcap", "loopback adapter",
        "wi-fi direct", "kernel debug",
    };
    for (const char *word : dropped)
        if (description.find(word) != std::string::npos) return false;
    if (nic.loopback) return true;
    return !nic.ip4.empty() && !nic.mac.empty();
}

bool get_system_disk(uint64_t &total, uint64_t &free_bytes) {
    wchar_t windows_dir[MAX_PATH] = {};
    if (!GetWindowsDirectoryW(windows_dir, MAX_PATH)) return false;
    std::wstring root(windows_dir, 3);   // "C:\"
    ULARGE_INTEGER total_number{}, free_number{};
    if (!GetDiskFreeSpaceExW(root.c_str(), nullptr, &total_number, &free_number)) return false;
    total = total_number.QuadPart;
    free_bytes = free_number.QuadPart;
    return true;
}

std::string windows_version_string(const hwinfo::OS &os) {
    // hwinfo reports the build number as version, e.g. "26300".
    return os.version();
}

// ---------------------------------------------------------------------------
// CPU usage between two collect_live() calls
// ---------------------------------------------------------------------------

ULARGE_INTEGER g_cpu_idle{}, g_cpu_kernel{}, g_cpu_user{};
bool g_cpu_primed = false;
double g_cpu_percent = 0.0;

}  // namespace

Snapshot collect_snapshot() {
    Snapshot snapshot;

    try {
        hwinfo::OS os;
        snapshot.os.name = os.name();
        snapshot.os.version = windows_version_string(os);
        snapshot.os.kernel = os.kernel();
        snapshot.os.is64 = os.is64bit();
    } catch (...) {
    }

    try {
        /* The WMI caption is localized, so derive a stable English name from the registry. */
        wchar_t product[512];
        DWORD product_size = sizeof product;
        if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                         L"ProductName", RRF_RT_REG_SZ, nullptr, product, &product_size) ==
            ERROR_SUCCESS) {
            std::string name = trim(wide_to_utf8(product));
            /* Recent Windows 11 builds still report "Windows 10" in ProductName. */
            if (std::atoi(snapshot.os.version.c_str()) >= 22000) {
                const std::string old_name = "Windows 10";
                const size_t at = name.find(old_name);
                if (at != std::string::npos) name.replace(at, old_name.size(), "Windows 11");
            }
            if (!name.empty() && lower_ascii(name).rfind("microsoft", 0) != 0)
                name = "Microsoft " + name;
            snapshot.os.name_english = name;
        }
    } catch (...) {
    }

    try {
        hwinfo::MainBoard board;
        snapshot.board.vendor = board.vendor();
        snapshot.board.name = board.name();
        snapshot.board.version = board.version();
    } catch (...) {
    }

    try {
        auto cpus = hwinfo::getAllCPUs();
        if (!cpus.empty()) {
            const auto &cpu = cpus.front();
            snapshot.cpu.model = cpu.modelName();
            snapshot.cpu.vendor = cpu.vendor();
            snapshot.cpu.physical_cores = cpu.numPhysicalCores();
            snapshot.cpu.logical_cores = cpu.numLogicalCores();
            snapshot.cpu.base_ghz = static_cast<double>(cpu.regularClockSpeed_MHz()) / 1000.0;
            snapshot.cpu.max_ghz = static_cast<double>(cpu.maxClockSpeed_MHz()) / 1000.0;
            snapshot.cpu.cache_l2 = static_cast<uint64_t>(cpu.L2CacheSize_Bytes());
            snapshot.cpu.cache_l3 = static_cast<uint64_t>(cpu.L3CacheSize_Bytes());
        }
    } catch (...) {
    }

    try {
        hwinfo::Memory memory;
        snapshot.mem_total = static_cast<uint64_t>(memory.total_Bytes());
        snapshot.mem_available = static_cast<uint64_t>(memory.available_Bytes());
        for (const auto &module : memory.modules()) {
            RamModule ram;
            ram.vendor = trim(module.vendor);
            ram.model = trim(module.name.empty() ? module.model : module.name);
            ram.size_bytes = static_cast<uint64_t>(module.total_Bytes);
            ram.speed_mhz = static_cast<uint32_t>(module.frequency_Hz / 1000000);
            snapshot.ram.push_back(ram);
        }
    } catch (...) {
    }

    try {
        for (const auto &gpu : hwinfo::getAllGPUs()) {
            GpuInfo info;
            info.vendor = gpu.vendor();
            info.name = gpu.name();
            info.driver = gpu.driverVersion();
            info.memory_bytes = static_cast<uint64_t>(gpu.memory_Bytes());
            info.integrated = looks_integrated_gpu(info);
            snapshot.gpus.push_back(info);
        }
    } catch (...) {
    }

    try {
        for (const auto &disk : hwinfo::getAllDisks()) {
            DiskInfo info;
            info.model = trim(disk.model());
            info.serial = trim(disk.serialNumber());
            info.size_bytes = static_cast<uint64_t>(disk.size_Bytes());
            info.free_bytes = static_cast<uint64_t>(disk.free_size_Bytes());
            for (const auto &volume : disk.volumes()) info.volumes.push_back(volume);
            snapshot.disks.push_back(info);
        }
    } catch (...) {
    }

    try {
        for (const auto &network : hwinfo::getAllNetworks()) {
            NicInfo info;
            info.description = trim(network.description());
            info.name = info.description;
            info.mac = trim(network.mac());
            info.ip4 = trim(network.ip4());
            info.ip6 = trim(network.ip6());
            info.loopback = contains_ci(info.description, "KM-TEST") ||
                            contains_ci(info.description, "loopback") ||
                            contains_ci(info.description, "环回");
            const int index = std::atoi(network.interfaceIndex().c_str());
            if (index > 0) {
                MIB_IFROW if_row{};
                if_row.dwIndex = static_cast<DWORD>(index);
                if (GetIfEntry(&if_row) == NO_ERROR) {
                    info.speed_bps = if_row.dwSpeed;
                    info.connected = if_row.dwOperStatus == IfOperStatusUp;
                }
            }
            if (keep_network(info)) snapshot.nics.push_back(info);
        }
    } catch (...) {
    }

    snapshot.cpu.cache_l1 = l1_cache_bytes();

    // Memory modules: SMBIOS type and the configured clock from WMI.
    {
        auto rows = wmi_rows(
            L"ROOT\\CIMV2",
            L"SELECT DeviceLocator,Manufacturer,Capacity,Speed,ConfiguredClockSpeed,"
            L"SMBIOSMemoryType,PartNumber FROM Win32_PhysicalMemory");
        std::sort(rows.begin(), rows.end(), [](const WmiRow &a, const WmiRow &b) {
            return row_str(a, L"DeviceLocator") < row_str(b, L"DeviceLocator");
        });
        std::vector<RamModule> modules;
        for (const auto &row : rows) {
            RamModule module;
            module.vendor = trim(row_str(row, L"Manufacturer"));
            module.model = trim(row_str(row, L"PartNumber"));
            module.locator = trim(row_str(row, L"DeviceLocator"));
            module.size_bytes = static_cast<uint64_t>(row_int(row, L"Capacity"));
            long long speed = row_int(row, L"Speed");
            if (speed <= 0) speed = row_int(row, L"ConfiguredClockSpeed");
            module.speed_mhz = static_cast<uint32_t>(speed);
            module.type = memory_type_name(row_int(row, L"SMBIOSMemoryType"));
            if (module.size_bytes > 0) modules.push_back(module);
        }
        if (!modules.empty()) snapshot.ram = modules;
    }

    // Processor cache sizes in KB (hwinfo's numbers are unreliable on recent
    // Intel parts; the reference UI shows 1MB/12MB/25MB, from L1 sum + WMI).
    {
        auto rows = wmi_rows(L"ROOT\\CIMV2", L"SELECT L2CacheSize,L3CacheSize FROM Win32_Processor");
        if (!rows.empty()) {
            const uint64_t l2 = static_cast<uint64_t>(row_int(rows.front(), L"L2CacheSize")) * 1024;
            const uint64_t l3 = static_cast<uint64_t>(row_int(rows.front(), L"L3CacheSize")) * 1024;
            if (l2 > 0) snapshot.cpu.cache_l2 = l2;
            if (l3 > 0) snapshot.cpu.cache_l3 = l3;
        }
    }

    // Disk media/bus types from the storage namespace.
    {
        auto rows = wmi_rows(
            L"ROOT\\Microsoft\\Windows\\Storage",
            L"SELECT DeviceId,Model,MediaType,BusType,Size FROM MSFT_PhysicalDisk");
        for (size_t i = 0; i < snapshot.disks.size(); ++i) {
            const WmiRow *match = nullptr;
            for (const auto &row : rows) {
                const std::string model = lower_ascii(row_str(row, L"Model"));
                if (!model.empty() && (lower_ascii(snapshot.disks[i].model).find(model) != std::string::npos ||
                                       model.find(lower_ascii(snapshot.disks[i].model)) != std::string::npos)) {
                    match = &row;
                    break;
                }
            }
            if (!match && i < rows.size()) match = &rows[i];
            if (match) {
                snapshot.disks[i].media = media_type_name(row_int(*match, L"MediaType", -1));
                snapshot.disks[i].bus = bus_type_name(row_int(*match, L"BusType", -1));
                const uint64_t size = static_cast<uint64_t>(row_int(*match, L"Size"));
                if (snapshot.disks[i].size_bytes == 0 && size > 0) snapshot.disks[i].size_bytes = size;
            }
        }
    }

    // GPU dedicated memory (the reference "128 MB" chip).
    for (auto &gpu : snapshot.gpus) {
        const uint64_t dedicated = dxgi_dedicated_memory(gpu.name);
        if (dedicated > 0) gpu.memory_bytes = dedicated;
        gpu.integrated = looks_integrated_gpu(gpu);
    }

    get_system_disk(snapshot.sys_disk_total, snapshot.sys_disk_free);

    {
        wchar_t buffer[256] = {};
        DWORD size = 256;
        if (GetComputerNameW(buffer, &size)) snapshot.host_name = wide_to_utf8(buffer, static_cast<int>(size));
        size = 256;
        if (GetUserNameW(buffer, &size)) snapshot.user_name = wide_to_utf8(buffer, static_cast<int>(size));
    }

    return snapshot;
}

LiveStats collect_live(bool reset_cpu) {
    LiveStats live;

    FILETIME idle_time{}, kernel_time{}, user_time{};
    if (GetSystemTimes(&idle_time, &kernel_time, &user_time)) {
        ULARGE_INTEGER idle{}, kernel{}, user{};
        idle.LowPart = idle_time.dwLowDateTime;
        idle.HighPart = idle_time.dwHighDateTime;
        kernel.LowPart = kernel_time.dwLowDateTime;
        kernel.HighPart = kernel_time.dwHighDateTime;
        user.LowPart = user_time.dwLowDateTime;
        user.HighPart = user_time.dwHighDateTime;

        if (reset_cpu) g_cpu_primed = false;
        if (!g_cpu_primed) {
            g_cpu_idle = idle;
            g_cpu_kernel = kernel;
            g_cpu_user = user;
            g_cpu_primed = true;
        } else {
            const uint64_t delta_idle = idle.QuadPart - g_cpu_idle.QuadPart;
            const uint64_t delta_kernel = kernel.QuadPart - g_cpu_kernel.QuadPart;
            const uint64_t delta_user = user.QuadPart - g_cpu_user.QuadPart;
            const uint64_t total = delta_kernel + delta_user;   // kernel time includes idle
            if (total > 0 && delta_idle <= total) {
                double busy = static_cast<double>(total - delta_idle) * 100.0 / static_cast<double>(total);
                if (busy < 0.0) busy = 0.0;
                if (busy > 100.0) busy = 100.0;
                g_cpu_percent = g_cpu_percent * 0.70 + busy * 0.30;
            }
            g_cpu_idle = idle;
            g_cpu_kernel = kernel;
            g_cpu_user = user;
        }
        live.cpu_percent = g_cpu_percent;
    }

    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory)) {
        live.mem_total = memory.ullTotalPhys;
        live.mem_available = memory.ullAvailPhys;
    }

    get_system_disk(live.sys_disk_total, live.sys_disk_free);
    live.uptime_seconds = static_cast<double>(GetTickCount64()) / 1000.0;
    return live;
}

// ---------------------------------------------------------------------------
// Formatting
// ---------------------------------------------------------------------------

std::string trim(std::string text) {
    const auto is_space = [](unsigned char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    };
    while (!text.empty() && is_space(static_cast<unsigned char>(text.front()))) text.erase(text.begin());
    while (!text.empty() && is_space(static_cast<unsigned char>(text.back()))) text.pop_back();
    return text;
}

std::string format_bytes(uint64_t bytes) {
    constexpr double k_kib = 1024.0;
    constexpr double k_mib = k_kib * 1024.0;
    constexpr double k_gib = k_mib * 1024.0;
    char buffer[64];
    if (static_cast<double>(bytes) >= k_gib) {
        const double value = static_cast<double>(bytes) / k_gib;
        if (value >= 100.0)
            std::snprintf(buffer, sizeof buffer, "%.0f GB", value);
        else
            std::snprintf(buffer, sizeof buffer, "%.1f GB", value);
    } else if (static_cast<double>(bytes) >= k_mib) {
        std::snprintf(buffer, sizeof buffer, "%.0f MB", static_cast<double>(bytes) / k_mib);
    } else if (static_cast<double>(bytes) >= k_kib) {
        std::snprintf(buffer, sizeof buffer, "%.0f KB", static_cast<double>(bytes) / k_kib);
    } else {
        std::snprintf(buffer, sizeof buffer, "%llu B", static_cast<unsigned long long>(bytes));
    }
    return buffer;
}

std::string format_gib(uint64_t bytes) {
    const double gib = static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);
    char buffer[64];
    if (std::fabs(gib - std::round(gib)) < 0.05)
        std::snprintf(buffer, sizeof buffer, "%.0f GB", gib);
    else
        std::snprintf(buffer, sizeof buffer, "%.1f GB", gib);
    return buffer;
}

std::string format_ram_size(uint64_t bytes) {
    const double gib = static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);
    char buffer[64];
    if (std::fabs(gib - std::round(gib)) < 0.05)
        std::snprintf(buffer, sizeof buffer, "%.0fGB", gib);
    else
        std::snprintf(buffer, sizeof buffer, "%.1fGB", gib);
    return buffer;
}

std::string format_ram_speed(uint32_t mhz) {
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%uMHz", mhz);
    return buffer;
}

std::string format_clock_ghz(double ghz) {
    if (ghz <= 0.0) return std::string();
    return format_double_trimmed(ghz, 2) + "GHz";
}

std::string format_line_speed(uint64_t bits_per_second) {
    if (bits_per_second == 0) return std::string();
    char buffer[48];
    const double value = static_cast<double>(bits_per_second);
    if (value >= 1e9)
        std::snprintf(buffer, sizeof buffer, "%.10gGbps", value / 1e9);
    else if (value >= 1e6)
        std::snprintf(buffer, sizeof buffer, "%.10gMbps", value / 1e6);
    else if (value > 1e3)
        std::snprintf(buffer, sizeof buffer, "%.10gKbps", value / 1e3);
    else
        std::snprintf(buffer, sizeof buffer, "%llubps", static_cast<unsigned long long>(bits_per_second));
    return buffer;
}

std::string format_uptime(double seconds) {
    if (seconds < 60.0) return "<1m";
    const long long total_minutes = static_cast<long long>(seconds) / 60;
    if (total_minutes < 60) {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "%lldm", total_minutes);
        return buffer;
    }
    const long long total_hours = total_minutes / 60;
    if (total_hours < 24) {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "%lldh %lldm", total_hours, total_minutes % 60);
        return buffer;
    }
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, "%lldd %lldh", total_hours / 24, total_hours % 24);
    return buffer;
}

std::string format_cache(const CpuInfo &cpu) {
    auto megabytes = [](uint64_t bytes) -> std::string {
        if (bytes == 0) return std::string();
        const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
        char buffer[32];
        if (std::fabs(mb - std::round(mb)) < 0.05)
            std::snprintf(buffer, sizeof buffer, "%.0fMB", mb);
        else
            std::snprintf(buffer, sizeof buffer, "%.1fMB", mb);
        return buffer;
    };
    std::string text;
    for (uint64_t bytes : {cpu.cache_l1, cpu.cache_l2, cpu.cache_l3}) {
        const std::string part = megabytes(bytes);
        if (part.empty()) continue;
        if (!text.empty()) text += "/";
        text += part;
    }
    return text;
}

std::string format_local_time_now() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char buffer[32];
    std::strftime(buffer, sizeof buffer, "%H:%M:%S", &local);
    return buffer;
}

std::string format_duration_span(double seconds) {
    if (seconds < 1.5) return "now";
    if (seconds < 60.0) {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "%.0fs", seconds);
        return buffer;
    }
    if (seconds < 3600.0) {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "%.0fm", seconds / 60.0);
        return buffer;
    }
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, "%.0fh", seconds / 3600.0);
    return buffer;
}

}  // namespace info
