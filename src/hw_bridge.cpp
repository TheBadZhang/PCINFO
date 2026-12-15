// Glue between the C++ hardware collector and the plain C UI.
#include "pc_info.h"

#include "hw_info.h"

#include <cstdio>
#include <cstring>

namespace {

template <size_t N>
void copy_string(char (&destination)[N], const std::string &source) {
    std::snprintf(destination, N, "%s", source.c_str());
}

template <size_t N>
void copy_string(char (&destination)[N], const char *source) {
    std::snprintf(destination, N, "%s", source ? source : "");
}

void copy_os(PcOsInfo &out, const info::OsInfo &in) {
    copy_string(out.name, in.name);
    copy_string(out.name_english, in.name_english);
    copy_string(out.version, in.version);
    copy_string(out.kernel, in.kernel);
    out.is64 = in.is64 ? 1 : 0;
}

void copy_board(PcBoardInfo &out, const info::BoardInfo &in) {
    copy_string(out.vendor, in.vendor);
    copy_string(out.name, in.name);
    copy_string(out.version, in.version);
}

void copy_cpu(PcCpuInfo &out, const info::CpuInfo &in) {
    copy_string(out.model, in.model);
    copy_string(out.vendor, in.vendor);
    out.physical_cores = in.physical_cores;
    out.logical_cores = in.logical_cores;
    out.base_ghz = in.base_ghz;
    out.max_ghz = in.max_ghz;
    out.cache_l1 = in.cache_l1;
    out.cache_l2 = in.cache_l2;
    out.cache_l3 = in.cache_l3;
}

}  // namespace

extern "C" void pc_collect(PcSnapshot *out) {
    if (!out) return;
    std::memset(out, 0, sizeof(*out));

    const info::Snapshot snapshot = info::collect_snapshot();

    copy_os(out->os, snapshot.os);
    copy_board(out->board, snapshot.board);
    copy_cpu(out->cpu, snapshot.cpu);

    out->ram_count = 0;
    for (const auto &module : snapshot.ram) {
        if (out->ram_count >= PC_MAX_RAM) break;
        PcRamModule &ram = out->ram[out->ram_count++];
        copy_string(ram.vendor, module.vendor);
        copy_string(ram.model, module.model);
        copy_string(ram.type, module.type);
        copy_string(ram.locator, module.locator);
        ram.size_bytes = module.size_bytes;
        ram.speed_mhz = module.speed_mhz;
    }

    out->gpu_count = 0;
    for (const auto &gpu : snapshot.gpus) {
        if (out->gpu_count >= PC_MAX_GPU) break;
        PcGpuInfo &info = out->gpus[out->gpu_count++];
        copy_string(info.vendor, gpu.vendor);
        copy_string(info.name, gpu.name);
        copy_string(info.driver, gpu.driver);
        info.memory_bytes = gpu.memory_bytes;
        info.integrated = gpu.integrated ? 1 : 0;
    }

    out->disk_count = 0;
    for (const auto &disk : snapshot.disks) {
        if (out->disk_count >= PC_MAX_DISK) break;
        PcDiskInfo &info = out->disks[out->disk_count++];
        copy_string(info.model, disk.model);
        copy_string(info.serial, disk.serial);
        copy_string(info.bus, disk.bus);
        copy_string(info.media, disk.media);
        info.size_bytes = disk.size_bytes;
        info.free_bytes = disk.free_bytes;
        info.volume_count = 0;
        for (const auto &volume : disk.volumes) {
            if (info.volume_count >= PC_MAX_VOLUMES) break;
            copy_string(info.volumes[info.volume_count++], volume.c_str());
        }
    }

    out->nic_count = 0;
    for (const auto &nic : snapshot.nics) {
        if (out->nic_count >= PC_MAX_NIC) break;
        PcNicInfo &info = out->nics[out->nic_count++];
        copy_string(info.name, nic.name);
        copy_string(info.description, nic.description);
        copy_string(info.mac, nic.mac);
        copy_string(info.ip4, nic.ip4);
        copy_string(info.ip6, nic.ip6);
        info.speed_bps = nic.speed_bps;
        info.loopback = nic.loopback ? 1 : 0;
        info.connected = nic.connected ? 1 : 0;
    }

    out->mem_total = snapshot.mem_total;
    out->mem_available = snapshot.mem_available;
    out->sys_disk_total = snapshot.sys_disk_total;
    out->sys_disk_free = snapshot.sys_disk_free;
    copy_string(out->host_name, snapshot.host_name);
    copy_string(out->user_name, snapshot.user_name);
}

extern "C" void pc_collect_live(PcLiveStats *out, int reset_cpu) {
    if (!out) return;
    std::memset(out, 0, sizeof(*out));

    const info::LiveStats live = info::collect_live(reset_cpu != 0);
    out->cpu_percent = live.cpu_percent;
    out->mem_total = live.mem_total;
    out->mem_available = live.mem_available;
    out->sys_disk_total = live.sys_disk_total;
    out->sys_disk_free = live.sys_disk_free;
    out->uptime_seconds = live.uptime_seconds;
}
