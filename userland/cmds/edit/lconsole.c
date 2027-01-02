/*
 * lconsole.c - OS32 Logical Console (差分仮想VRAMレイヤー)
 *
 * テキストアプリ向けの汎用コンソールエンジン。
 * 論理VRAM → KCGフォント描画による差分同期を提供。
 * C89 compatible
 */

/* OS32 本体の旧 libos32gfx から移植 (MIT)。 */
#include "vz.h"
#include "libos32gfx2.h"
#include <string.h>

/* 1セル = 32bit: [31:16] 属性, [15:0] 文字コードまたはJIS */
static unsigned int *logical_vram, *physical_vram;
static void *band;

/* ====== 属性→色変換テーブル (256エントリ) ====== */
static LConsAttrMap attr_map[256];

/* ====== カーソル状態 ====== */
static int cursor_x = 0;
static int cursor_y = 0;
static int cursor_visible = 0;

static GX *display;
static GXSurface *screen;
static unsigned long saved_palette[16];
static int palette_saved, draw_error, cpp;
static unsigned int pixels[16];

/* 旧画面の標準色 (sys/hal/gfx/palette.c)。 */
static const unsigned long palette[16] = {
    0, 0x000077, 0x770000, 0x770077, 0x007700, 0x007777, 0x777700, 0x777777,
    0, 0x0000ff, 0xff0000, 0xff00ff, 0x00ff00, 0x00ffff, 0xffff00, 0xffffff
};

int lcons_failed(void) {
    return draw_error;
}

int lcons_close(void) {
    if (palette_saved && gfx2_draw_palette(display, 0, 16, saved_palette))
        draw_error = 1;
    /* 借用面もここで返す。 */
    if (gfx2_draw_close(display)) draw_error = 1;
    os32_free(logical_vram);
    return draw_error;
}

void lcons_clear(void) {
    int i;
    for (i = 0; i < SCREEN_W * SCREEN_H; i++) {
        /* 属性 0x07 (標準色)、文字 ' ' */
        logical_vram[i] = ((unsigned int)0x07 << 16) | ' ';
        physical_vram[i] = 0xFFFFFFFF; /* Force sync at next time */
    }
}

/* ============================================================ */
/*  属性→色変換テーブル管理                                      */
/* ============================================================ */

/*
 * デフォルトの属性→色マッピングを設定
 * PC-98テキスト属性のビットレイアウトに基づく初期化
 */
static void lcons_reset_attr_map(void) {
    int i;
    /* 全エントリをデフォルト (fg=0x07 グレー, bg=0x00 黒) に初期化 */
    for (i = 0; i < 256; i++) {
        attr_map[i].fg = 0x07;
        attr_map[i].bg = 0x00;
    }
    /* VZ互換マッピング */
    /* 0xE1 = 白文字, 通常表示 (ATR_NORMAL) */
    attr_map[0xE1].fg = 0x07;
    attr_map[0xE1].bg = 0x00;
    /* 0xE5 = 白文字, 反転表示 (ATR_STATUS / ATR_FUNCBAR) */
    attr_map[0xE5].fg = 0x0F;
    attr_map[0xE5].bg = 0x01;
    /* 0xA1 = 色番号3, 通常表示 (ATR_LINENUM / ATR_NEWLINE / ATR_EOF) */
    attr_map[0xA1].fg = 0x03;
    attr_map[0xA1].bg = 0x00;
    /* 0x07 = 標準色 (デフォルト) */
    attr_map[0x07].fg = 0x07;
    attr_map[0x07].bg = 0x00;
    /* 0x41 = 色番号4 (kprintf属性) */
    attr_map[0x41].fg = 0x04;
    attr_map[0x41].bg = 0x00;
}

