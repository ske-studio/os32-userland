# 上流と変更点

| 名前 | 版 | 許諾 | 場所 | 変更 | 原文 |
|---|---|---|---|---|---|
| [sbase](https://git.suckless.org/sbase) | `52f075d1fbaea818ae220cf90f800cde38d7fe44` | MIT/X、ISC、BSD | `lib/sbase/` | rev.c は 1 行変更 (UTF-8 の継続バイト判定)、cmp.c は 2 行追加 (読込みの緩衝域を 16 KiB に)、ほかは無改変。取り込みファイルを相対パス順に連結した SHA-256 `3e943555f030df683bc022fd3d03a3862a85c9073577663459e6ade9b34d2f18` | [許諾文](LICENSES/utils.txt) |
| [nkf](https://github.com/nurse/nkf) | 2.1.5 `96c33713fc32f160597eb792d97694cda082afc7` | zlib | `lib/nkf/` | 無改変。取り込みファイルを相対パス順に連結した SHA-256 `392be930a766652a0f74c0cfcd9defb4404d7c47b9f5e6cda7bfe0936c88b470` | [許諾文](LICENSES/utils.txt) |
| [zlib-1.2.11](https://github.com/madler/zlib) | `cacf7f1d4e3d44d871b605da3b647f07d718623f` | zlib | `lib/zlib/` | 無改変。追加分のみ (既存分は GCC 13.2.0 同梱版、lib/zlib/README.OS32 参照)を相対パス順に連結した SHA-256 `2f09e7662ef88a1dfe4f4923c97a5f9f8dc3b5596d1f9d0f07d1993c5b30a9f8` | [許諾文](LICENSES/utils.txt) |
| [ubase df.c](https://raw.githubusercontent.com/michaelforney/ubase/master/df.c) | master (2026-12-23 取得) | MIT/X | `df.c` | OS32 のマウント列挙・単位換算・引数処理に変更 | [LICENSE](lib/ubase/LICENSE) |
| microtar (rxi) | 0.1.0 (master 27076e1、2017) | MIT | `lib/microtar/microtar.{c,h}` | `microtar.c` に 4 点 (`MTAR_NO_STDIO`、octal 読み、フィールド長の上限、512B 単位の書き込み)。`microtar.h` は無改変。詳細は `lib/microtar/README.OS32` | `lib/microtar/LICENSE` |

Rust の標準ライブラリの一部が GUI アプリに静的にリンクされます。配布する許諾文は OS32 本体の `LICENSES/rust.txt` にあります。
