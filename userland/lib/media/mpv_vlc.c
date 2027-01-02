/* 表は pl_mpeg (MIT、Dominic Szablewski) を引き、流れは同作の plm_video_decode_slice・plm_video_decode_macroblock・plm_video_decode_motion_vector・plm_video_decode_block を手本にした。 */
#include "mpv_vlc.h"
#include "os32_gfx2_mpeg.h"

/* H.262 B-15. Each row starts at level 1 for the indicated run.
   The sign follows the code. */
static void intra_tree(MpvNode *tree)
{
    static const struct { u8 bits, len; } codes[] = {
        {2,2},{6,3},{7,4},{28,5},{29,5},{5,6},{4,6},{123,7},
        {124,7},{35,8},{34,8},{250,8},{251,8},{254,8},{255,8},
        {31,14},{30,14},{29,14},{28,14},{27,14},{26,14},{25,14},
        {24,14},{23,14},{22,14},{21,14},{20,14},{19,14},{18,14},
        {17,14},{16,14},{24,15},{23,15},{22,15},{21,15},{20,15},
        {19,15},{18,15},{17,15},{16,15},
        {2,3},{6,5},{121,7},{39,8},{32,8},{22,13},{21,13},{31,15},
        {30,15},{29,15},{28,15},{27,15},{26,15},{25,15},{19,16},
        {18,16},{17,16},{16,16},
        {5,5},{7,7},{252,8},{12,10},{20,13},
        {7,5},{38,8},{28,12},{19,13},
        {6,6},{253,8},{18,12},
        {7,6},{4,9},{18,13},
        {6,7},{30,12},{20,16},
        {4,7},{21,12},
        {5,7},{17,12},
        {120,7},{17,13},
        {122,7},{16,13},
        {33,8},{26,16},
        {37,8},{25,16},
        {36,8},{24,16},
        {5,9},{23,16},
        {7,9},{22,16},
        {13,10},{21,16},
        {31,12},{26,12},{25,12},{23,12},{22,12},{31,13},{30,13},
        {29,13},{28,13},{27,13},{31,16},{30,16},{29,16},{28,16},{27,16},
        {1,6}, /* escape */
        {6,4}  /* end */
    };
    static const u8 levels[] = {40,18,5,4,3,3,3,2,2,2,2,2,2,2,2,2,2};
    int next = 2, run = 0, level = 1;
    for (unsigned i = 0; i < sizeof(codes)/sizeof(codes[0]); i++) {
        int at = 0;
        for (int j = codes[i].len - 1; j > 0; j--) {
            MpvNode *node = tree + at + ((codes[i].bits >> j) & 1);
            if (!node->index) {
                node->index = next;
                next += 2;
            }
            at = node->index;
        }
        tree[at + (codes[i].bits & 1)].value =
            run == 32 ? -1 : run == 33 ? -2 : (run << 8) | level;
        if (++level > (run < 17 ? levels[run] : 1)) {
            run++;
            level = 1;
        }
    }
}

static int subtree_bits(const MpvNode *tree, int index)
{
    if (index <= 0) return 0;
    int left = subtree_bits(tree, tree[index].index);
    int right = subtree_bits(tree, tree[index + 1].index);
    return 1 + (left > right ? left : right);
}

static MpvNode expand_code(const MpvNode *tree, int index, int bits, int width, int len)
{
    do {
        int bit = (bits >> --width) & 1;
        MpvNode node = tree[index + bit];
        ++len;
        if (node.index <= 0) return (MpvNode){node.index ? 255 : len, node.value};
        index = node.index;
    } while (width);
    return (MpvNode){0, index};
}

void mpv_expand(MpvVlc *vlc)
{
    MpvNode intra[256] = {0};
    intra_tree(intra);
    int used = 0;
    for (int id = 0; id < MPV_TREES; id++) {
        MpvTable *t = vlc->table + id;
        const MpvNode *tree = id == MPV_INTRA ? intra : mpv_plm_tree(id);
        t->second = vlc->second;
        for (int k = 0; k < 256; k++) {
            MpvNode node = expand_code(tree, 0, k, 8, 0);
            if (!node.index) {
                int width = subtree_bits(tree, node.value);
                t->first[k] = (MpvNode){width - 32, used};
                for (int j = 0; j < (1 << width); j++)
                    vlc->second[used++] = expand_code(tree, node.value, j, width, 8);
            } else {
                t->first[k] = node;
            }
        }
    }
}

/* H.262 B-12, B-13. Beyond the short codes each extra one adds a bit. */
static int dc_size(MpvBits *b, int chroma)
{
    static const u8 luma[] = {1, 2, 0, 3};
    int size = mpv_read(b, 2);
    if (!chroma) {
        if (size < 2) return luma[size];
        if (size == 2) return luma[2 + mpv_read(b, 1)];
        size = 4;
    } else if (size < 3) return size;
    while (size < 11 && mpv_read(b, 1)) size++;
    return size;
}

/* 上位 5 bit で幅 0〜2 の長さと差分 + 3 を引く。長い符号は連続する 1 を数える。 */
int mpv_dc(MpvBits *b, int chroma)
{
    static const u8 prefix[2][32] = {
        {0x32,0x32,0x32,0x32,0x34,0x34,0x34,0x34, 0x40,0x40,0x41,0x41,0x45,0x45,0x46,0x46,
         0x33,0x33,0x33,0x33},
        {0x23,0x23,0x23,0x23,0x23,0x23,0x23,0x23, 0x32,0x32,0x32,0x32,0x34,0x34,0x34,0x34,
         0x40,0x40,0x41,0x41,0x45,0x45,0x46,0x46}
    };
    int size, v;
    if (b->pos + 21 <= b->end) {
        uint32_t bits = mpv_window(b->p, b->pos);
        unsigned code = prefix[chroma][bits >> 27];
        if (code) {
            b->pos += code >> 4;
            return (code & 15) - 3;
        }
        int len;
        if (!chroma && bits < 0xc0000000u) {
            len = size = 3; /* 101 */
        } else {
            /* 幅 11 は終端の 0 が無い。 */
            int ones = __builtin_clz(~bits | (1u << (21 + !chroma)));
            size = ones + 1 + !chroma;
            len = ones + (size < 11);
        }
        b->pos += len + size;
        v = (bits << len) >> (32 - size);
    } else {
        /* 末尾は読取り順を保ち、足りなければ同じ位置で bad にする。 */
        size = dc_size(b, chroma);
        if (!size) return 0;
        v = mpv_read(b, size);
    }
    return v < (1 << (size - 1)) ? v + 1 - (1 << size) : v;
}

int mpv_block(MpvBits *b, const MpvTable *coeff, const u8 *scan,
              int mpeg1, int *dc, u32 *words)
{
    u32 *out = words;
    int pos = 0;
    if (dc) {
        *out++ = GFX2_MPEG_WORD(0, *dc);
        pos++;
    }
    if (b->bad) return 0;
    const u8 *p = b->p;
    u32 bit = b->pos, end = b->end;
    /* Only B-14 has a one-bit code (1s for the first coefficient). */
    u32 prefix = coeff->first[128].index == 1 ? 1u << 31 : 0;
    u32 b14 = dc ? prefix : 0;
    for (;;) {
        /* One load covers at least 25 bits, enough for VLC + sign (17). */
        u32 bits = mpv_window(p, bit);
        int level;
        if (bits & b14) {
            /* After the first coefficient: 10 ends the block, 11s is ±1. */
            if (!(bits & (1u << 30))) {
                bit += 2;
                if (bit > end) goto short_prefix;
                break;
            }
            if (bit + 3 > end) goto short_prefix;
            level = 1 - 2 * ((bits >> 29) & 1);
            bit += 3;
            goto emit;
        }
        int len;
        int code = mpv_lookup(coeff, bits, &len);
        if (code > 0 && len != 255) {
            bit += len + 1;
            if (bit > end) {
                /* Consume the code only if the sign alone is missing. */
                bit = bit - 1 == end ? end : bit - len - 1;
                goto short_input;
            }
            int sign = (int)(bits << len) >> 31;
            pos += code >> 8;
            level = ((code & 255) ^ sign) - sign;
        } else {
            if (len == 255 || bit + len > end) goto short_input;
            bit += len;
            if (!code) goto invalid;
            if (code == -2) break;
            /* Escape: run (6) and level (12 or 8 + optional 8) fit together.
               Advance only over complete fields, as in mpv_read. */
            if (bit + 6 > end) goto short_input;
            u32 extra = mpv_window(p, bit);
            pos += extra >> 26;
            bit += 6;
            if (mpeg1) {
                if (bit + 8 > end) goto short_input;
                level = (extra >> 18) & 255;
                bit += 8;
                if (!level || level == 128) {
                    if (bit + 8 > end) goto short_input;
                    level = (int)((extra >> 10) & 255) - 2 * level;
                    bit += 8;
                } else if (level > 128) level -= 256;
            } else {
                if (bit + 12 > end) goto short_input;
                level = (int)(extra << 6) >> 20;
                bit += 12;
            }
            if (!level || level == -2048) goto invalid;
        }
emit:
        if (pos >= 64) goto invalid;
        *out++ = GFX2_MPEG_WORD(scan[pos], level);
        pos++;
        b14 = prefix;
    }
    b->pos = bit;
    return out - words;

short_prefix:
    bit = end;
short_input:
    b->bad = 1;
invalid:
    b->pos = bit;
    return 0;
}

int mpv_motion(MpvBits *b, const MpvTable *t, int fcode, int prev)
{
    int code = mpv_symbol(b, t);
    if (!code) return prev;
    if (!fcode || fcode > 9) {
        b->bad = 1;
        return 0;
    }
    int r = fcode - 1, limit = 16 << r;
    int delta = (((code < 0 ? -code : code) - 1) << r) + 1;
    if (r) delta += mpv_read(b, r);
    int v = prev + (code < 0 ? -delta : delta);
    if (v >= limit) v -= 2 * limit;
    if (v < -limit) v += 2 * limit;
    return v;
}
