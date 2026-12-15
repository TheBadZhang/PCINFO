#include <hwinfo/hwinfo.h>
#include <cstdio>
#include <string>

int main() {
    hwinfo::OS os;
    printf("OS name=[%s] version=[%s] kernel=[%s] 64bit=%d\n", os.name().c_str(), os.version().c_str(), os.kernel().c_str(), (int)os.is64bit());

    hwinfo::MainBoard mb;
    printf("MB vendor=[%s] name=[%s] version=[%s] serial=[%s]\n", mb.vendor().c_str(), mb.name().c_str(), mb.version().c_str(), mb.serialNumber().c_str());

    for (auto &c : hwinfo::getAllCPUs()) {
        printf("CPU id=%d model=[%s] vendor=[%s] phys=%d log=%d maxMHz=%lld regMHz=%lld L1=%lld L2=%lld L3=%lld util=%.1f flags=%zu\n",
               c.id(), c.modelName().c_str(), c.vendor().c_str(), c.numPhysicalCores(), c.numLogicalCores(),
               (long long)c.maxClockSpeed_MHz(), (long long)c.regularClockSpeed_MHz(),
               (long long)c.L1CacheSize_Bytes(), (long long)c.L2CacheSize_Bytes(), (long long)c.L3CacheSize_Bytes(),
               c.currentUtilisation(), c.flags().size());
    }

    hwinfo::Memory mem;
    printf("MEM total=%lld free=%lld avail=%lld modules=%zu\n", (long long)mem.total_Bytes(), (long long)mem.free_Bytes(),
           (long long)mem.available_Bytes(), mem.modules().size());
    for (auto &m : mem.modules()) {
        printf("  MOD id=%d vendor=[%s] name=[%s] model=[%s] serial=[%s] bytes=%lld freqHz=%lld\n",
               m.id, m.vendor.c_str(), m.name.c_str(), m.model.c_str(), m.serial_number.c_str(),
               (long long)m.total_Bytes, (long long)m.frequency_Hz);
    }

    for (auto &g : hwinfo::getAllGPUs()) {
        printf("GPU id=%d vendor=[%s] name=[%s] driver=[%s] mem=%lld MHz=%lld cores=%d vid=[%s] did=[%s]\n",
               g.id(), g.vendor().c_str(), g.name().c_str(), g.driverVersion().c_str(),
               (long long)g.memory_Bytes(), (long long)g.frequency_MHz(), g.num_cores(),
               g.vendor_id().c_str(), g.device_id().c_str());
    }

    for (auto &d : hwinfo::getAllDisks()) {
        printf("DISK id=%d vendor=[%s] model=[%s] serial=[%s] size=%lld free=%lld volumes=%zu\n",
               d.id(), d.vendor().c_str(), d.model().c_str(), d.serialNumber().c_str(),
               (long long)d.size_Bytes(), (long long)d.free_size_Bytes(), d.volumes().size());
        for (auto &v : d.volumes()) printf("   VOL [%s]\n", v.c_str());
    }

    for (auto &n : hwinfo::getAllNetworks()) {
        printf("NIC idx=[%s] desc=[%s] mac=[%s] ip4=[%s] ip6=[%s]\n",
               n.interfaceIndex().c_str(), n.description().c_str(), n.mac().c_str(), n.ip4().c_str(), n.ip6().c_str());
    }

    for (auto &b : hwinfo::getAllBatteries()) {
        printf("BAT vendor=[%s] model=[%s] tech=[%s] energyFull=%u cap=%.1f\n",
               b.getVendor().c_str(), b.getModel().c_str(), b.getTechnology().c_str(), b.getEnergyFull(), b.capacity());
    }
    return 0;
}
