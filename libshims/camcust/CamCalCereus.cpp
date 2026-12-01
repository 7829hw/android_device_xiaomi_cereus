/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Factory calibration of the cereus camera modules for the Realme RMX2185
 * (R) camera HAL.
 *
 * CamCalDrv (libfeatureiodrv_mem.so) asks libcameracustom.so for module
 * calibration through GetCameraCalData() only. The Realme library picks a
 * layout from a header ID that it computes from the module data, and none
 * of its layouts can match the cereus modules: their data comes back
 * unparsed and 3A runs without AWB, shading, PDAF and AF calibration.
 *
 * The blob fixup of libfeatureiodrv_mem.so renames that import to
 * GetCereusCalData(), defined here. For the cereus OV12A10 and S5K5E8YX
 * front modules it reads the module data from /dev/CAM_CAL_DRV, checks it
 * the way the kernel does (flag byte and modulo-255 checksum of each
 * block, since the driver falls back to an unchecked I2C read when the
 * sensor driver could not register checked data) and fills the result the
 * way the cereus Android 9 libcameracustom.so did. Every other request is
 * passed on to the Realme library.
 *
 * The output offsets are those of the MTK CAM_CAL_DATA_STRUCT that both the
 * Android 9 and the Realme libraries fill. No calibration value is logged.
 */

#define LOG_TAG "CamCalCereus"

#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <mutex>
#include <vector>

#include <log/log.h>

uint32_t GetCameraCalData(uint32_t sensorId, uint32_t* data);  // libcameracustom.so

namespace {

constexpr uint32_t kOv12a10 = 0x1241;     // main, OFILM, EEPROM
constexpr uint32_t kS5k5e8Front = 0x5e80;  // front, OFILM, sensor OTP

constexpr uint8_t kVendorOfilm = 0x07;

// struct stCAM_CAL_INFO_STRUCT of the MTK cam_cal driver
struct CamCalInfo {
    uint32_t offset;
    uint32_t length;
    uint32_t sensorId;
    uint32_t deviceId;
    uint8_t* buffer;
};
constexpr unsigned long kCamCalRead = _IOWR('i', 5, CamCalInfo);  // CAM_CALIOC_G_READ

// Error bits that CamCalDrv expects per command, as in both libraries
constexpr uint32_t kErr[] = {0x1, 0x10, 0x100, 0x1000, 0x10000, 0x100000, 0x200000, 0x400000};
enum Cmd { kVersion, kPartNo, kShading, k3AGain, kPdaf, kStereo, kDump, kLensId };

// CAM_CAL_DATA_STRUCT
constexpr size_t kOffCommand = 0x00;
constexpr size_t kOffDataVer = 0x04;
constexpr size_t kOffSensorId = 0x20;
constexpr size_t kOffDeviceId = 0x24;
constexpr size_t kOffLscMtkType = 0x28;  // u32
constexpr size_t kOffLscVer = 0x2c;      // u8
constexpr size_t kOffLscSlimType = 0x2d;  // u8
constexpr size_t kOffLscSize = 0x2e;     // u16
constexpr size_t kOffLscData = 0x30;
constexpr size_t kOff2A = 0x874;         // 2A block, 0xb0 bytes
constexpr size_t kOff2AVer = 0x874;      // u8
constexpr size_t kOff2ABitEn = 0x875;    // u8: 1 AWB, 2 AF
constexpr size_t kOffAfInf = 0x878;      // u16
constexpr size_t kOffAfMacro = 0x87a;    // u16
constexpr size_t kOffGoldenR = 0x888;    // u32 x3: golden R, G, B gain
constexpr size_t kOffUnitR = 0x894;      // u32 x3: unit R, G, B gain
constexpr size_t kOffPdafSize = 0x19bc;  // u32
constexpr size_t kOffPdafData = 0x19c0;

constexpr uint32_t kDataVer = 2;
constexpr uint32_t kUnity = 512;

struct Block {
    const char* name;
    uint32_t flag, start, end, checksum;
};

struct Module {
    uint32_t sensorId;
    uint32_t length;
    const Block* blocks;
    size_t nBlocks;
};

// Cereus Android 9 sensor drivers (cereus_ov12a10_ofilm_mipiraw_Sensor.c,
// cereus_s5k5e8yx_ofilm_mipiraw_Sensor.c); a block whose flag is its start
// has no flag byte
constexpr Block kOv12a10Blocks[] = {
        {"module", 0x0000, 0x0001, 0x0023, 0x0024},
        {"af", 0x0042, 0x0043, 0x0051, 0x0052},
        {"awb", 0x0056, 0x0057, 0x0069, 0x006a},
        {"lsc", 0x0082, 0x0083, 0x07d2, 0x07d3},
        {"pdaf", 0x0e72, 0x0e73, 0x13cf, 0x13d0},
};
enum { kBModule, kBAf, kBAwb, kBLsc, kBPdaf };

constexpr Block kS5k5e8Blocks[] = {
        {"module", 0x0000, 0x0000, 0x0017, 0x0018},
};

constexpr Module kModules[] = {
        {kOv12a10, 0x1bf6, kOv12a10Blocks, 5},
        {kS5k5e8Front, 386, kS5k5e8Blocks, 1},
};

struct Data {
    bool read = false;
    std::vector<uint8_t> bytes;
    uint32_t valid = 0;  // bit per block
};

std::mutex gLock;
Data gData[2];

template <typename T>
void put(uint32_t* data, size_t off, T v) {
    memcpy(reinterpret_cast<uint8_t*>(data) + off, &v, sizeof(v));
}

uint8_t* at(uint32_t* data, size_t off) {
    return reinterpret_cast<uint8_t*>(data) + off;
}

uint16_t be16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] << 8 | p[1]);
}

