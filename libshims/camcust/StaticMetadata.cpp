/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Static metadata for the cereus sensors, looked up by libcam.halsensor
 * with dlsym("constructCustStaticMetadata_<KIND>_<driver macro>").
 *
 * Generated, do not edit by hand. Every function repeats, entry by entry,
 * the IMetadata updates of the function with the same name in the cereus
 * Android 9 libcam.halsensor.so (lib64, from the stock P vendor), which were
 * recovered from its disassembly. The aux sensor exports carry its shorter
 * 4.19 driver name (CEREUS_S5K5E8YXAUX_MIPI_RAW) and the content of the P
 * CEREUS_S5K5E8YXAUX_OFILM_MIPI_RAW functions.
 *
 * The only hand-written entries are the ones marked "not from P" below;
 * carry them over when the file is generated again.
 */

#include "IMetadata.h"

using cereus::camcust::addEntry;
using NSCam::IMetadata;
using NSCam::MRational;
using NSCam::MRect;
using NSCam::MSize;

extern "C" int
constructCustStaticMetadata_COMMON_SENSOR_SENSOR_DRVNAME_CEREUS_OV12A10_OFILM_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<int>(meta, 0xe000c, {0, 0, 0, 0})
        && addEntry<MRect>(meta, 0xf0000, {{{0, 0}, {4096, 3072}}})
        && addEntry<int>(meta, 0xf000a, {0, 0, 4096, 3072})
        && addEntry<int>(meta, 0xf0001, {100, 6400})
        && addEntry<unsigned char>(meta, 0xf0002, {0})
        && addEntry<long>(meta, 0xf0003, {100000L, 400000000L})
        && addEntry<long>(meta, 0xf0004, {400000000L})
        && addEntry<float>(meta, 0xf0005, {4.71f, 3.49f})
        && addEntry<MSize>(meta, 0xf0006, {{4096, 3072}})
        && addEntry<int>(meta, 0xf0007, {1023})
        && addEntry<unsigned char>(meta, 0xf0008, {0})
        && addEntry<int>(meta, 0xe000d, {240})
        && addEntry<MRational>(meta, 0xe000b, {{42, 256}})
        && addEntry<int>(meta, 0xf000b, {90})
        && addEntry<int>(meta, 0xe000f, {1, 2, 1})
        && addEntry<int>(meta, 0xe0019, {0});
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_LENS_SENSOR_DRVNAME_CEREUS_OV12A10_OFILM_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<float>(meta, 0x90000, {2.2f})
        && addEntry<float>(meta, 0x90001, {0.0f})
        && addEntry<float>(meta, 0x90002, {3.82f})
        && addEntry<unsigned char>(meta, 0x90003, {0})
        && addEntry<float>(meta, 0x90004, {0.33333334f})
        && addEntry<float>(meta, 0x90005, {20.0f})
        && addEntry<unsigned char>(meta, 0x90007, {0})
        && addEntry<MSize>(meta, 0x90006, {{1, 1}});
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_MODULE_SENSOR_DRVNAME_CEREUS_OV12A10_OFILM_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // Not from P: ANDROID_CONTROL_AF_AVAILABLE_MODES = OFF, AUTO, MACRO,
    // CONTINUOUS_VIDEO, CONTINUOUS_PICTURE. The P content leaves it to the
    // R default (COMMON_CONTROL_AF_COMMON, {OFF}). R
    // HalSensorList::buildStaticInfo() writes the same list, together with
    // ANDROID_CONTROL_MAX_REGIONS = {1, 1, 1}, after all the custom
    // functions whenever ANDROID_LENS_INFO_MINIMUM_FOCUS_DISTANCE is not 0
    // (it is 20 diopters in the LENS export), so this entry only makes that
    // explicit; it does not change what the framework sees.
    // clang-format off
    return addEntry<unsigned char>(meta, 0x10017, {0, 1, 2, 3, 4})
        && addEntry<unsigned char>(meta, 0x10019,
            {
                1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18
            })
        && addEntry<unsigned char>(meta, 0x1001d,
            {
                0, 1, 4, 2, 1, 4, 2, 1, 4, 1, 5, 4, 2, 1, 4, 2, 1, 4, 2, 1, 1, 2, 5, 4, 2, 5, 4, 1,
                5, 4, 2, 1, 4, 1, 5, 1, 2, 1, 1, 2, 1, 4, 2, 2, 4, 1, 1, 4, 1, 1, 1
            });
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_MOD_OVERWRITE_SENSOR_DRVNAME_CEREUS_OV12A10_OFILM_MIPI_RAW(
        IMetadata& /*meta*/, const void* /*info*/) {
    return 1;
}

