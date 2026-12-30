// SPDX-License-Identifier: MIT
// Copyright (c) 2026 tedin7

#define _GNU_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/landlock.h>
#include <netinet/in.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

// Forward declarations from sigillo_shim.c so the child exercises the exact
// production syscall wrappers without permanently sealing the test runner.
int sigillo_create_ruleset(uint64_t handled_fs, uint64_t handled_net);
int sigillo_add_path_rule(int ruleset_fd, const char *path,
                          uint64_t allowed_access);
int sigillo_add_net_port_rule(int ruleset_fd, uint64_t port,
                              uint64_t allowed_access);
int sigillo_restrict_self(int ruleset_fd, int set_no_new_privs);
int sigillo_close_fd(int fd);

static int probe_open(const char *path, int flags, mode_t mode) {
    int fd = open(path, flags, mode);
    if (fd < 0) {
        return -errno;
    }
    close(fd);
    return 0;
}

static int probe_bind_tcp(uint64_t port) {
    if (port == 0 || port > 65535ULL) {
        return -EINVAL;
    }
    int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        return -errno;
    }
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((uint16_t)port);

    int res = bind(fd, (struct sockaddr *)&addr, sizeof(addr));
    int err = res < 0 ? -errno : 0;
    close(fd);
    return err;
}

static int write_all(int fd, const void *buf, size_t len) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(fd, p + sent, len - sent);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

static int read_all(int fd, void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    size_t got = 0;
    while (got < len) {
        ssize_t n = read(fd, p + got, len - got);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            return -1;
        }
        got += (size_t)n;
    }
    return 0;
}

// Forks a child process, seals it using sigillo_shim.c, runs probes, and
// writes 6 int32_t results into out_results:
//   [0] allowed read open result (0 expected)
//   [1] allowed write create/open result (0 expected)
//   [2] denied read open result (-EACCES expected)
//   [3] denied write open result (-EACCES expected)
//   [4] allowed TCP bind result (0 expected if check_allowed_bind_port > 0)
//   [5] denied TCP bind result (-EACCES expected if check_denied_bind_port > 0)
// Returns 0 on successful probe completion, or -errno if fork/pipe/seal failed.
int sigillo_test_fork_probe(
    uint64_t handled_fs,
    uint64_t handled_net,
    const char *ro_path,
    uint64_t ro_access,
    const char *rw_path,
    uint64_t rw_access,
    uint64_t allowed_bind_port,
    const char *check_ro_file,
    const char *check_rw_file,
    const char *check_denied_read_file,
    const char *check_denied_write_file,
    uint64_t check_allowed_bind_port,
    uint64_t check_denied_bind_port,
    int32_t *out_results) {
    if (out_results == NULL) {
        return -EINVAL;
    }

    int pipefd[2];
    if (pipe2(pipefd, O_CLOEXEC) < 0) {
        return -errno;
    }

    pid_t pid = fork();
    if (pid < 0) {
        int err = -errno;
        close(pipefd[0]);
        close(pipefd[1]);
        return err;
    }

    if (pid == 0) {
        close(pipefd[0]);
        int32_t results[6] = {0, 0, 0, 0, 0, 0};

        int rs = sigillo_create_ruleset(handled_fs, handled_net);
        if (rs < 0) {
            for (int i = 0; i < 6; i++) results[i] = rs;
            (void)write_all(pipefd[1], results, sizeof(results));
            close(pipefd[1]);
            _exit(10);
        }

        int rc = 0;
        if (ro_path != NULL && ro_path[0] != '\0') {
            rc = sigillo_add_path_rule(rs, ro_path, ro_access);
        }
        if (rc == 0 && rw_path != NULL && rw_path[0] != '\0') {
            rc = sigillo_add_path_rule(rs, rw_path, rw_access);
        }
        if (rc == 0 && allowed_bind_port > 0) {
            rc = sigillo_add_net_port_rule(rs, allowed_bind_port,
                                           LANDLOCK_ACCESS_NET_BIND_TCP);
        }
        if (rc == 0) {
            rc = sigillo_restrict_self(rs, 1);
        }
        sigillo_close_fd(rs);

        if (rc != 0) {
            for (int i = 0; i < 6; i++) results[i] = rc;
            (void)write_all(pipefd[1], results, sizeof(results));
            close(pipefd[1]);
            _exit(11);
        }

        if (check_ro_file != NULL && check_ro_file[0] != '\0') {
            results[0] = probe_open(check_ro_file, O_RDONLY | O_CLOEXEC, 0);
        }
        if (check_rw_file != NULL && check_rw_file[0] != '\0') {
            results[1] = probe_open(check_rw_file,
                                    O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                                    0600);
        }
        if (check_denied_read_file != NULL && check_denied_read_file[0] != '\0') {
            results[2] = probe_open(check_denied_read_file,
                                    O_RDONLY | O_CLOEXEC, 0);
        }
        if (check_denied_write_file != NULL && check_denied_write_file[0] != '\0') {
            results[3] = probe_open(check_denied_write_file,
                                    O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                                    0600);
        }
        if (check_allowed_bind_port > 0) {
            results[4] = probe_bind_tcp(check_allowed_bind_port);
        }
        if (check_denied_bind_port > 0) {
            results[5] = probe_bind_tcp(check_denied_bind_port);
        }

        int wr = write_all(pipefd[1], results, sizeof(results));
        close(pipefd[1]);
        _exit(wr == 0 ? 0 : 12);
    }

    close(pipefd[1]);
    int rr = read_all(pipefd[0], out_results, sizeof(int32_t) * 6);
    close(pipefd[0]);

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            return -errno;
        }
    }

    if (rr != 0) {
        return -EIO;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return out_results[0] < 0 ? out_results[0] : -ECHILD;
    }
    return 0;
}
