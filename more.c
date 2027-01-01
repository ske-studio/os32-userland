/* ======================================================================== */
/*  MORE.C — ページャー (画面単位のテキスト表示)                              */
/*                                                                          */
/*  Usage: more [FILE]                                                       */
/*         cmd | more                                                        */
/*                                                                          */
/*  キー操作:                                                                */
/*    スペース: 次ページ    Enter: 次の1行    b: 前ページ                    */
/*    /: 検索 (前方)        n: 次の検索結果   q/ESC: 終了                    */
/* ======================================================================== */
#include "os32api.h"
#include "msg/os32_msg.h"
#include "msg_more.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static KernelAPI *api;

static const char **lines;
static int line_count;

/* 検索パターン */
static char search_pattern[64];
static int search_active = 0;

/* コンソールサイズ */
static int con_w, con_h, page_lines;

static int read_input(int fd, const char *name)
{
    int len = 0, capacity = 0;
    char *buf = NULL;

    for (;;) {
        if (len == capacity) {
            capacity = capacity ? capacity * 2 : 65536;
            char *next = realloc(buf, capacity + 1);
            if (!next) {
                printf(os32_msg(M_NO_MEMORY), name);
                return 1;
            }
            buf = next;
        }
        int n = api->sys_read(fd, buf + len, capacity - len);
        if (n < 0) {
            printf(os32_msg(M_READ_FAILED), name);
            return 1;
        }
        if (!n) break;
        len += n;
    }
    if (!len) return 0;
    buf[len] = '\0';

    /* 改行を数え、末尾に改行のない行も入る表を一度で取る。 */
    char *end = buf + len;
    int count = 1;
    char *p = buf;
    while ((p = memchr(p, '\n', end - p)) != NULL) {
        count++;
        p++;
    }
    lines = malloc(count * sizeof(*lines));
    if (!lines) {
        printf(os32_msg(M_NO_MEMORY), name);
        return 1;
    }

    p = buf;
    while (p < end) {
        lines[line_count++] = p;
        char *nl = memchr(p, '\n', end - p);
        if (!nl) nl = end;
        char *cr = memchr(p, '\r', nl - p);
        if (cr) *cr = '\0';
        if (nl == end) break;
        *nl = '\0';
        p = nl + 1;
    }
    if (!lines[line_count - 1][0]) line_count--;
    return 0;
}

/* 1行を表示 (コンソール幅でクリップ) */
static void print_line(const char *line, int max_width)
{
    int len = strlen(line);
    if (len > max_width) len = max_width;
    if (len > 0) {
        api->sys_write(1, line, len);
    }
    api->sys_write(1, "\n", 1);
}

/* ステータス行を表示 */
static void show_prompt(int current_line, int total_lines)
{
    int pct;
    if (total_lines > 0) {
        pct = (current_line * 100LL) / total_lines;
        if (pct > 100) pct = 100;
    } else {
        pct = 100;
    }
    if (search_active) {
        api->kprintf(ATTR_MAGENTA, "%s (%d%%) [/%s]", os32_msg(M_MORE), pct, search_pattern);
    } else {
        api->kprintf(ATTR_MAGENTA, "%s (%d%%)", os32_msg(M_MORE), pct);
    }
}

/* ステータス行をクリア */
static void clear_prompt(void)
{
    api->sys_write(1, "\r", 1);
    api->sys_write(1, "                                                ", 48);
    api->sys_write(1, "\r", 1);
}

/* キー入力待ち (rshellタイムアウト回避: kbd_trygetchar ベース) */
static int wait_key(void)
{
    int ch;
    for (;;) {
        ch = api->kbd_trygetchar();
        if (ch >= 0) return ch;
        /* CPU をアイドルにして次の割り込みを待つ */
        api->sys_halt();
    }
}

/* 画面をクリアして指定位置から1ページ表示 */
static void display_page(int start_line)
{
    int i;
    api->tvram_clear();
    for (i = 0; i < page_lines && (start_line + i) < line_count; i++) {
        print_line(lines[start_line + i], con_w);
    }
}

/* 簡易部分文字列検索 */
static int str_find(const char *haystack, const char *needle)
{
    int hlen, nlen, i, j;
    if (!needle[0]) return 0;
    hlen = strlen(haystack);
    nlen = strlen(needle);
    if (nlen > hlen) return 0;
    for (i = 0; i <= hlen - nlen; i++) {
        int ok = 1;
        for (j = 0; j < nlen; j++) {
            if (haystack[i + j] != needle[j]) { ok = 0; break; }
        }
        if (ok) return 1;
    }
    return 0;
}

/* 検索: 指定行以降でパターンにマッチする行を探す */
static int find_next(int from_line, const char *pattern)
{
    int i;
    for (i = from_line; i < line_count; i++) {
        if (str_find(lines[i], pattern)) return i;
    }
    return -1; /* 見つからない */
}

