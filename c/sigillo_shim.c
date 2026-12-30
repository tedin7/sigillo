// SPDX-License-Identifier: MIT
// Copyright (c) 2026 tedin7

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <linux/landlock.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#ifndef SYS_landlock_create_ruleset
#define SYS_landlock_create_ruleset 444
#endif
#ifndef SYS_landlock_add_rule
#define SYS_landlock_add_rule 445
#endif
#ifndef SYS_landlock_restrict_self
#define SYS_landlock_restrict_self 446
#endif

// Rights that are valid on non-directory file descriptors (regular files, etc.).
#define SIGILLO_FILE_ACCESS_MASK ( \
    LANDLOCK_ACCESS_FS_EXECUTE | \
    LANDLOCK_ACCESS_FS_WRITE_FILE | \
    LANDLOCK_ACCESS_FS_READ_FILE | \
    LANDLOCK_ACCESS_FS_TRUNCATE | \
    LANDLOCK_ACCESS_FS_IOCTL_DEV)

static int sigillo_errno_neg(void) {
    int err = errno;
    return err > 0 ? -err : -EINVAL;
}

int sigillo_abi_version(void) {
    long res = syscall(SYS_landlock_create_ruleset, NULL, 0,
                       LANDLOCK_CREATE_RULESET_VERSION);
    if (res < 0) {
        return sigillo_errno_neg();
    }
    return (int)res;
}

int sigillo_create_ruleset(uint64_t handled_fs, uint64_t handled_net) {
    struct landlock_ruleset_attr attr = {0};
    attr.handled_access_fs = handled_fs;
    attr.handled_access_net = handled_net;

    size_t size = offsetof(struct landlock_ruleset_attr, handled_access_net);
    if (handled_net != 0) {
        size = offsetof(struct landlock_ruleset_attr, scoped);
    }

    long fd = syscall(SYS_landlock_create_ruleset, &attr, size, 0);
    if (fd < 0) {
        return sigillo_errno_neg();
    }
    return (int)fd;
}

int sigillo_add_path_rule(int ruleset_fd, const char *path,
                          uint64_t allowed_access) {
    if (ruleset_fd < 0 || path == NULL || path[0] == '\0') {
        return -EINVAL;
    }

    int path_fd = open(path, O_PATH | O_CLOEXEC);
    if (path_fd < 0) {
        return sigillo_errno_neg();
    }

    struct stat st;
    if (fstat(path_fd, &st) < 0) {
        int err = sigillo_errno_neg();
        close(path_fd);
        return err;
    }

    uint64_t effective = allowed_access;
    if (!S_ISDIR(st.st_mode)) {
        effective &= SIGILLO_FILE_ACCESS_MASK;
    }
    if (effective == 0) {
        close(path_fd);
        return -EINVAL;
    }

    struct landlock_path_beneath_attr attr = {0};
    attr.allowed_access = effective;
    attr.parent_fd = path_fd;

    long res = syscall(SYS_landlock_add_rule, ruleset_fd,
                       LANDLOCK_RULE_PATH_BENEATH, &attr, 0);
    int err = res < 0 ? sigillo_errno_neg() : 0;
    close(path_fd);
    return err;
}

int sigillo_add_net_port_rule(int ruleset_fd, uint64_t port,
                              uint64_t allowed_access) {
    if (ruleset_fd < 0 || port > 65535ULL || allowed_access == 0) {
        return -EINVAL;
    }

    struct landlock_net_port_attr attr = {0};
    attr.allowed_access = allowed_access;
    attr.port = port;

    long res = syscall(SYS_landlock_add_rule, ruleset_fd,
                       LANDLOCK_RULE_NET_PORT, &attr, 0);
    if (res < 0) {
        return sigillo_errno_neg();
    }
    return 0;
}

int sigillo_restrict_self(int ruleset_fd, int set_no_new_privs) {
    if (ruleset_fd < 0) {
        return -EINVAL;
    }

    if (set_no_new_privs != 0) {
        if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) < 0) {
            return sigillo_errno_neg();
        }
    }

    long res = syscall(SYS_landlock_restrict_self, ruleset_fd, 0);
    if (res < 0) {
        return sigillo_errno_neg();
    }
    return 0;
}

int sigillo_close_fd(int fd) {
    if (fd < 0) {
        return -EBADF;
    }
    if (close(fd) < 0) {
        return sigillo_errno_neg();
    }
    return 0;
}
