// Hardware snapshot for PC Info.
//
// Static hardware details come from hwinfo; the few values hwinfo does not
// report (memory type, disk media/bus, NIC link speed, L2/L3 cache sizes in KB)
// are filled in from WMI and Win32. Everything here runs on the UI thread and
// is fast enough to call on refresh (a few tens of milliseconds).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace info {

struct OsInfo {
    std::string name;      // "Microsoft Windows 11 专业版"
    std::string name_english;  // "Microsoft Windows 11 Pro" (Win32_OperatingSystem Caption)
    std::string version;   // "26300"
    std::string kernel;    // "10.0.26300"
    bool is64 = false;
};

struct BoardInfo {
    std::string vendor;    // "Gigabyte Technology Co., Ltd."
    std::string name;      // "B760M DS3H DDR4"
    std::string version;
};

struct CpuInfo {
    std::string model;     // "12th Gen Intel(R) Core(TM) i7-12700"
    std::string vendor;
    int physical_cores = 0;
    int logical_cores = 0;
    double base_ghz = 0.0;
    double max_ghz = 0.0;
    uint64_t cache_l1 = 0;
    uint64_t cache_l2 = 0;
    uint64_t cache_l3 = 0;
};

struct RamModule {
    std::string vendor;    // "Kingston"
    std::string model;     // part number, usually long and uninteresting
    std::string type;      // "DDR4" from SMBIOS, empty when unknown
    std::string locator;   // "DDR4-A2"
    uint64_t size_bytes = 0;
    uint32_t speed_mhz = 0;
};

struct GpuInfo {
    std::string vendor;
    std::string name;
    std::string driver;
    uint64_t memory_bytes = 0;
    bool integrated = false;
};

struct DiskInfo {
    std::string model;
    std::string serial;
    std::string bus;       // "NVMe", "SATA", "USB", ...
    std::string media;     // "SSD", "HDD", ...
    uint64_t size_bytes = 0;
    uint64_t free_bytes = 0;
    std::vector<std::string> volumes;   // "C:", "D:"
};

struct NicInfo {
    std::string name;           // friendly name when available, else description
    std::string description;
    std::string mac;
    std::string ip4;
    std::string ip6;
    uint64_t speed_bps = 0;
    bool loopback = false;
    bool connected = false;
};

struct Snapshot {
    OsInfo os;
    BoardInfo board;
    CpuInfo cpu;
    std::vector<RamModule> ram;
    std::vector<GpuInfo> gpus;
    std::vector<DiskInfo> disks;
    std::vector<NicInfo> nics;

    uint64_t mem_total = 0;
    uint64_t mem_available = 0;
    uint64_t sys_disk_total = 0;
    uint64_t sys_disk_free = 0;

    std::string host_name;
    std::string user_name;
};

struct LiveStats {
    double cpu_percent = 0.0;
    uint64_t mem_total = 0;
    uint64_t mem_available = 0;
    uint64_t sys_disk_total = 0;
    uint64_t sys_disk_free = 0;
    double uptime_seconds = 0.0;
};

// Full hardware snapshot: hwinfo + WMI/Win32 extras.
Snapshot collect_snapshot();

// Cheap live counters for the overview strip. Call every frame; the first call
// (or the first after reset_cpu) returns cpu_percent 0 and only primes the
// GetSystemTimes baseline.
LiveStats collect_live(bool reset_cpu = false);

// Human-readable helpers, shared by the UI and the screenshot mode.
std::string trim(std::string s);
std::string format_bytes(uint64_t bytes);                 // "932 GB", "128 MB", "512 KB"
std::string format_bytes_spaced(uint64_t bytes, int decimals = 1);
std::string format_gib(uint64_t bytes);                   // "16 GB", no decimals when exact
std::string format_ram_size(uint64_t bytes);              // "16GB" (reference style)
std::string format_ram_speed(uint32_t mhz);               // "3200MHz"
std::string format_clock_ghz(double ghz);                 // "2.1GHz"
std::string format_line_speed(uint64_t bits_per_second);   // "1Gbps", "2.5Gbps"
std::string format_uptime(double seconds);                // "3h 12m"
std::string format_cache(const CpuInfo &cpu);             // "1MB/12MB/25MB"
std::string format_local_time_now();                      // "11:08:28"
std::string format_duration_span(double seconds);         // "刚刚", "3 秒前", ...

}  // namespace info
