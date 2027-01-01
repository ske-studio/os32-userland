/* ======================================================================== */
/*  HEAD.C -- 先頭N行表示                                                    */
/*                                                                          */
/*  Usage: head [-n N] [FILE...]                                             */
/*  stdin からも読み取り可能 (パイプ対応)                                     */
/* ======================================================================== */
#include "os32api.h"
#include "msg/os32_msg.h"
#include "msg_head.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static KernelAPI *api;

static int head_file(const char *path, int lines)
{
    static char buf[65536];
    int fd = path ? api->sys_open(path, KAPI_O_RDONLY | KAPI_O_LARGEFILE) : 0;
    if (fd < 0) {
        printf(fd == OS32_ERR_OVERFLOW ? os32_msg(M_TOO_LARGE) : os32_msg(M_MISSING), path);
        return 1;
    }
    int n = 0;
    while (lines > 0 && (n = api->sys_read(fd, buf, sizeof(buf))) > 0) {
        char *p = buf, *end = buf + n;
        while (lines > 0 && p < end) {
            char *nl = memchr(p, '\n', end - p);
            p = nl ? nl + 1 : end;
            if (nl) lines--;
        }
        fwrite(buf, 1, p - buf, stdout);
        /* The keyboard has no end of input: take the one line. */
        if (!path && api->sys_isatty(0)) break;
    }
    if (path) api->sys_close(fd);
    if (n >= 0) return 0;
    printf(os32_msg(M_READ_FAILED), path ? path : "(stdin)");
    return 1;
}

int main(int argc, char **argv, KernelAPI *kapi)
{
    int max_lines = 10, status = 0;
    int i, file_start = 1;
    api = kapi;
    if (kapi->sys_isatty(1)) os32_msg_bind("app:head", kapi->mem_alloc, MSG_HEAD_BUF_BYTES);

    /* オプション解析 */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            max_lines = atoi(argv[++i]);
            if (max_lines <= 0) max_lines = 10;
            file_start = i + 1;
        } else if (argv[i][0] == '-' && argv[i][1] >= '0' && argv[i][1] <= '9') {
            max_lines = atoi(&argv[i][1]);
            if (max_lines <= 0) max_lines = 10;
            file_start = i + 1;
        } else {
            file_start = i;
            break;
        }
    }

    if (file_start >= argc) {
        status = head_file(NULL, max_lines);
    } else {
        for (i = file_start; i < argc; i++) {
            if (argc - file_start > 1) printf("==> %s <==\n", argv[i]);
            status |= head_file(argv[i], max_lines);
        }
    }

    return status;
}
