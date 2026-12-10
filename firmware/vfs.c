#include "vfs.h"
#include <string.h>

#define MAX_DEVICES 4

struct vfs_device {
    char name[16];
    struct file_ops *ops;
    int is_open;
};

static struct vfs_device devices[MAX_DEVICES];
static int device_count = 0;

void vfs_register(const char *name, struct file_ops *ops) {
    if (device_count < MAX_DEVICES && name && ops) {
        strncpy(devices[device_count].name, name, sizeof(devices[0].name) - 1);
        devices[device_count].name[sizeof(devices[0].name) - 1] = '\0';
        devices[device_count].ops = ops;
        devices[device_count].is_open = 0;
        device_count++;
    }
}

static int find_device(const char *name) {
    for (int i = 0; i < device_count; i++)
        if (strcmp(devices[i].name, name) == 0) return i;
    return -1;
}

static int valid_open_fd(int fd) {
    return fd >= 0 && fd < device_count && devices[fd].is_open && devices[fd].ops;
}

int vfs_open(const char *name) {
    int idx = find_device(name);
    if (idx < 0 || devices[idx].is_open) return -1;   /* unknown or already open */
    if (!devices[idx].ops || !devices[idx].ops->open) return -1;
    if (devices[idx].ops->open(name) < 0) return -1;
    devices[idx].is_open = 1;
    return idx;                                       /* fd == device index */
}

int vfs_read(int fd, char *buf, int count) {
    if (valid_open_fd(fd) && devices[fd].ops->read)
        return devices[fd].ops->read(fd, buf, count);
    return -1;
}

int vfs_write(int fd, const char *buf, int count) {
    if (valid_open_fd(fd) && devices[fd].ops->write)
        return devices[fd].ops->write(fd, buf, count);
    return -1;
}

int vfs_close(int fd) {
    if (!valid_open_fd(fd)) return -1;
    devices[fd].is_open = 0;                           /* always release the slot */
    return devices[fd].ops->close ? devices[fd].ops->close(fd) : 0;
}