int lcons_init(void) {
    unsigned long sid;
    GFX2_SurfaceDesc desc;
    GXColor black = {GX_COLOR_INDEX, 0};
    int a, n, colors, i, cells;

    if (gfx2_draw_enter(0, &display)) return -1;
    if (gfx2_draw_screen(display, &screen)) goto fail;
    n = kapi->gfx2_adapter_count();
    for (a = 0; a < n; a++)
        if (!kapi->gfx2_screen_surface(a, 0, GFX2_ROLE_DRAW, &sid)) break;
    if (a >= n || kapi->gfx2_surface_desc(sid, &desc)) goto fail;
    if (SCREEN_W <= 0 || SCREEN_W > LCONS_MAX_W || SCREEN_H <= 0 || SCREEN_H > LCONS_MAX_H ||
        desc.w < SCREEN_W * 8 || desc.h < SCREEN_H * 16) goto fail;
    switch (desc.fmt) {
    case GFX2_FMT_PLANAR4:
    case GFX2_FMT_INDEX8: cpp = 1; break;
    case GFX2_FMT_RGB565: cpp = 2; break;
    case GFX2_FMT_XRGB8888: cpp = 4; break;
    default: goto fail;
    }
    /* 差分用の2面と、文字1行分の転送帯をまとめて確保する。 */
    cells = SCREEN_W * SCREEN_H;
    logical_vram = os32_malloc(2 * cells * sizeof(*logical_vram) + SCREEN_W * 8 * 16 * cpp);
    if (!logical_vram) goto fail;
    physical_vram = logical_vram + cells;
    band = physical_vram + cells;

    colors = kapi->gfx2_palette_get(a, 0, 0, NULL);
    if (colors < 0) goto fail;
    if (colors >= 16) {
        if (kapi->gfx2_palette_get(a, 0, 16, saved_palette)) goto fail;
        palette_saved = 1;
        if (cpp == 1 && gfx2_draw_palette(display, 0, 16, palette)) goto fail;
    }
    for (i = 0; i < 16; i++) {
        unsigned long rgb = palette[i];
        if (cpp == 1) pixels[i] = i;
        else if (cpp == 2)
            pixels[i] = ((rgb >> 8) & 0xf800) | ((rgb >> 5) & 0x7e0) | ((rgb >> 3) & 31);
        else pixels[i] = 0xff000000u | rgb;
    }
    if (cpp != 1) black = (GXColor){GX_COLOR_ARGB, pixels[0]};
    if (gfx2_draw_fill(screen, (GXRect){0, 0, desc.w, desc.h}, black)) goto fail;
    kapi->kcg_init();
    lcons_reset_attr_map();
    lcons_clear();
    return 0;
fail:
    lcons_close();
    return -1;
}

/* ============================================================ */
/*  セル操作                                                     */
/* ============================================================ */

void lcons_putc(int x, int y, char ch, unsigned char attr) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        logical_vram[y * SCREEN_W + x] = ((unsigned int)attr << 16) | (unsigned char)ch;
    }
}

void lcons_putkanji(int x, int y, unsigned short jis, unsigned char attr) {
    if (x >= 0 && x < SCREEN_W - 1 && y >= 0 && y < SCREEN_H) {
        logical_vram[y * SCREEN_W + x] = ((unsigned int)attr << 16) | jis;
        /* 漢字の右半分は 0xFFFF を入れて連結を示す */
        logical_vram[y * SCREEN_W + x + 1] = ((unsigned int)attr << 16) | 0xFFFF;
    }
}

void lcons_fill_rect(int start_x, int start_y, int w, int h, char ch, unsigned char attr) {
    int x, y;
    for (y = start_y; y < start_y + h; y++) {
        for (x = start_x; x < start_x + w; x++) {
            lcons_putc(x, y, ch, attr);
        }
    }
}

void lcons_clear_line(int y, unsigned char attr) {
    lcons_fill_rect(0, y, SCREEN_W, 1, ' ', attr);
}

/* ============================================================ */
/*  文字列描画                                                   */
/* ============================================================ */

/*
 * 数値を文字列に変換 (簡易sprintf代替)
 * 戻り値: 桁数
 */
int lcons_int_to_str(int val, char *buf) {
    int dc = 0;
    int tmp = val;
    int i;
    if (val == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return 1;
    }
    do { dc++; tmp /= 10; } while (tmp > 0);
    tmp = val;
    for (i = 0; i < dc; i++) {
        buf[dc - 1 - i] = '0' + (tmp % 10);
        tmp /= 10;
    }
    buf[dc] = '\0';
    return dc;
}