/* 検索プロンプトを表示してパターンを入力 */
static void read_search_pattern(void)
{
    int pos = 0;
    int ch;

    api->kprintf(ATTR_MAGENTA, "%s", "/");

    while (pos < 62) {
        ch = wait_key();
        if (ch == '\r' || ch == '\n') break;
        if (ch == 0x1B) {
            /* ESCでキャンセル */
            search_pattern[0] = '\0';
            clear_prompt();
            return;
        }
        if (ch == 0x08 || ch == 0x7F) {
            /* バックスペース */
            if (pos > 0) {
                pos--;
                api->sys_write(1, "\b \b", 3);
            }
            continue;
        }
        if (ch >= 0x20 && ch < 0x7F) {
            char c = (char)ch;
            search_pattern[pos++] = c;
            api->sys_write(1, &c, 1);
        }
    }
    search_pattern[pos] = '\0';
    search_active = (pos > 0);
    clear_prompt();
}

int main(int argc, char **argv, KernelAPI *kapi)
{
    int current_line;
    int ch;

    api = kapi;
    if (kapi->sys_isatty(1)) os32_msg_bind("app:more", kapi->mem_alloc, MSG_MORE_BUF_BYTES);

    const char *path = argc >= 2 ? argv[1] : NULL;
    if (!path && api->sys_isatty(0)) {
        printf("Usage: more [FILE]\n");
        printf("       cmd | more\n");
        return 1;
    }
    int fd = path ? api->sys_open(path, KAPI_O_RDONLY | KAPI_O_LARGEFILE) : 0;
    if (fd < 0) {
        printf(fd == OS32_ERR_OVERFLOW ? os32_msg(M_TOO_LARGE) : os32_msg(M_MISSING), path);
        return 1;
    }
    int status = read_input(fd, path ? path : "(stdin)");
    if (path) api->sys_close(fd);
    if (status || !line_count) return status;

    /* stdoutが端末でない場合はそのまま全部出力 (more | grep 等) */
    if (!api->sys_isatty(1)) {
        int i;
        for (i = 0; i < line_count; i++) {
            printf("%s\n", lines[i]);
        }
        return 0;
    }

    /* コンソールサイズ取得 */
    api->console_get_size(&con_w, &con_h);
    if (con_h < 5) con_h = 25;
    if (con_w < 20) con_w = 80;
    page_lines = con_h - 2; /* ステータス行 + 余白分 */

    /* 初期化 */
    search_pattern[0] = '\0';
    search_active = 0;

    /* 最初のページを表示 */
    current_line = 0;
    display_page(current_line);
    current_line = page_lines;
    if (current_line > line_count) current_line = line_count;

    /* メインループ */
    while (current_line < line_count) {
        /* --More-- プロンプト表示 */
        show_prompt(current_line, line_count);

        /* キー入力待ち */
        ch = wait_key();
        clear_prompt();

        if (ch == 'q' || ch == 'Q' || ch == 0x1B) {
            /* q または ESC で終了 */
            break;
        } else if (ch == ' ') {
            /* スペース: 次ページ */
            display_page(current_line);
            current_line += page_lines;
            if (current_line > line_count) current_line = line_count;
        } else if (ch == '\r' || ch == '\n') {
            /* Enter: 1行進む */
            print_line(lines[current_line], con_w);
            current_line++;
        } else if (ch == 'b' || ch == 'B') {
            /* b: 前ページ */
            current_line -= page_lines * 2;
            if (current_line < 0) current_line = 0;
            display_page(current_line);
            current_line += page_lines;
            if (current_line > line_count) current_line = line_count;
        } else if (ch == '/') {
            /* /: 検索パターン入力 */
            read_search_pattern();
            if (search_active) {
                int found = find_next(current_line, search_pattern);
                if (found >= 0) {
                    current_line = found;
                    display_page(current_line);
                    current_line += page_lines;
                    if (current_line > line_count) current_line = line_count;
                } else {
                    api->kprintf(ATTR_RED, "%s", os32_msg(M_MISSING_PATTERN));
                    ch = wait_key();
                    clear_prompt();
                }
            }
        } else if (ch == 'n' || ch == 'N') {
            /* n: 次の検索結果 */
            if (search_active) {
                int found = find_next(current_line, search_pattern);
                if (found >= 0) {
                    current_line = found;
                    display_page(current_line);
                    current_line += page_lines;
                    if (current_line > line_count) current_line = line_count;
                } else {
                    api->kprintf(ATTR_RED, "%s", os32_msg(M_MISSING_PATTERN));
                    ch = wait_key();
                    clear_prompt();
                }
            }
        }
        /* その他のキーは無視 */
    }

    /* ファイル末尾: (END) を表示して q を待つ */
    api->kprintf(ATTR_MAGENTA, "%s", os32_msg(M_PAGER_END));
    while (1) {
        ch = wait_key();
        if (ch == 'q' || ch == 'Q' || ch == 0x1B) break;
    }
    clear_prompt();

    return 0;
}
