# SPDX-License-Identifier: Apache-2.0

# F21 USA uses a 32-bit primary HAL behind the HIDL 6.0 factories.
PRODUCT_PACKAGES += \
    android.hardware.audio.service \
    android.hardware.audio@6.0-impl \
    android.hardware.audio.effect@6.0-impl \
    audio.bluetooth.default \
    android.hardware.bluetooth.audio-impl:32 \
    audio.r_submix.default \
    audio.usb.default \
    libbundlewrapper \
    libdownmix \
    libdynproc \
    libldnhncr \
    libreverbwrapper \
    libvisualizer \
    libxml2.vendor:32

PRODUCT_VENDOR_PROPERTIES += ro.hardware.audio.primary=mt6761

PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/audio/init.f21.audio.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.f21.audio.rc
