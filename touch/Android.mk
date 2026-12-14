# SPDX-License-Identifier: GPL-2.0-only
LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_DEVICE),f21pro)
# The Android clang package lacks the SPARC backend. Use host LLVM here.
f21_gsl_dir := $(call intermediates-dir-for,PACKAGING,f21_gsl3680)
f21_gsl_program := $(f21_gsl_dir)/stock-gsl3680.records-le.bin
f21_gsl_profile := $(f21_gsl_dir)/stock-gsl3680.config-le.bin

$(f21_gsl_program): .KATI_IMPLICIT_OUTPUTS := $(f21_gsl_profile)
$(f21_gsl_program): $(LOCAL_PATH)/build.py $(LOCAL_PATH)/touch.S \
        $(addprefix $(LOCAL_PATH)/,defaults.py layout.py metadata.py pages.py panel.py routines.py tuning.py)
	@echo "Assembling F21 GSL3680 firmware"
	$(hide) PATH=/usr/bin:$$PATH python3 -B $< $(dir $@)

include $(CLEAR_VARS)
LOCAL_MODULE := stock-gsl3680.records-le.bin
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_PATH := $(TARGET_RECOVERY_ROOT_OUT)/lib/firmware
LOCAL_PREBUILT_MODULE_FILE := $(f21_gsl_program)
include $(BUILD_PREBUILT)

include $(CLEAR_VARS)
LOCAL_MODULE := stock-gsl3680.config-le.bin
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_PATH := $(TARGET_RECOVERY_ROOT_OUT)/lib/firmware
LOCAL_PREBUILT_MODULE_FILE := $(f21_gsl_profile)
include $(BUILD_PREBUILT)
endif
