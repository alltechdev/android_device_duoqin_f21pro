# SPDX-License-Identifier: Apache-2.0

$(call inherit-product, device/duoqin/f21pro/device.mk)

# Generate the LineageOS boot animation at panel resolution.
TARGET_SCREEN_WIDTH := 480
TARGET_SCREEN_HEIGHT := 640

$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

PRODUCT_NAME := lineage_f21pro
PRODUCT_DEVICE := f21pro
PRODUCT_BRAND := Qin
PRODUCT_MANUFACTURER := DuoQin
PRODUCT_MODEL := F21 Pro

# Opt in to the update channel and markers for the selected edition.
ifeq ($(F21_OTA_EDITION),vanilla)
PRODUCT_PRODUCT_PROPERTIES += lineage.updater.uri=https://alltechdev.github.io/f21_lineage_builds/ota/vanilla.json
PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/rootdir/f21-ota-edition.vanilla:$(TARGET_COPY_OUT_SYSTEM)/etc/f21-ota-edition \
    device/duoqin/f21pro/rootdir/f21-ota-edition.vanilla:$(TARGET_COPY_OUT_RECOVERY)/root/system/etc/f21-ota-edition
else ifeq ($(F21_OTA_EDITION),gapps)
PRODUCT_PRODUCT_PROPERTIES += lineage.updater.uri=https://alltechdev.github.io/f21_lineage_builds/ota/gapps.json
PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/rootdir/f21-ota-edition.gapps:$(TARGET_COPY_OUT_SYSTEM)/etc/f21-ota-edition \
    device/duoqin/f21pro/rootdir/f21-ota-edition.gapps:$(TARGET_COPY_OUT_RECOVERY)/root/system/etc/f21-ota-edition
endif

# Keep authenticated ADB available during userdebug bring-up.
ifeq ($(TARGET_BUILD_VARIANT),userdebug)
# Soong treats any nonempty value, including false, as true.
PRODUCT_NOT_DEBUGGABLE_IN_USERDEBUG :=
endif
