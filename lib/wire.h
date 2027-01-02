#pragma once   /* lib/wire.h: ファイルの中の並びを 1 バイトずつ読む。どの番地からでもよい。 */
static inline unsigned long be32(const unsigned char *p) { return (unsigned long)p[0] << 24 | (unsigned long)p[1] << 16 | (unsigned long)p[2] << 8 | p[3]; }
static inline unsigned short le16_rd(const void *v) { const unsigned char *p = v; return (unsigned short)(p[0] | p[1] << 8); }
static inline unsigned long le32_rd(const void *v) { const unsigned char *p = v; return p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24; }
