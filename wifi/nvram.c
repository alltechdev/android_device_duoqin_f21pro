// SPDX-License-Identifier: Apache-2.0
/* Pass the per-unit F21 WIFI record to CONSYS once, without copying it to disk. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static int read_record(int fd, unsigned char *record)
{
    struct stat st;
    if (fstat(fd, &st) < 0)
        return -1;
    if (!S_ISREG(st.st_mode) || (st.st_size != 2048 && st.st_size != 2050)) {
        errno = EINVAL;
        return -1;
    }

    int done = 0;
    while (done < st.st_size) {
        ssize_t n = read(fd, record + done, st.st_size - done);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (!n)
                errno = EIO;
            return -1;
        }
        done += n;
    }
    return done;
}

int main(void)
{
    unsigned char record[2050];
    int fd = open("/mnt/vendor/nvdata/APCFG/APRDEB/WIFI", O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) {
        perror("open WIFI record");
        return 1;
    }
    int size = read_record(fd, record);
    if (size < 0) {
        perror("read WIFI record");
        close(fd);
        return 1;
    }
    close(fd);

    fd = open("/sys/devices/platform/18002000.consys/wlan_nvram",
              O_WRONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) {
        perror("open CONSYS");
        return 1;
    }
    ssize_t n;
    do {
        n = write(fd, record, size);
    } while (n < 0 && errno == EINTR);
    if (n != size) {
        if (n >= 0)
            errno = EIO;
        perror("submit WIFI record");
    }
    close(fd);
    return n == size ? 0 : 1;
}
