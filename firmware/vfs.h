#ifndef VFS_H
#define VFS_H

struct file_ops {
    int (*open)(const char *path);
    int (*read)(int fd, char *buf, int count);
    int (*write)(int fd, const char *buf, int count);
    int (*close)(int fd);
};

void vfs_register(const char *name, struct file_ops *ops);
int  vfs_open(const char *name);
int  vfs_read(int fd, char *buf, int count);
int  vfs_write(int fd, const char *buf, int count);
int  vfs_close(int fd);

#endif
