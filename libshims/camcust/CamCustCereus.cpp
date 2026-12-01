/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Sensor and lens registration of the cereus cameras for the Realme RMX2185
 * (R) camera HAL.
 *
 * The HAL does not look sensors up by name. ImgSensorDrv::searchSensor()
 * (libcam.halsensor.so) takes the kdSensorList index that the kernel returns
 * for SENSOR_FEATURE_SET_DRIVER and uses it as an index into the sensor list
 * of libcameracustom.so, whose entries were built for the Oplus pascal
 * sensors only. libcam.halsensor.so gets this library as an extra DT_NEEDED;
 * as it needs libcameracustom.so itself, the libcameracustom.so constructors
 * have run by the time ours does, and it
 *  - replaces both sensor lists (SensorList, and SensorLis_RIOD, which the
 *    Oplus operator 5 would pick) with the cereus sensors, in the order of
 *    the 4.19 kernel kdSensorList: 0 main, 1 sub, 2 main2 (depth). An index
 *    the kernel never returns, because it has no driver for that sensor, is
 *    never looked at;
 *  - points each entry at the cereus P SensorInfoIdxMgr library of the
 *    sensor (the tuning library is found by name, <drvname>_tuning.so);
 *  - lets the existing OV12A10 lens entry (DW9714AF) match whatever lens ID
 *    the module calibration reports.
 * The static metadata of the sensors is in StaticMetadata.cpp. It is the
 * cereus P content. Camera 0 is still advertised with autofocus: R
 * libcam.halsensor sets ANDROID_CONTROL_AF_AVAILABLE_MODES and
 * ANDROID_CONTROL_MAX_REGIONS itself for any sensor whose lens has a
 * minimum focus distance, and the OV12A10 MODULE export also lists the AF
 * modes. The lens NVRAM default still comes from the R generic
 * DW9714AF_getDefaultData, not from the cereus P
 * CEREUS_DW9714AF_OFILM_getDefaultData.
 *
 * All offsets below were taken from the disassembly of the RMX2185 blobs
 * (libcameracustom.so sha1 470ef80c66720d6cd7feb7a5476d23e4b1cf178f); the
 * constructor checks the lists for their known content before it writes.
 */

#define LOG_TAG "camcust_cereus"

#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <atomic>

#include <log/log.h>

namespace cereus::camcust {

// RAWSensorInfoWithoutTuning<ID> look-alike. halsensor calls slot +0x18
// (1 means YUV), +0x20 (sensor ID), +0x28 (driver name) and +0x30 (driver
// macro name, which selects the static metadata functions); slot +0x10
// returns 0 in every libcameracustom.so instance. The SensorInfoIdxMgr<ID>
// variant adds getDefaultData() at +0x38.
class SensorInfo {
  public:
    SensorInfo(uint32_t sensorId, const char* drvName, const char* drvMacroName,
               uint32_t (*getDefaultData)(int, void*, uint32_t))
        : mDrvName(drvName),
          mDrvMacroName(drvMacroName),
          mSensorId(sensorId),
          mGetDefaultData(getDefaultData) {}
    virtual ~SensorInfo() {}
    virtual int reserved() const { return 0; }
    virtual int isYuv() const { return 0; }
    virtual uint32_t getSensorId() const { return mSensorId; }
    virtual const char* getDrvName() const { return mDrvName; }
    virtual const char* getDrvMacroName() const { return mDrvMacroName; }
    virtual uint32_t getDefaultData(int type, void* data, uint32_t size) const {
        return mGetDefaultData(type, data, size);
    }

  private:
    const char* mDrvName;       // +0x08
    const char* mDrvMacroName;  // +0x10
    uint32_t mSensorId;
    uint32_t (*mGetDefaultData)(int, void*, uint32_t);
};

// MSDK_SENSOR_INIT_FUNCTION_STRUCT of the R libcameracustom.so (64 bytes).
struct SensorInitEntry {
    uint32_t reserved;
    uint32_t sensorId;
    char drvName[32];
    SensorInfo* sensorInfo;
    uint32_t (*getDefaultData)(int type, void* data, uint32_t size);
    void* camCalData;
};
static_assert(sizeof(SensorInitEntry) == 0x40);
static_assert(offsetof(SensorInitEntry, sensorId) == 0x04);
static_assert(offsetof(SensorInitEntry, drvName) == 0x08);
static_assert(offsetof(SensorInitEntry, sensorInfo) == 0x28);
static_assert(offsetof(SensorInitEntry, getDefaultData) == 0x30);
static_assert(offsetof(SensorInitEntry, camCalData) == 0x38);

// MSDK_LENS_INIT_FUNCTION_STRUCT (0x38 bytes).
struct LensInitEntry {
    uint32_t sensorId;
    uint32_t reserved;
    uint32_t lensId;
    char lensDrvName[32];
    void* getDefaultData;
};
static_assert(sizeof(LensInitEntry) == 0x38);
static_assert(offsetof(LensInitEntry, lensId) == 0x08);
static_assert(offsetof(LensInitEntry, lensDrvName) == 0x0c);
static_assert(offsetof(LensInitEntry, getDefaultData) == 0x30);

// Symbol sizes in libcameracustom.so: 0x4c0, 0x2c0 and 0x380 bytes.
constexpr size_t kSensorListSlots = 19;
constexpr size_t kSensorListRiodSlots = 11;
constexpr size_t kLensListSlots = 16;

}  // namespace cereus::camcust

