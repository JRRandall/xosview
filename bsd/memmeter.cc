//
//  Copyright (c) 1994, 1995, 2015, 2016, 2018, 2021
//  by Mike Romberg ( romberg@fsl.noaa.gov )
//
//  NetBSD port:
//  Copyright (c) 1995, 1996, 1997-2002 by Brian Grayson (bgrayson@netbsd.org)
//
//  This file was originally written by Brian Grayson for the NetBSD and
//    xosview projects.
//  The NetBSD memmeter was improved by Tom Pavel (pavel@slac.stanford.edu)
//    to provide active and inactive values, rather than just "used."
//
//  This file may be distributed under terms of the GPL or of the BSD
//    license, whichever you choose.  The full license notices are
//    contained in the files COPYING.GPL and COPYING.BSD, which you
//    should have received.  If not, contact one of the xosview
//    authors for a copy.
//

#include "memmeter.h"
#include "sctl.h"

#if defined(HAVE_UVM)
#include <sys/device.h>
#include <uvm/uvm_extern.h>
#endif

#if defined(HAVE_VMMETER)
#include <sys/vmmeter.h>
#endif



#if defined(HAVE_UVM)
static const char * const LEGEND = "ACT/INACT/WRD/FREE";
static const size_t NFIELDS = 4;
#elif defined(XOSVIEW_FREEBSD)
static const char * const LEGEND = "WRD/ACT/INACT/LND/BUF/FREE";
static const size_t NFIELDS = 6;
#else
static const char * const LEGEND = "ACT/INACT/WRD/CA/FREE";
static const size_t NFIELDS = 5;
#endif



MemMeter::MemMeter(void)
    : FieldMeterGraph(NFIELDS, "MEM", LEGEND),
      _meminfo(numfields(), 0) {
}


void MemMeter::checkResources(const ResDB &rdb) {

    FieldMeterGraph::checkResources(rdb);

    setfieldcolor(0, rdb.getColor("memActiveColor"));
    setfieldcolor(1, rdb.getColor("memInactiveColor"));
    setfieldcolor(2, rdb.getColor("memWiredColor"));
#if defined(HAVE_UVM)
    setfieldcolor(3, rdb.getColor("memFreeColor"));
#elif defined(XOSVIEW_FREEBSD)
    setfieldcolor(0, rdb.getColor("memWiredColor"));
    setfieldcolor(1, rdb.getColor("memActiveColor"));
    setfieldcolor(2, rdb.getColor("memInactiveColor"));
    setfieldcolor(3, rdb.getColor("memOtherColor"));
    setfieldcolor(4, rdb.getColor("memCacheColor"));
    setfieldcolor(5, rdb.getColor("memFreeColor"));
#else
    setfieldcolor(3, rdb.getColor("memCacheColor"));
    setfieldcolor(4, rdb.getColor("memFreeColor"));
#endif
}


void MemMeter::checkevent(void) {
    getmeminfo();
}


void MemMeter::getmeminfo(void) {
    getMemStats(_meminfo);
    _fields[0] = static_cast<double>(_meminfo[0]);
    _fields[1] = static_cast<double>(_meminfo[1]);
    _fields[2] = static_cast<double>(_meminfo[2]);
#if defined(HAVE_UVM)
    _fields[3] = static_cast<double>(_meminfo[4]);
#else
    _fields[3] = static_cast<double>(_meminfo[3]);
    _fields[4] = static_cast<double>(_meminfo[4]);
#endif

    _total = static_cast<double>(_meminfo[0] + _meminfo[1] + _meminfo[2]
      + _meminfo[3] + _meminfo[4]);

    setUsed(_total - (double)_meminfo[4], _total);
}


#if defined(XOSVIEW_DFBSD)
void MemMeter::getMemStats(std::vector<uint64_t> &meminfo) const {

    static SysCtl vmstats_sc("vm.vmstats");

    struct vmstats vms;
    if (!vmstats_sc.get(vms))
        logFatal << "sysctl(" << vmstats_sc.id() << ") failed." << std::endl;

    meminfo.resize(numfields());
    meminfo[0] = static_cast<uint64_t>(vms.v_active_count) * vms.v_page_size;
    meminfo[1] = static_cast<uint64_t>(vms.v_inactive_count) * vms.v_page_size;
    meminfo[2] = static_cast<uint64_t>(vms.v_wire_count) * vms.v_page_size;
    meminfo[3] = static_cast<uint64_t>(vms.v_cache_count) * vms.v_page_size;
    meminfo[4] = static_cast<uint64_t>(vms.v_free_count) * vms.v_page_size;
}
#endif