/*
 * フォーマット付き数値描画
 * right_align=1 の場合は指定widthの右寄せ、0の場合は左寄せ(後ろをpad_charで埋める)
 * 戻り値: 描画した文字幅
 */
int lcons_put_int(int x, int y, int val, int width, int right_align, char pad_char, unsigned char attr)
{
    char num_buf[16];
    int digit_count = lcons_int_to_str(val, num_buf);
    int i;
    char out_buf[32];
    int bp = 0;

    if (right_align) {
        for (i = 0; i < width - digit_count && bp < 31; i++) out_buf[bp++] = pad_char;
    }
    for (i = 0; i < digit_count && bp < 31; i++) out_buf[bp++] = num_buf[i];
    if (!right_align) {
        for (i = 0; i < width - digit_count && bp < 31; i++) out_buf[bp++] = pad_char;
    }
    out_buf[bp] = '\0';

    lcons_put_string(x, y, out_buf, attr);
    return bp;
}

/*
 * SJIS→JIS変換 (内部用)
 */
static unsigned short sjis_to_jis(unsigned char hi, unsigned char lo)
{
    unsigned short jhi, jlo;
    hi -= (hi <= 0x9F) ? 0x71 : 0xB1;
    hi = (hi << 1) + 1;
    if (lo > 0x7F) lo--;
    if (lo >= 0x9E) {
        lo -= 0x7D;
        hi++;
    } else {
        lo -= 0x1F;
    }
    jhi = hi + 0x20;
    jlo = lo + 0x20;
    return (jhi << 8) | jlo;
}

/*
 * 文字列表示 (SJIS/ASCII対応)
 * 戻り値: 描画後のX座標
 */
int lcons_put_string(int x, int y, const char *s, unsigned char attr)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p && x < SCREEN_W) {
        if ((*p >= 0x81 && *p <= 0x9F) || (*p >= 0xE0 && *p <= 0xFC)) {
            if (*(p+1) != '\0') {
                u16 jis = sjis_to_jis(*p, *(p+1));
                if (x + 1 < SCREEN_W) {
                    lcons_putkanji(x, y, jis, attr);
                    x += 2;
                } else {
                    lcons_putc(x, y, ' ', attr);
                    x += 1;
                }
                p += 2;
            } else break;
        } else {
            lcons_putc(x, y, (char)*p, attr);
            x++;
            p++;
        }
    }
    return x;
}

/*
 * 1文字分のUTF-8デコード・描画処理
 * dec は utf8_decode_t* (void*でinclude依存回避)
 * 戻り値: 消費したX座標の増分 (1 or 2)
 */
int lcons_put_utf8_char(int x, int y, void *dec_ptr, unsigned char attr)
{
    utf8_decode_t *dec = (utf8_decode_t *)dec_ptr;
    if (dec->codepoint >= 0x20 && dec->codepoint <= 0x7E) {
        lcons_putc(x, y, (char)dec->codepoint, attr);
        return 1;
    } else {
        /* ANKチェック(比較演算のみ)をJISテーブル(131KB)より先に判定 */
        u8 ank = unicode_to_ank(dec->codepoint);
        if (ank != 0) {
            lcons_putc(x, y, (char)ank, attr);
            return 1;
        } else {
            u16 jis = kapi->unicode_to_jis(dec->codepoint);
            if (jis != 0) {
                if (x + 1 < SCREEN_W) {
                    lcons_putkanji(x, y, jis, attr);
                    return 2;
                } else {
                    lcons_putc(x, y, ' ', attr);
                    return 1;
                }
            }
            lcons_putc(x, y, '.', attr);
            return 1;
        }
    }
}

/*
 * UTF-8文字列描画 (戻り値は描画後のX座標)
 */