extern "C" int
constructCustStaticMetadata_COMMON_SENSOR_SENSOR_DRVNAME_CACTUS_S5K5E8YX_OFILM_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<int>(meta, 0xe000c, {0, 0, 0, 0})
        && addEntry<int>(meta, 0xf0001, {100, 1600})
        && addEntry<long>(meta, 0xf0003, {100000L, 400000000L})
        && addEntry<long>(meta, 0xf0004, {400000000L})
        && addEntry<float>(meta, 0xf0005, {5.64f, 4.23f})
        && addEntry<int>(meta, 0xf0007, {1023})
        && addEntry<unsigned char>(meta, 0xf0008, {0})
        && addEntry<int>(meta, 0xe000d, {240})
        && addEntry<MRational>(meta, 0xe000b, {{42, 256}})
        && addEntry<int>(meta, 0xf000b, {90})
        && addEntry<int>(meta, 0xe000f, {1, 2, 1})
        && addEntry<int>(meta, 0xe0019, {0});
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_LENS_SENSOR_DRVNAME_CACTUS_S5K5E8YX_OFILM_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<float>(meta, 0x90000, {2.0f})
        && addEntry<float>(meta, 0x90001, {0.0f})
        && addEntry<float>(meta, 0x90002, {2.64f})
        && addEntry<unsigned char>(meta, 0x90003, {0})
        && addEntry<float>(meta, 0x90004, {0.0f})
        && addEntry<float>(meta, 0x90005, {0.0f})
        && addEntry<unsigned char>(meta, 0x90007, {0})
        && addEntry<MSize>(meta, 0x90006, {{1, 1}});
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_MODULE_SENSOR_DRVNAME_CACTUS_S5K5E8YX_OFILM_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<unsigned char>(meta, 0x10019,
            {
                1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18
            })
        && addEntry<unsigned char>(meta, 0x1001d,
            {
                0, 1, 0, 1, 1, 0, 1, 1, 0, 1, 5, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 5, 0, 1, 5, 0, 1,
                5, 0, 1, 1, 0, 1, 5, 0, 1, 1, 0, 1, 1, 0, 1, 2, 0, 1, 1, 0, 1, 1, 0
            });
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_MOD_OVERWRITE_SENSOR_DRVNAME_CACTUS_S5K5E8YX_OFILM_MIPI_RAW(
        IMetadata& /*meta*/, const void* /*info*/) {
    return 1;
}

extern "C" int constructCustStaticMetadata_COMMON_SENSOR_SENSOR_DRVNAME_CEREUS_S5K5E8YXAUX_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<int>(meta, 0xe000c, {0, 0, 0, 0})
        && addEntry<int>(meta, 0xf0001, {100, 1600})
        && addEntry<long>(meta, 0xf0003, {100000L, 400000000L})
        && addEntry<long>(meta, 0xf0004, {400000000L})
        && addEntry<float>(meta, 0xf0005, {5.64f, 4.23f})
        && addEntry<int>(meta, 0xf0007, {1023})
        && addEntry<unsigned char>(meta, 0xf0008, {0})
        && addEntry<int>(meta, 0xe000d, {240})
        && addEntry<MRational>(meta, 0xe000b, {{42, 256}})
        && addEntry<int>(meta, 0xf000b, {90})
        && addEntry<int>(meta, 0xe000f, {1, 2, 1})
        && addEntry<int>(meta, 0xe0019, {0});
    // clang-format on
}

extern "C" int constructCustStaticMetadata_PLATFORM_LENS_SENSOR_DRVNAME_CEREUS_S5K5E8YXAUX_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<float>(meta, 0x90000, {2.2f})
        && addEntry<float>(meta, 0x90001, {0.0f})
        && addEntry<float>(meta, 0x90002, {2.19f})
        && addEntry<unsigned char>(meta, 0x90003, {0})
        && addEntry<float>(meta, 0x90004, {0.0f})
        && addEntry<float>(meta, 0x90005, {0.0f})
        && addEntry<unsigned char>(meta, 0x90007, {0})
        && addEntry<MSize>(meta, 0x90006, {{1, 1}});
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_MODULE_SENSOR_DRVNAME_CEREUS_S5K5E8YXAUX_MIPI_RAW(
        IMetadata& meta, const void* /*info*/) {
    // clang-format off
    return addEntry<unsigned char>(meta, 0x10019,
            {
                1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18
            })
        && addEntry<unsigned char>(meta, 0x1001d,
            {
                0, 1, 0, 2, 1, 0, 2, 1, 0, 1, 5, 0, 2, 1, 0, 2, 1, 0, 2, 1, 0, 2, 5, 0, 2, 5, 0, 1,
                5, 0, 2, 1, 0, 1, 5, 0, 2, 1, 0, 2, 1, 0, 2, 2, 0, 1, 1, 0, 1, 1, 0
            });
    // clang-format on
}

extern "C" int
constructCustStaticMetadata_PLATFORM_MOD_OVERWRITE_SENSOR_DRVNAME_CEREUS_S5K5E8YXAUX_MIPI_RAW(
        IMetadata& /*meta*/, const void* /*info*/) {
    return 1;
}