using cereus::camcust::LensInitEntry;
using cereus::camcust::SensorInfo;
using cereus::camcust::SensorInitEntry;

extern "C" SensorInitEntry SensorList[];
extern "C" SensorInitEntry SensorLis_RIOD[];
extern "C" LensInitEntry LensList_main[];

// libcameracustom.so PD tables: PDList_main is 32 {SensorId, PD buffer type}
// pairs, ended by the first SensorId 0.
struct PDListEntry {
    uint32_t sensorId;
    uint32_t pdBufType;
};
constexpr size_t kPDListSlots = 32;
extern "C" PDListEntry PDList_main[];

struct SPDProfile_t;
class PDBufMgr;
// PDBufMgr::createInstance(SPDProfile_t&) and PD_OV12A10MIPIRAW::getInstance()
extern PDBufMgr* rCreateInstance(SPDProfile_t& profile) __asm__(
        "_ZN8PDBufMgr14createInstanceER12SPDProfile_t");
extern PDBufMgr* ov12a10GetInstance() __asm__("_ZN17PD_OV12A10MIPIRAW11getInstanceEv");

namespace {

using cereus::camcust::kLensListSlots;
using cereus::camcust::kSensorListRiodSlots;
using cereus::camcust::kSensorListSlots;

// SensorInfoIdxMgr<ID>::impGetDefaultData() of a cereus P <drvname>_IdxMgr.so.
// The P implementations never read "this" (they only look at the type and
// the buffer), and need nothing but liblog/libc/libc++/libm/libdl.
typedef uint32_t (*ImpGetDefaultData)(const void* self, int type, void* data, uint32_t size);

struct IdxMgr {
    const char* library;
    const char* symbol;
    std::atomic<ImpGetDefaultData> fn;
};

IdxMgr gIdxMgr[] = {
        {"cereus_ov12a10_ofilm_mipi_raw_IdxMgr.so",
         "_ZNK9NSFeature16SensorInfoIdxMgrILj4673EE17impGetDefaultDataE21CAMERA_DATA_TYPE_ENUMPvj",
         {nullptr}},
        {"cactus_s5k5e8yx_ofilm_mipi_raw_IdxMgr.so",
         "_ZNK9NSFeature16SensorInfoIdxMgrILj24192EE17impGetDefaultDataE21CAMERA_DATA_TYPE_ENUMPvj",
         {nullptr}},
        {"cereus_s5k5e8yxaux_mipi_raw_IdxMgr.so",
         "_ZNK9NSFeature16SensorInfoIdxMgrILj24197EE17impGetDefaultDataE21CAMERA_DATA_TYPE_ENUMPvj",
         {nullptr}},
};

template <size_t N>
uint32_t idxMgrGetDefaultData(int type, void* data, uint32_t size) {
    static const char dummyThis = 0;
    IdxMgr& mgr = gIdxMgr[N];
    ImpGetDefaultData fn = mgr.fn.load(std::memory_order_acquire);
    if (fn == nullptr) {
        // dlopen() and dlsym() return the same answers when two threads race
        void* handle = dlopen(mgr.library, RTLD_NOW);
        if (handle != nullptr) {
            fn = reinterpret_cast<ImpGetDefaultData>(dlsym(handle, mgr.symbol));
        }
        if (fn == nullptr) {
            ALOGE("cannot use %s: %s", mgr.library, dlerror());
            return 1;
        }
        mgr.fn.store(fn, std::memory_order_release);
    }
    return fn(&dummyThis, type, data, size);
}

struct CereusSensor {
    uint32_t sensorId;
    const char* drvName;  // also <drvName>_tuning.so; at most 31 characters
    const char* drvMacroName;
    uint32_t (*getDefaultData)(int, void*, uint32_t);
};

// Index = 4.19 kernel kdSensorList index.
const CereusSensor kSensors[] = {
        {0x1241, "cereus_ov12a10_ofilm_mipi_raw", "SENSOR_DRVNAME_CEREUS_OV12A10_OFILM_MIPI_RAW",
         idxMgrGetDefaultData<0>},
        {0x5e80, "cactus_s5k5e8yx_ofilm_mipi_raw", "SENSOR_DRVNAME_CACTUS_S5K5E8YX_OFILM_MIPI_RAW",
         idxMgrGetDefaultData<1>},
        {0x5e85, "cereus_s5k5e8yxaux_mipi_raw", "SENSOR_DRVNAME_CEREUS_S5K5E8YXAUX_MIPI_RAW",
         idxMgrGetDefaultData<2>},
};
static_assert(sizeof(kSensors) / sizeof(kSensors[0]) < kSensorListRiodSlots);

void fillSensorList(SensorInitEntry* list, size_t slots) {
    // The R list consumers stop at the first SensorId 0, so clear the rest
    memset(list, 0, slots * sizeof(*list));
    for (size_t i = 0; i < sizeof(kSensors) / sizeof(kSensors[0]); i++) {
        const CereusSensor& s = kSensors[i];
        SensorInitEntry& e = list[i];
        e.sensorId = s.sensorId;
        strlcpy(e.drvName, s.drvName, sizeof(e.drvName));
        e.sensorInfo = new SensorInfo(s.sensorId, s.drvName, s.drvMacroName, s.getDefaultData);
        e.getDefaultData = s.getDefaultData;
        // The pascal entries that the HAL picks by default have no
        // CAM_CALGetCalData here either
        e.camCalData = nullptr;
    }
}

__attribute__((constructor)) void registerCereusSensors() {
    // First entries as the libcameracustom.so constructor (0xe4580) leaves
    // them: pascald_truly_main_ov13b10 (0x560d43) and hi556 (0x556)
    if (SensorList[0].sensorId != 0x560d43 ||
        strncmp(SensorList[0].drvName, "pascald_truly_main_ov13b10",
                sizeof(SensorList[0].drvName)) != 0 ||
        SensorLis_RIOD[0].sensorId != 0x556) {
        ALOGE("unexpected libcameracustom.so sensor lists (0x%x %.32s, 0x%x), not touching them",
              SensorList[0].sensorId, SensorList[0].drvName, SensorLis_RIOD[0].sensorId);
        return;
    }
    fillSensorList(SensorList, kSensorListSlots);
    fillSensorList(SensorLis_RIOD, kSensorListRiodSlots);

    // AfMgr::Start() -> MCUDrv::lensSearch() takes an entry for the sensor
    // only if its LensId is 0 or the lens ID read from the module
    // calibration; 0 accepts any. With it the AF path is active as soon as
    // the sensor is: hal3a opens /dev/MAINAF and sends AFIOC_S_SETDRVNAME
    // "DW9714AF". The kernel answers it with the cereus DW9714 OFILM driver
    // when built with CONFIG_MTK_LENS_CEREUS_DW9714AF; otherwise the generic
    // MTK DW9714AF driver does, whose init sequence and timing differ.
    bool lensFound = false;
    for (size_t i = 0; i < kLensListSlots; i++) {
        LensInitEntry& l = LensList_main[i];
        if (l.sensorId == 0x1241 &&
            strncmp(l.lensDrvName, "DW9714AF", sizeof(l.lensDrvName)) == 0) {
            l.lensId = 0;
            lensFound = true;
        }
    }
    if (!lensFound) ALOGE("no DW9714AF lens entry for sensor 0x1241");

    // PDAF: the R list knows only the Realme sensors; P lists the OV12A10
    // with EPDBUF_PDO (4), which PDMgr::start() needs to turn PDAF on
    size_t pd = 0;
    while (pd < kPDListSlots && PDList_main[pd].sensorId != 0 &&
           PDList_main[pd].sensorId != 0x1241)
        pd++;
    if (pd < kPDListSlots) {
        PDList_main[pd] = {0x1241, 0x4};
    } else {
        ALOGE("PDList_main is full, PDAF stays off for sensor 0x1241");
    }

    ALOGI("registered %zu cereus sensors", sizeof(kSensors) / sizeof(kSensors[0]));
}

}  // namespace

// libcam.hal3a.v3.so calls this in place of PDBufMgr::createInstance (the
// blob fixup renames the import). The R createInstance maps only the Realme
// sensors to their PD buffer classes; R also has the OV12A10 class, which
// does what the P cereus one did.
extern "C" PDBufMgr* _ZN8PDBufMgr14cereusInstanceER12SPDProfile_t(SPDProfile_t& profile) {
    const uint32_t sensorId = reinterpret_cast<const uint32_t*>(&profile)[1];
    if (sensorId != 0x1241) return rCreateInstance(profile);

    PDBufMgr* mgr = ov12a10GetInstance();
    if (mgr == nullptr) return nullptr;
    // vtable slot 0: bool IsSupport(SPDProfile_t&)
    using IsSupport = int (*)(PDBufMgr*, SPDProfile_t&);
    IsSupport isSupport = (*reinterpret_cast<IsSupport**>(mgr))[0];
    return isSupport(mgr, profile) ? mgr : nullptr;
}