int lcons_put_utf8_string(int x, int y, const char *utf8_str, unsigned char attr)
{
    const unsigned char *p = (const unsigned char *)utf8_str;
    while (*p && x < SCREEN_W) {
        utf8_decode_t dec = utf8_decode(p);
        x += lcons_put_utf8_char(x, y, &dec, attr);
        p += dec.bytes_used;
    }
    return x;
}

/* ============================================================ */
/*  カーソル管理                                                 */
/* ============================================================ */

void lcons_set_cursor(int x, int y) {
    cursor_x = x;
    cursor_y = y;
}

void lcons_show_cursor(int visible) {
    cursor_visible = visible;
}

/* ============================================================ */
/*  ポップアップ描画                                             */
/* ============================================================ */

void lcons_draw_box(int x, int y, int w, int h, unsigned char attr) {
    int bx, by;
    for (by = 0; by < h; by++) {
        for (bx = 0; bx < w; bx++) {
            char ch = ' ';
            if (by == 0 || by == h - 1) ch = '-';
            else if (bx == 0 || bx == w - 1) ch = '|';
            lcons_putc(x + bx, y + by, ch, attr);
        }
    }
}

/* ============================================================ */
/* 変更行だけを借用面の形式で組み立て、下線を重ねて転送する。 */
static int draw_row(int y) {
    int width = SCREEN_W * 8;
    const unsigned int *line = logical_vram + y * SCREEN_W;
    int x, row, col;
    for (x = 0; x < SCREEN_W; x++) {
        unsigned int cell = line[x];
        LConsAttrMap attr = attr_map[cell >> 16];
        u16 code = cell & 0xffff;
        u8 bits[32] = {0};
        int cells = 1;
        int stride = 1;
        if (code > 0xff && code != 0xffff && x + 1 < SCREEN_W) {
            kapi->kcg_read_kanji(code, bits);
            /* 枠が右半分を上書きしても漢字の字形は各行 2 バイト。 */
            stride = 2;
            if ((line[x + 1] & 0xffff) == 0xffff) cells = 2;
        } else if (code && code < 0x100 && code != ' ') {
            kapi->kcg_read_ank(code, bits);
        }
        for (row = 0; row < 16; row++) {
            int pos = row * width + x * 8;
            for (col = 0; col < cells * 8; col++, pos++) {
                int ink = bits[row * stride + col / 8] & (0x80 >> (col & 7));
                unsigned int pixel;
                if (row == 15 && cursor_visible && y == cursor_y && x + col / 8 == cursor_x)
                    ink = 1;
                pixel = pixels[ink ? attr.fg : attr.bg];
                if (cpp == 1) ((u8 *)band)[pos] = pixel;
                else if (cpp == 2) ((u16 *)band)[pos] = pixel;
                else ((u32 *)band)[pos] = pixel;
            }
        }
        x += cells - 1;
    }
    return gfx2_draw_put(screen, (GXRect){0, y * 16, width, 16}, band, width * cpp);
}

void lcons_sync_vram(void) {
    static int first_frame = 1;
    int y, top = SCREEN_H, bottom = 0;
    size_t row_bytes = SCREEN_W * sizeof(*logical_vram);
    GXRect area;
    if (draw_error) return;
    for (y = 0; y < SCREEN_H; y++) {
        unsigned int *logical = logical_vram + y * SCREEN_W;
        unsigned int *physical = physical_vram + y * SCREEN_W;
        if ((!cursor_visible || cursor_y != y) &&
            !memcmp(logical, physical, row_bytes)) continue;
        if (draw_row(y)) {
            draw_error = 1;
            return;
        }
        if (y < top) top = y;
        bottom = y + 1;
        memcpy(physical, logical, row_bytes);
        /* 次の同期で移動前の下線を消す。 */
        if (cursor_visible && cursor_y == y) physical[0] = 0xffffffff;
    }
    if (top == SCREEN_H) return;
    area = (GXRect){0, top * 16, SCREEN_W * 8, (bottom - top) * 16};
    /* 初回は文字領域の外の黒い余白も表示する。 */
    if (gfx2_draw_present(display, first_frame ? NULL : &area)) draw_error = 1;
    first_frame = 0;
}