bool checkBlock(const std::vector<uint8_t>& b, const Block& k) {
    if (k.flag != k.start && b[k.flag] != 0x01) return false;
    uint32_t sum = 0;
    for (uint32_t i = k.start; i <= k.end; i++) sum += b[i];
    return sum % 0xff + 1 == b[k.checksum];
}

const Data& load(size_t m, uint32_t deviceId) {
    Data& d = gData[m];
    if (d.read) return d;

    const Module& mod = kModules[m];
    std::vector<uint8_t> buf(mod.length);
    int fd = open("/dev/CAM_CAL_DRV", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        ALOGE("sensor 0x%x: cannot open /dev/CAM_CAL_DRV", mod.sensorId);
        return d;
    }
    CamCalInfo info = {0, mod.length, mod.sensorId, deviceId, buf.data()};
    int ret = ioctl(fd, kCamCalRead, &info);
    close(fd);
    if (ret != static_cast<int>(mod.length)) {
        ALOGE("sensor 0x%x: reading %u bytes of module data returned %d", mod.sensorId,
              mod.length, ret);
        return d;
    }
    // the data does not change; keep the result, also a failed check
    d.read = true;
    if (buf[1] != kVendorOfilm) {
        ALOGE("sensor 0x%x: not an OFILM module", mod.sensorId);
        return d;
    }
    for (size_t i = 0; i < mod.nBlocks; i++) {
        if (checkBlock(buf, mod.blocks[i]))
            d.valid |= 1u << i;
        else
            ALOGE("sensor 0x%x: %s calibration fails its check", mod.sensorId,
                  mod.blocks[i].name);
    }
    ALOGI("sensor 0x%x: module data read, valid blocks 0x%x", mod.sensorId, d.valid);
    d.bytes = std::move(buf);
    return d;
}

uint32_t gain(uint32_t g, uint32_t c) {
    return static_cast<uint32_t>(static_cast<double>(g) / c * kUnity);
}

