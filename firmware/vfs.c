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
    if (device_count < MAX_DEVICES) {
        strncpy(devices[device_count].name, name, 15);
        devices[device_count].name[15] = '\0';
        devices[device_count].ops = ops;
        devices[device_count].is_open = 0;
        device_count++;
    }
}

// Helper to find device index
static int find_device(const char *name) {
    for (int i = 0; i < device_count; i++) {
        if (strcmp(devices[i].name, name) == 0) return i;
    }
    return -1;
}

int vfs_open(const char *name) {
    int idx = find_device(name);
    if (idx >= 0 && devices[idx].ops && devices[idx].ops->open) {
        int res = devices[idx].ops->open(name);
        if (res >= 0) {
            devices[idx].is_open = 1;
            return idx; // Return device index as File Descriptor
        }
    }
    return -1;
}

int vfs_read(int fd, char *buf, int count) {
    if (fd >= 0 && fd < device_count && devices[fd].is_open &&
        devices[fd].ops && devices[fd].ops->read) {
        return devices[fd].ops->read(fd, buf, count);
    }
    return -1;
}

int vfs_write(int fd, const char *buf, int count) {
    if (fd >= 0 && fd < device_count && devices[fd].is_open &&
        devices[fd].ops && devices[fd].ops->write) {
        return devices[fd].ops->write(fd, buf, count);
    }
    return -1;
}

int vfs_close(int fd) {
    if (fd >= 0 && fd < device_count && devices[fd].is_open) {
        devices[fd].is_open = 0;
        if (devices[fd].ops && devices[fd].ops->close) {
            return devices[fd].ops->close(fd);
        }
        return 0;
    }
    return -1;
}
