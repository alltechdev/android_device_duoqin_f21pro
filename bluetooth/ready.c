// SPDX-License-Identifier: Apache-2.0
#define LOG_TAG "F21BtReady"
#include <errno.h>
#include <limits.h>
#include <log/log.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <unistd.h>

// The vendor audio HAL needs the connectivity chip ID before selecting
// its SCO configuration. Publish boot readiness only for the fitted HCI.
int main(void) {
    const char *path = "/sys/class/bluetooth/hci0/device/driver";
    char driver[PATH_MAX];

    // Run independently of init so late platform registration cannot stall boot.
    for (int attempt = 0; !realpath(path, driver); ++attempt) {
        if (errno != ENOENT || attempt >= 40) {
            ALOGE("Cannot resolve HCI driver: %s", strerror(errno));
            return EXIT_FAILURE;
        }
        usleep(50000);
    }
    if (strcmp(driver, "/sys/bus/platform/drivers/btmt6761") != 0) {
        ALOGE("Unexpected HCI driver: %s", driver);
        return EXIT_FAILURE;
    }
    if (__system_property_set("vendor.connsys.driver.ready", "yes") != 0) {
        ALOGE("Failed to publish connectivity readiness");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
