# SPDX-License-Identifier: Apache-2.0

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

PRODUCT_SHIPPING_API_LEVEL := 30

# API 30 selects schedtune. Restore Android 17's CPU profiles on ACK 6.18.
PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/rootdir/task_profiles.json:$(TARGET_COPY_OUT_VENDOR)/etc/task_profiles.json

PRODUCT_USE_DYNAMIC_PARTITIONS := true
AB_OTA_PARTITIONS := boot product system vendor vbmeta vbmeta_system vbmeta_vendor

# The stock v2 boot image carries the ramdisk. The scatter leaves vendor_boot empty.
$(call inherit-product, $(SRC_TARGET_DIR)/product/virtual_ab_ota/launch.mk)

DEVICE_PACKAGE_OVERLAYS += device/duoqin/f21pro/overlay
PRODUCT_PACKAGES += F21PowerProfileOverlay

PRODUCT_VENDOR_PROPERTIES += ro.sf.lcd_density=208

# Supply a graphic buffer source for surface encoders when Codec2 omits it.
PRODUCT_SYSTEM_PROPERTIES += debug.stagefright.c2inputsurface=-1

# Use Android's RAM-relative zram size without a flash backing device.
PRODUCT_VENDOR_PROPERTIES += mmd.zram.enabled=true

# Recovery and normal boot share the v2 ramdisk.
$(call inherit-product, $(SRC_TARGET_DIR)/product/developer_gsi_keys.mk)

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.accessory.xml \
    device/duoqin/f21pro/rootdir/init.mt6761.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.mt6761.rc \
    device/duoqin/f21pro/keylayout/mtk-kpd.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/mtk-kpd.kl \
    device/duoqin/f21pro/keylayout/odm_gpio-keys.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/odm_gpio-keys.kl \
    device/duoqin/f21pro/rootdir/fstab.mt6761:$(TARGET_COPY_OUT_RECOVERY)/root/first_stage_ramdisk/fstab.mt6761 \
    device/duoqin/f21pro/rootdir/fstab.mt6761:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.mt6761

# The built-in touch driver requests both files before the first-stage root switch.
PRODUCT_PACKAGES += stock-gsl3680.records-le.bin stock-gsl3680.config-le.bin
PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.faketouch.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.faketouch.xml

# Android uses the kernel HCI user channel for the MT6761 STP controller.
PRODUCT_PACKAGES += android.hardware.bluetooth-service.default f21-bt-ready
PRODUCT_VENDOR_PROPERTIES += \
    bluetooth.profile.a2dp.source.enabled=true \
    bluetooth.profile.avrcp.target.enabled=true \
    bluetooth.profile.hfp.ag.enabled=true \
    bluetooth.profile.opp.enabled=true
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml

PRODUCT_PACKAGES += TT9

PRODUCT_PACKAGES += F21WifiOverlay f21-wifi-nvram wpa_supplicant f21-wpa_supplicant.conf
PRODUCT_PACKAGES += hostapd
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.wifi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.xml

# cfg80211 loads the signed database before vendor is mounted.
PRODUCT_COPY_FILES += \
    external/wireless-regdb/regulatory.db:$(TARGET_COPY_OUT_RECOVERY)/root/lib/firmware/regulatory.db \
    external/wireless-regdb/regulatory.db.p7s:$(TARGET_COPY_OUT_RECOVERY)/root/lib/firmware/regulatory.db.p7s

# Discover the KMS display independently of PowerVR probe order.
PRODUCT_PACKAGES += \
    android.hardware.composer.hwc3-service.drm \
    android.hardware.graphics.mapper@4.0-impl-mediatek \
    libf21_ion
PRODUCT_VENDOR_PROPERTIES += \
    ro.opengles.version=196610 \
    ro.hardware.egl=mtk \
    ro.hardware.gralloc=rogue \
    ro.hardware.vulkan=mt6761
PRODUCT_COPY_FILES += device/duoqin/f21pro/graphics/f21-allocator.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/f21-allocator.rc

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.vulkan.level-0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.level-0.xml \
    frameworks/native/data/etc/android.hardware.vulkan.version-1_1.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.version-1_1.xml \
    frameworks/native/data/etc/android.hardware.vulkan.compute-0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.compute-0.xml

# Both lenses have fixed focus. Only the rear camera has a flash.
PRODUCT_PACKAGES += android.hardware.camera.provider-service.f21pro
PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/camera/media_profiles_V1_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml \
    frameworks/native/data/etc/android.hardware.camera.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.front.xml \
    device/duoqin/f21pro/camera/android.hardware.camera.flash.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.flash.xml

PRODUCT_PACKAGES += android.hardware.ir-service.f21pro
PRODUCT_PACKAGES += android.hardware.vibrator-service.f21pro
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.consumerir.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.consumerir.xml \
    device/duoqin/f21pro/rootdir/ueventd.rc:$(TARGET_COPY_OUT_VENDOR)/etc/ueventd.rc

# The MT6371 exposes a native backlight class device with an 11-bit dimmer.
$(call soong_config_set_bool,lineagelight,scan_for_backlight_devices,true)
PRODUCT_PACKAGES += android.hardware.light-service.lineage
PRODUCT_COPY_FILES += device/duoqin/f21pro/rootdir/init.f21.lights.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.f21.lights.rc

$(call inherit-product, vendor/duoqin/f21pro/f21pro-vendor.mk)

# Fusion RIL and its radio extensions share the vendor Binder driver.
PRODUCT_PACKAGES += vndservicemanager

# The F21 USA image uses software Keymaster 4.0 and Gatekeeper 1.0.
PRODUCT_PACKAGES += \
    android.hardware.keymaster@4.0-service \
    android.hardware.gatekeeper@1.0-service.software

# AOSP BatteryMonitor reads the MT6357 gauge and MT6370 USB supplies.
PRODUCT_PACKAGES += android.hardware.health-service.f21pro
PRODUCT_PACKAGES += android.hardware.thermal-service.f21pro

PRODUCT_PACKAGES += android.hardware.sensors-service.multihal sensors.f21pro
PRODUCT_COPY_FILES += device/duoqin/f21pro/sensors/hals.conf:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/hals.conf
PRODUCT_COPY_FILES += device/duoqin/f21pro/sensors/availability.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/f21-sensor-availability.xml
PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.sensor.light.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.light.xml
PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.sensor.proximity.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.proximity.xml

$(call inherit-product, device/duoqin/f21pro/audio/audio.mk)
$(call inherit-product, frameworks/av/drm/mediadrm/plugins/clearkey/service.mk)

PRODUCT_SOONG_NAMESPACES += hardware/lineage/interfaces/power-libperfmgr
PRODUCT_PACKAGES += android.hardware.power-service.lineage-libperfmgr
PRODUCT_COPY_FILES += device/duoqin/f21pro/powerhint.json:$(TARGET_COPY_OUT_VENDOR)/etc/powerhint.json

# Qin F21 Pro USA 6.1.3 vendor/build.prop.
PRODUCT_VENDOR_PROPERTIES += \
    dalvik.vm.heapgrowthlimit=256m \
    dalvik.vm.heapsize=512m

# Android 17 includes calling, messaging, data and subscription in the GSM file.
PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.telephony.gsm.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.gsm.xml
PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.telephony.ims.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.ims.xml
PRODUCT_PACKAGES += F21ImsService
PRODUCT_COPY_FILES += device/duoqin/f21pro/radio/ims/privapp-permissions-com.mediatek.ims.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/permissions/privapp-permissions-com.mediatek.ims.xml

# F21 USA 6.1.3 modem selection and single-SIM configuration.
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_md1_support=9
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_md_sbp_custom_value=0
PRODUCT_VENDOR_PROPERTIES += persist.vendor.radio.mtk_dsbp_support=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_protocol1_rat_config=Lf/Lt/W/G
# Stock network mode 9 enables LTE, WCDMA and GSM for the sole slot.
PRODUCT_VENDOR_PROPERTIES += ro.telephony.default_network=9
PRODUCT_VENDOR_PROPERTIES += ro.vendor.radio.max.multisim=ss
PRODUCT_VENDOR_PROPERTIES += persist.radio.multisim.config=ss
PRODUCT_VENDOR_PROPERTIES += persist.vendor.radio.msimmode=ss
PRODUCT_VENDOR_PROPERTIES += telephony.active_modems.max_count=1
# Android 17 uses the slot-count property in place of ro.telephony.sim.count.
PRODUCT_VENDOR_PROPERTIES += ro.telephony.sim_slots.count=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_ril_mode=c6m_1rild
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_sim_card_onoff=3
PRODUCT_VENDOR_PROPERTIES += ro.vendor.sim_refresh_reset_by_modem=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_external_sim_only_slots=0
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_single_bin_modem_support=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_data_config=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_ps1_rat=Lf/Lt/W/G
PRODUCT_VENDOR_PROPERTIES += ro.vendor.md_auto_setup_ims=1
PRODUCT_VENDOR_PROPERTIES += persist.vendor.ims_support=1
PRODUCT_VENDOR_PROPERTIES += persist.vendor.mtk_dynamic_ims_switch=1
PRODUCT_VENDOR_PROPERTIES += persist.vendor.mims_support=2
PRODUCT_VENDOR_PROPERTIES += persist.vendor.volte_support=1
PRODUCT_VENDOR_PROPERTIES += persist.vendor.mtk.volte.enable=1
PRODUCT_VENDOR_PROPERTIES += persist.vendor.mtk_ct_volte_support=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_lte_support=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_embms_support=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.mtk_fd_support=1
PRODUCT_VENDOR_PROPERTIES += ro.vendor.sim_me_lock_mode=0
PRODUCT_VENDOR_PROPERTIES += persist.vendor.radio.fd.counter=150
PRODUCT_VENDOR_PROPERTIES += persist.vendor.radio.fd.off.counter=50
PRODUCT_VENDOR_PROPERTIES += persist.vendor.radio.fd.r8.counter=150
PRODUCT_VENDOR_PROPERTIES += persist.vendor.radio.fd.off.r8.counter=50
PRODUCT_VENDOR_PROPERTIES += persist.vendor.mtk_wfc_support=1
# The USA WOD reads the modem property schema independently of the SIM count.
PRODUCT_VENDOR_PROPERTIES += ro.vendor.md_prop_ver=1
PRODUCT_COPY_FILES += device/duoqin/f21pro/radio/init.f21.wfc.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.f21.wfc.rc
PRODUCT_VENDOR_PROPERTIES += persist.vendor.vilte_support=0

# F21 USA satellite positioning and network assistance.
PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/gnss/init.f21.gnss.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.f21.gnss.rc \
    frameworks/native/data/etc/android.hardware.location.gps.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.location.gps.xml

# The stock WMT loader publishes this SoC ID for mnld. The ACK driver
# supports only MT6761 and validates the connectivity IP at startup.
PRODUCT_VENDOR_PROPERTIES += persist.vendor.connsys.chipid=0x6761

# UICC reader backed by the MediaTek SIM1 HAL.
PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.se.omapi.uicc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.se.omapi.uicc.xml