uint32_t ov12a10(uint32_t cmd, uint32_t* data, const Data& d) {
    const uint8_t* b = d.bytes.data();
    switch (cmd) {
        case kShading: {
            if (!(d.valid & 1u << kBLsc)) break;
            // the LSC table follows a 4-byte header at the block start
            constexpr uint32_t kStart = 0x87, kSize = 0x74c;
            put<uint32_t>(data, kOffLscMtkType, 0);
            put<uint8_t>(data, kOffLscVer, 2);
            put<uint8_t>(data, kOffLscSlimType, 8);
            put<uint16_t>(data, kOffLscSize, kSize);
            memcpy(at(data, kOffLscData), b + kStart, kSize);
            return 0;
        }
        case k3AGain: {
            memset(at(data, kOff2A), 0, 0xb0);
            put<uint8_t>(data, kOff2AVer, 1);
            uint8_t en = 0;
            if (d.valid & 1u << kBAf) {
                put<uint16_t>(data, kOffAfInf, be16(b + 0x44));
                put<uint16_t>(data, kOffAfMacro, be16(b + 0x46));
                en |= 2;
            }
            if (d.valid & 1u << kBAwb) {
                uint32_t r = be16(b + 0x5a), gr = be16(b + 0x5c), gb = be16(b + 0x5e),
                         bl = be16(b + 0x60);
                if (r && gr && gb && bl) {
                    put<uint32_t>(data, kOffUnitR, gain(gr, r));
                    put<uint32_t>(data, kOffUnitR + 4, kUnity);
                    put<uint32_t>(data, kOffUnitR + 8, gain(gb, bl));
                    // golden module of the cereus Android 9 library:
                    // R 334, Gr 601, Gb 602, B 400
                    put<uint32_t>(data, kOffGoldenR, gain(601, 334));
                    put<uint32_t>(data, kOffGoldenR + 4, kUnity);
                    put<uint32_t>(data, kOffGoldenR + 8, gain(602, 400));
                    en |= 1;
                }
            }
            put<uint8_t>(data, kOff2ABitEn, en);
            if (en) return 0;
            break;
        }
        case kPdaf: {
            if (!(d.valid & 1u << kBPdaf)) break;
            constexpr uint32_t kStart = 0xe74, kSize = 0x55c;
            put<uint32_t>(data, kOffPdafSize, kSize);
            memcpy(at(data, kOffPdafData), b + kStart, kSize);
            return 0;
        }
        default:
            break;
    }
    return cmd < 8 ? kErr[cmd] : 0;
}

uint32_t s5k5e8(uint32_t cmd, uint32_t* data, const Data& d) {
    const uint8_t* b = d.bytes.data();
    if (cmd == k3AGain && (d.valid & 1u)) {
        // unit R, Gr, Gb, B at 0x10, golden at 0x14, one byte each
        if (b[0x10] && b[0x11] && b[0x12] && b[0x13] && b[0x14] && b[0x15] && b[0x16] &&
            b[0x17]) {
            memset(at(data, kOff2A), 0, 0xb0);
            put<uint8_t>(data, kOff2AVer, 1);
            put<uint8_t>(data, kOff2ABitEn, 1);
            put<uint32_t>(data, kOffUnitR, gain(b[0x11], b[0x10]));
            put<uint32_t>(data, kOffUnitR + 4, kUnity);
            put<uint32_t>(data, kOffUnitR + 8, gain(b[0x12], b[0x13]));
            put<uint32_t>(data, kOffGoldenR, gain(b[0x15], b[0x14]));
            put<uint32_t>(data, kOffGoldenR + 4, kUnity);
            put<uint32_t>(data, kOffGoldenR + 8, gain(b[0x16], b[0x17]));
            return 0;
        }
    }
    return cmd < 8 ? kErr[cmd] : 0;
}

}  // namespace

uint32_t GetCereusCalData(uint32_t sensorId, uint32_t* data) {
    size_t m;
    if (sensorId == kOv12a10)
        m = 0;
    else if (sensorId == kS5k5e8Front)
        m = 1;
    else
        return GetCameraCalData(sensorId, data);

    uint32_t cmd, deviceId;
    memcpy(&cmd, at(data, kOffCommand), sizeof(cmd));
    memcpy(&deviceId, at(data, kOffDeviceId), sizeof(deviceId));
    put<uint32_t>(data, kOffSensorId, sensorId);
    put<uint32_t>(data, kOffDataVer, kDataVer);

    std::lock_guard<std::mutex> lock(gLock);
    const Data& d = load(m, deviceId);
    if (!d.valid) return cmd < 8 ? kErr[cmd] : 0;
    return m == 0 ? ov12a10(cmd, data, d) : s5k5e8(cmd, data, d);
}