#if defined(XOSVIEW_FREEBSD)
void MemMeter::getMemStats(std::vector<uint64_t> &meminfo) const {

    static SysCtl psize_sc("hw.pagesize");
    static SysCtl physmem_sc("hw.realmem");
    static SysCtl wired_sc("vm.stats.vm.v_wire_count");
    static SysCtl active_sc("vm.stats.vm.v_active_count");
    static SysCtl inactive_sc("vm.stats.vm.v_inactive_count");
    static SysCtl buff_sc("vfs.bufspace");
    static SysCtl laundry_sc("vm.stats.vm.v_laundry_count");

    int psize = 0, active = 0, inactive = 0, wired = 0, laundry = 0;
    uint64_t physmem = 0;
    long buff = 0;
    try {
        psize = psize_sc.get<int>();
        physmem = physmem_sc.get<uint64_t>();
        active = active_sc.get<int>();
        inactive = inactive_sc.get<int>();
        wired = wired_sc.get<int>();
        buff = buff_sc.get<long>();
        laundry = laundry_sc.get<int>();
    }
    catch (std::system_error &e) {
        logFatal << e.what() << std::endl;
    }

    const int subtotal = active + inactive + wired + laundry + buff / psize;
    const uint64_t free = physmem - subtotal * psize;

    auto mb = [](uint64_t val) { return val / (1024 * 1000); };
    const uint64_t total = (active + inactive + wired) * psize + buff + free;

    logDebug << "== memory stats --\n"
             << "physmem: " << mb(physmem) << '\n'
             << "active : " << mb(active * psize) << '\n'
             << "iactive: " << mb(inactive * psize) << '\n'
             << "wired  : " << mb(wired * psize) << '\n'
             << "laundry: " << mb(laundry * psize) << '\n'
             << "buff   : " << mb(buff) << '\n'
             << "free   : " << mb(free) << '\n'
             << "total  : " << mb(total)
             << std::endl;

    meminfo.resize(numfields());
    meminfo[0] = wired * psize;
    meminfo[1] = active * psize;
    meminfo[2] = inactive * psize;
    meminfo[3] = laundry * psize;
    meminfo[4] = buff;
    meminfo[5] = free;
}
#endif


#if defined(XOSVIEW_NETBSD)
void MemMeter::getMemStats(std::vector<uint64_t> &meminfo) const {
    static SysCtl uvmexp2_sc("vm.uvmexp2");

    struct uvmexp_sysctl uvm;
    if (!uvmexp2_sc.get(uvm))
        logFatal << "sysctl(" << uvmexp2_sc.id() << ") failed." << std::endl;

    meminfo.resize(numfields());
    // UVM excludes kernel memory -> assume it is active mem
    meminfo[0] = static_cast<uint64_t>(uvm.npages - uvm.inactive - uvm.wired
      - uvm.free) * uvm.pagesize;
    meminfo[1] = static_cast<uint64_t>(uvm.inactive) * uvm.pagesize;
    meminfo[2] = static_cast<uint64_t>(uvm.wired) * uvm.pagesize;

    // cache is already included in active and inactive memory and
    // there's no way to know how much is in which -> disable cache
    meminfo[3] = 0;
    meminfo[4] = static_cast<uint64_t>(uvm.free) * uvm.pagesize;
}
#endif


#if defined(XOSVIEW_OPENBSD)
void MemMeter::getMemStats(std::vector<uint64_t> &meminfo) const {

    static SysCtl uvmexp_sc = { CTL_VM, VM_UVMEXP };

    struct uvmexp uvm;
    if (!uvmexp_sc.get(uvm))
        logFatal << "sysctl(" << uvmexp_sc.id() << ") failed." << std::endl;

    meminfo.resize(numfields());
    // UVM excludes kernel memory -> assume it is active mem
    meminfo[0] = static_cast<uint64_t>(uvm.npages - uvm.inactive - uvm.wired
      - uvm.free) * uvm.pagesize;
    meminfo[1] = static_cast<uint64_t>(uvm.inactive) * uvm.pagesize;
    meminfo[2] = static_cast<uint64_t>(uvm.wired) * uvm.pagesize;

    // cache is already included in active and inactive memory and
    // there's no way to know how much is in which -> disable cache
    meminfo[3] = 0;
    meminfo[4] = static_cast<uint64_t>(uvm.free) * uvm.pagesize;
}
#endif
