# SPDX-License-Identifier: Apache-2.0
# Inherit with the WMT transport once stpbt is available at driver.ready.
# The generated vendor makefile installs the MediaTek HCI service and libraries.
PRODUCT_PACKAGES += f21-bluetooth-hci.xml
PRODUCT_COPY_FILES += \
    device/duoqin/f21pro/bluetooth/init.f21.bluetooth.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.f21.bluetooth.rc \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml
