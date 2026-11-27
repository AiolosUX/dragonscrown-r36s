/* SPDX-License-Identifier: GPL-2.0-or-later
 * File IO. Vita device paths are mapped onto host folders:
 *   app0:          -> DCRT_APP0 (default: current directory)
 *   savedata0:, ux0:data/ -> DCRT_SAVE (default: ./save)
 *   addcont0:      -> DCRT_ADDCONT (default: ./addcont), DLC
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "hle.h"

#define SCE_O_RDONLY 0x0001
#define SCE_O_WRONLY 0x0002
#define SCE_O_APPEND 0x0100
#define SCE_O_CREAT 0x0200
#define SCE_O_TRUNC 0x0400
#define SCE_O_EXCL 0x0800

#define SCE_S_IFDIR 0x1000
#define SCE_S_IFREG 0x2000

static int map_path(const char *vita, char *out, size_t outlen)
{
    const char *rest;
    const char *root;
    if (strncmp(vita, "app0:", 5) == 0) {
        root = hle_app0_dir();
        rest = vita + 5;
    } else if (strncmp(vita, "savedata0:", 10) == 0) {
        root = hle_save_dir();
        rest = vita + 10;
    } else if (strncmp(vita, "ux0:data/", 9) == 0) {
        root = hle_save_dir();
        rest = vita + 9;
    } else if (strncmp(vita, "addcont0:", 9) == 0) {
        const char *d = getenv("DCRT_ADDCONT");
        root = d && *d ? d : "./addcont";
        rest = vita + 9;
    } else {
        fprintf(stderr, "[dcrt] io: unmapped path %s\n", vita);
        return -1;
    }
    while (*rest == '/')
        rest++;
    if (strstr(rest, "..")) {
        fprintf(stderr, "[dcrt] io: refusing path %s\n", vita);
        return -1;
    }
    int n = snprintf(out, outlen, "%s/%s", root, rest);
    return n > 0 && (size_t)n < outlen ? 0 : -1;
}

static int hle_sceIoOpen(const char *path, int flags, int mode)
{
    char host[1024];
    if (map_path(path, host, sizeof(host)))
        return SCE_ERRNO(ENOENT);
    int f = 0;
    int rw = flags & (SCE_O_RDONLY | SCE_O_WRONLY);
    f |= rw == (SCE_O_RDONLY | SCE_O_WRONLY) ? O_RDWR
         : rw == SCE_O_WRONLY               ? O_WRONLY
                                            : O_RDONLY;
    if (flags & SCE_O_APPEND) f |= O_APPEND;
    if (flags & SCE_O_CREAT) f |= O_CREAT;
    if (flags & SCE_O_TRUNC) f |= O_TRUNC;
    if (flags & SCE_O_EXCL) f |= O_EXCL;
    int fd = open(host, f | O_CLOEXEC, 0644);
    if (fd < 0) {
        if (getenv("DCRT_TRACE_IO"))
            fprintf(stderr, "[dcrt] io: open %s failed: %s\n", path, strerror(errno));
        return SCE_ERRNO(errno);
    }
    if (getenv("DCRT_TRACE_IO"))
        fprintf(stderr, "[dcrt] io: open %s -> %d\n", path, fd);
    return fd;
}

static int hle_sceIoClose(int fd) { return close(fd) ? SCE_ERRNO(errno) : 0; }

static int trace_reads(void)
{
    static int left = -1;
    if (left < 0)
        left = getenv("DCRT_TRACE_IO") ? 40 : 0;
    return left > 0 ? left-- : 0;
}

static int hle_sceIoRead(int fd, void *buf, uint32_t size)
{
    ssize_t n = read(fd, buf, size);
    if (trace_reads())
        fprintf(stderr, "[dcrt] io: read fd %d size %u -> %d\n", fd, size, (int)n);
    return n < 0 ? SCE_ERRNO(errno) : (int)n;
}

static int hle_sceIoWrite(int fd, const void *buf, uint32_t size)
{
    ssize_t n = write(fd, buf, size);
    return n < 0 ? SCE_ERRNO(errno) : (int)n;
}

static int hle_sceIoPread(int fd, void *buf, uint32_t size, int64_t off)
{
    ssize_t n = pread(fd, buf, size, (off_t)off);
    if (trace_reads())
        fprintf(stderr, "[dcrt] io: pread fd %d size %u off %lld -> %d\n", fd, size, (long long)off, (int)n);
    return n < 0 ? SCE_ERRNO(errno) : (int)n;
}

static int64_t hle_sceIoLseek(int fd, int64_t off, int whence)
{
    off_t r = lseek(fd, (off_t)off, whence);
    return r < 0 ? (int64_t)SCE_ERRNO(errno) : (int64_t)r;
}

static int hle_ok(void) { return 0; }

/* Save slots are recorded as savedata0:sce_sys/dcrt_slotN (written once
 * sceAppUtilSaveDataDataSave is implemented). A missing slot is reported
 * as SCE_APPUTIL_ERROR_SAVEDATA_SLOT_NOT_FOUND, as on a first boot. */
static int hle_sceAppUtilSaveDataSlotGetParam(unsigned slot, void *param, const void *mount_point)
{
    char vita[64], host[1024];
    snprintf(vita, sizeof(vita), "savedata0:sce_sys/dcrt_slot%u", slot);
    if (map_path(vita, host, sizeof(host)) || access(host, F_OK))
        return (int)0x80100820;
    return 0;
}

static void to_datetime(uint8_t *dst, time_t t)
{
    struct tm tm;
    gmtime_r(&t, &tm);
    uint16_t v[6] = {(uint16_t)(tm.tm_year + 1900), (uint16_t)(tm.tm_mon + 1),
                     (uint16_t)tm.tm_mday, (uint16_t)tm.tm_hour,
                     (uint16_t)tm.tm_min, (uint16_t)tm.tm_sec};
    memcpy(dst, v, 12);
    memset(dst + 12, 0, 4);
}

/* SceIoStat: mode@0 attr@4 size@8 ctime@16 atime@32 mtime@48, 0x58 bytes. */
static int hle_sceIoGetstat(const char *path, uint8_t *st)
{
    char host[1024];
    struct stat s;
    if (map_path(path, host, sizeof(host)))
        return SCE_ERRNO(ENOENT);
    if (stat(host, &s))
        return SCE_ERRNO(errno);
    memset(st, 0, 0x58);
    uint32_t mode = (S_ISDIR(s.st_mode) ? SCE_S_IFDIR : SCE_S_IFREG) | 0x16D;
    int64_t size = (int64_t)s.st_size;
    memcpy(st, &mode, 4);
    memcpy(st + 8, &size, 8);
    to_datetime(st + 16, s.st_ctime);
    to_datetime(st + 32, s.st_atime);
    to_datetime(st + 48, s.st_mtime);
    return 0;
}

static int hle_sceIoRemove(const char *path)
{
    char host[1024];
    if (map_path(path, host, sizeof(host)))
        return SCE_ERRNO(ENOENT);
    return unlink(host) ? SCE_ERRNO(errno) : 0;
}

const HleNamed hle_io_table[] = {
    HLE("SceLibKernel", sceIoOpen),
    HLE("SceAppUtil", sceAppUtilSaveDataSlotGetParam),
    HLE_AS("SceAppUtil", "sceAppUtilDrmOpen", hle_ok),
    HLE_AS("SceAppUtil", "sceAppUtilDrmClose", hle_ok),
    HLE("SceIofilemgr", sceIoClose),
    HLE("SceIofilemgr", sceIoRead),
    HLE("SceIofilemgr", sceIoWrite),
    HLE("SceLibKernel", sceIoPread),
    HLE("SceLibKernel", sceIoLseek),
    HLE("SceLibKernel", sceIoGetstat),
    HLE("SceLibKernel", sceIoRemove),
};
const unsigned hle_io_count = sizeof(hle_io_table) / sizeof(hle_io_table[0]);
