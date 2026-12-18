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

# Keep authenticated ADB available during userdebug bring-up.
ifeq ($(TARGET_BUILD_VARIANT),userdebug)
# Soong treats any nonempty value, including false, as true.
PRODUCT_NOT_DEBUGGABLE_IN_USERDEBUG :=
endif
