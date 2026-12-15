#ifndef PC_INFO_H
#define PC_INFO_H

// Plain C ABI over the C++ hardware collector (hw_info.cpp). The UI is written
// in C so it can use CUI's C99 component macros directly.
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PC_STR 192
#define PC_MAX_RAM 8
#define PC_MAX_GPU 8
#define PC_MAX_DISK 8
#define PC_MAX_NIC 16
#define PC_MAX_VOLUMES 8

typedef struct PcOsInfo {
    char name[PC_STR];
    char name_english[PC_STR];
    char version[48];
    char kernel[48];
    int is64;
} PcOsInfo;

typedef struct PcBoardInfo {
    char vendor[PC_STR];
    char name[PC_STR];
    char version[64];
} PcBoardInfo;

typedef struct PcCpuInfo {
    char model[PC_STR];
    char vendor[64];
    int physical_cores;
    int logical_cores;
    double base_ghz;
    double max_ghz;
    uint64_t cache_l1;
    uint64_t cache_l2;
    uint64_t cache_l3;
} PcCpuInfo;

typedef struct PcRamModule {
    char vendor[96];
    char model[128];
    char type[32];
    char locator[48];
    uint64_t size_bytes;
    uint32_t speed_mhz;
} PcRamModule;

typedef struct PcGpuInfo {
    char vendor[PC_STR];
    char name[PC_STR];
    char driver[64];
    uint64_t memory_bytes;
    int integrated;
} PcGpuInfo;

typedef struct PcDiskInfo {
    char model[PC_STR];
    char serial[PC_STR];
    char bus[32];
    char media[32];
    uint64_t size_bytes;
    uint64_t free_bytes;
    int volume_count;
    char volumes[PC_MAX_VOLUMES][16];
} PcDiskInfo;

typedef struct PcNicInfo {
    char name[PC_STR];
    char description[PC_STR];
    char mac[64];
    char ip4[64];
    char ip6[128];
    uint64_t speed_bps;
    int loopback;
    int connected;
} PcNicInfo;

typedef struct PcSnapshot {
    PcOsInfo os;
    PcBoardInfo board;
    PcCpuInfo cpu;
    PcRamModule ram[PC_MAX_RAM];
    int ram_count;
    PcGpuInfo gpus[PC_MAX_GPU];
    int gpu_count;
    PcDiskInfo disks[PC_MAX_DISK];
    int disk_count;
    PcNicInfo nics[PC_MAX_NIC];
    int nic_count;
    uint64_t mem_total;
    uint64_t mem_available;
    uint64_t sys_disk_total;
    uint64_t sys_disk_free;
    char host_name[128];
    char user_name[128];
} PcSnapshot;

typedef struct PcLiveStats {
    double cpu_percent;
    uint64_t mem_total;
    uint64_t mem_available;
    uint64_t sys_disk_total;
    uint64_t sys_disk_free;
    double uptime_seconds;
} PcLiveStats;

// Collects a full hardware snapshot. Safe to call repeatedly (heavy, ~100 ms).
void pc_collect(PcSnapshot *out);

// Collects cheap live values (CPU usage, memory, disk space, uptime).
// Pass reset_cpu != 0 to drop the previous CPU sampling baseline.
void pc_collect_live(PcLiveStats *out, int reset_cpu);

#ifdef __cplusplus
}
#endif

#endif  // PC_INFO_H
