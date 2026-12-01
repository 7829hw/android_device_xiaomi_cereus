#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: 2016 The CyanogenMod Project
# SPDX-FileCopyrightText: 2017-2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from extract_utils.fixups_blob import (
    blob_fixup,
    blob_fixups_user_type,
)
from extract_utils.fixups_lib import (
    lib_fixups,
    lib_fixups_user_type,
)
from extract_utils.main import (
    ExtractUtils,
    ExtractUtilsModule,
)

namespace_imports = [
    'device/xiaomi/cereus',
    'device/xiaomi/cereus/libshims/camcust',
    'hardware/mediatek',
    'hardware/mediatek/libmtkperf_client',
]


def lib_fixup_vendor_suffix(lib: str, partition: str, *args, **kwargs):
    return f'{lib}_{partition}' if partition == 'vendor' else lib


lib_fixups: lib_fixups_user_type = {
    **lib_fixups,
    # system_ext has its own copy for vtservice
    ('vendor.mediatek.hardware.videotelephony@1.0',): lib_fixup_vendor_suffix,
}

blob_fixups: blob_fixups_user_type = {
    'system_ext/lib64/libimsma.so': blob_fixup()
        .replace_needed('libsink.so', 'libsink-mtk.so'),
    'system_ext/lib64/libsink-mtk.so': blob_fixup()
        .add_needed('libaudioclient_shim.so'),
    (
        'vendor/etc/init/atcid.rc',
        'vendor/etc/init/em_hidl_user.rc',
        'vendor/etc/init/loghidlvendorservice.rc',
        'vendor/etc/init/md_monitor.rc',
        'vendor/etc/init/vendor.mediatek.hardware.log@1.0-service.rc',
    ): blob_fixup()
        # host_init_verifier rejects interfaces it has no HIDL definition for
        .regex_replace(r'(?m)^\s*interface vendor\.mediatek\..*\n', ''),
    'vendor/etc/init/vendor.mediatek.hardware.keymaster_attestation@1.1-service.rc': blob_fixup()
        # Without interface lines this lazy HAL can no longer be started
        # on demand, so start it with its class instead
        .regex_replace(r'(?m)^\s*(interface vendor\.mediatek\.|disabled|oneshot).*\n', '')
        .regex_replace(r'([^\n])\Z', '\\1\n'),
    'vendor/bin/hw/mtkfusionrild': blob_fixup()
        # Bind libbinder/libhidlbase to AOSP libutils instead of the old
        # String16 copies in libmtkutils, which librilfusion loads first
        .add_needed('libutils.so'),
    'vendor/bin/dconfig': blob_fixup()
        # The blobs reserve the Android 9 sizeof(XMLDocument) on the stack
        .replace_needed('libtinyxml2.so', 'libtinyxml2-v34.so'),
    'vendor/lib64/libcam.utils.sensorprovider.so': blob_fixup()
        .add_needed('libshim_sensors.so'),
    (
        'vendor/lib/libnvram.so',
        'vendor/lib/libsysenv.so',
        'vendor/lib64/libnvram.so',
        'vendor/lib64/libsysenv.so',
    ): blob_fixup()
        .add_needed('libshim_base.so'),
    'vendor/etc/init/init.bt_drv.rc': blob_fixup()
        # The 4.19 kernel names the modules after the chip
        .regex_replace('bt_drv.ko', 'bt_drv_6765.ko'),
    'vendor/etc/init/init.fmradio_drv.rc': blob_fixup()
        .regex_replace('fmradio_drv.ko', 'fmradio_drv_mt6631.ko'),
    'vendor/etc/init/lbs_hidl_service.rc': blob_fixup()
        .regex_replace('\r\n', '\n'),
    (
        'vendor/lib/libaudioprimarydevicehalifclient.so',
        'vendor/lib64/libaudioprimarydevicehalifclient.so',
        'vendor/lib64/libspeechparser_vendor.so',
    ): blob_fixup()
        .replace_needed('libmedia_helper.so', 'libmedia_helper-v29.so'),
    (
        'vendor/lib/hw/audio.primary.mt6765.so',
        'vendor/lib64/hw/audio.primary.mt6765.so',
        'vendor/lib64/hw/sound_trigger.primary.mt6765.so',
    ): blob_fixup()
        .replace_needed('libmedia_helper.so', 'libmedia_helper-v29.so')
        .remove_needed('android.hardware.bluetooth.a2dp@1.0.so'),
    'vendor/lib64/libcam.halsensor.so': blob_fixup()
        # The Realme sensor list knows only the Oplus pascal sensors; the
        # shim puts the cereus ones in and exports their static metadata
        .add_needed('libcamcust_cereus.so'),
    'vendor/lib64/libcam.hal3a.v3.so': blob_fixup()
        .binary_regex_replace(b'_ZN8PDBufMgr14createInstanceER12SPDProfile_t',
                              b'_ZN8PDBufMgr14cereusInstanceER12SPDProfile_t')
        .add_needed('libcamcust_cereus.so'),
    'vendor/lib64/libfeatureiodrv_mem.so': blob_fixup()
        # CamCalDrv gets module calibration only through GetCameraCalData();
        # the Realme layouts cannot match the cereus modules, so take it
        # from the shim, which parses them and passes the rest on
        .binary_regex_replace(b'_Z16GetCameraCalDatajPj', b'_Z16GetCereusCalDatajPj')
        .add_needed('libcamcust_cereus.so'),
    'vendor/lib64/libmtkcam_stdutils.so': blob_fixup()
        .add_needed('libshim_propertymap.so'),
    (
        'vendor/lib64/lib_bsscore.so',
        'vendor/lib64/libcam.feature_utils.so',
        'vendor/lib64/libcam.iopipe.so',
        'vendor/lib64/libfeature.face.so',
        'vendor/lib64/libfeature.vsdof.hal.so',
        'vendor/lib64/libimageio_plat_drv.so',
        'vendor/lib64/libmtkcam_3rdparty.mtk.so',
        'vendor/lib64/libmtkcam_3rdparty.so',
        'vendor/lib64/libmtkcam.featurepipe.capture.so',
        'vendor/lib64/libmtkcam.featurepipe.depthmap.so',
        'vendor/lib64/libmtkcam.featurepipe.streaming.so',
        'vendor/lib64/libmtkcam.featurepipe.vsdof_util.so',
        'vendor/lib64/libmtkcam_hwnode.so',
    ): blob_fixup()
        # The R camera stack needs the R libdpframework (DpIspStream layout)
        .replace_needed('libdpframework.so', 'libdpframework_r.so'),
    'vendor/lib64/libJpgEncPipe.so': blob_fixup()
        # Lock the video codec block as the JPEG encoder (VCODEC driver type
        # 23 in this kernel) rather than 25, the HEVC decoder, which routes
        # the shared VCODEC_SEL away from the JPEG encoder
        .binary_regex_replace(b'\x35\x03\x80\x52', b'\xf5\x02\x80\x52')
        .binary_regex_replace(b'\x36\x03\x80\x52', b'\xf6\x02\x80\x52'),
    'vendor/lib64/libmtkcam_featurepolicy.so': blob_fixup()
        # The Realme HAL asks the Oplus ORMS client for scene hints and
        # null-checks it; drop the odm libraries for a stub that returns null
        .remove_needed('libormshalclient.so')
        .remove_needed('vendor.oplus.hardware.orms@1.0.so')
        .add_needed('libshim_orms.so'),
    'vendor/lib64/hw/vendor.mediatek.hardware.mms@1.6-impl.so': blob_fixup()
        # It allocates the Motorola JpgEncHal (0x1c0 bytes); the Realme
        # libJpgEncPipe that the camera HAL needs has a different object
        .replace_needed('libJpgEncPipe.so', 'libJpgEncPipe_mms.so'),
}  # fmt: skip

module = ExtractUtilsModule(
    'cereus',
    'xiaomi',
    namespace_imports=namespace_imports,
    blob_fixups=blob_fixups,
    lib_fixups=lib_fixups,
    add_firmware_proprietary_file=False,
)

if __name__ == '__main__':
    utils = ExtractUtils.device(module)
    utils.run()
