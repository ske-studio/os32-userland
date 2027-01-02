# 上流と変更点

| 名前 | 版 | 許諾 | 場所 | 変更 | 原文 |
|---|---|---|---|---|---|
| VZ Editor | 不明 | BSD-3-Clause | `userland/cmds/edit/` | Copyright (c) 2024 vcraftjp。C に移植。公式版ではない。 | [許諾文](userland/cmds/edit/LICENSE.VZEditor) |
| [sbase](https://git.suckless.org/sbase) | `52f075d1fbaea818ae220cf90f800cde38d7fe44` | MIT/X、ISC、BSD | `lib/sbase/` | rev.c は 1 行変更 (UTF-8 の継続バイト判定)、cmp.c は 2 行追加 (読込みの緩衝域を 16 KiB に)、ほかは無改変。取り込みファイルを相対パス順に連結した SHA-256 `3e943555f030df683bc022fd3d03a3862a85c9073577663459e6ade9b34d2f18` | [許諾文](LICENSES/utils.txt) |
| [nkf](https://github.com/nurse/nkf) | 2.1.5 `96c33713fc32f160597eb792d97694cda082afc7` | zlib | `lib/nkf/` | 無改変。取り込みファイルを相対パス順に連結した SHA-256 `392be930a766652a0f74c0cfcd9defb4404d7c47b9f5e6cda7bfe0936c88b470` | [許諾文](LICENSES/utils.txt) |
| [zlib-1.2.11](https://github.com/madler/zlib) | `cacf7f1d4e3d44d871b605da3b647f07d718623f` | zlib | `lib/zlib/` | 無改変。追加分のみ (既存分は GCC 13.2.0 同梱版、lib/zlib/README.OS32 参照)を相対パス順に連結した SHA-256 `2f09e7662ef88a1dfe4f4923c97a5f9f8dc3b5596d1f9d0f07d1993c5b30a9f8` | [許諾文](LICENSES/utils.txt) |
| [ubase df.c](https://raw.githubusercontent.com/michaelforney/ubase/master/df.c) | master (2026-12-23 取得) | MIT/X | `df.c` | OS32 のマウント列挙・単位換算・引数処理に変更 | [LICENSE](lib/ubase/LICENSE) |
| microtar (rxi) | 0.1.0 (master 27076e1、2017) | MIT | `lib/microtar/microtar.{c,h}` | `microtar.c` に 4 点 (`MTAR_NO_STDIO`、octal 読み、フィールド長の上限、512B 単位の書き込み)。`microtar.h` は無改変。詳細は `lib/microtar/README.OS32` | `lib/microtar/LICENSE` |
| [pl_mpeg](https://github.com/phoboslab/pl_mpeg) | `c871f2b` | MIT | `lib/media/pl_mpeg/` (mplay、md_mpv は表と復号の流れを利用) | 無改変。[README.OS32](lib/media/pl_mpeg/README.OS32)。原文 /sys/licenses/pl_mpeg.txt | [許諾文](LICENSES/pl_mpeg.txt) |
| [minimp3](https://github.com/lieff/minimp3) | `928adbc` | CC0 | `lib/media/minimp3/` (mplay) | 無改変。SHA-256 `fd0653dd2fc64a508013bf1069259a1d83dd225ebbebc2971295f1249603bd4e`。原文 /sys/licenses/minimp3.txt | [許諾文](LICENSES/minimp3.txt) |
| [oxideav-ac3](https://github.com/OxideAV/oxideav-ac3) | `c0e5a9593fcf358421dfa2bbf8b0503fb96eafa9` | MIT | `lib/media/ac3/` (mplay) | C に書き直し、復号の AC-3 の道だけ。[README.OS32](lib/media/ac3/README.OS32)。原文 /sys/licenses/oxideav-ac3.txt | [許諾文](LICENSES/oxideav-ac3.txt) |
| [aacdec](https://android.googlesource.com/platform/frameworks/av/+/android-4.1.2_r1/media/libstagefright/codecs/aacdec/) | android-4.1.2_r1 | Apache-2.0 | `lib/media/aacdec/` (mplay・既定の配布物には入らない) | 変更点と SHA-256 は [README.OS32](lib/media/aacdec/README.OS32)。原文 /sys/licenses/aacdec.txt | [許諾文](LICENSES/aacdec.txt) |
| [h264bsd](https://github.com/oneam/h264bsd) | 42bcb5d | Apache-2.0 + MIT | `lib/media/h264bsd/` (mplay・既定の配布物には入らない) | 変更点と SHA-256 は [README.OS32](lib/media/h264bsd/README.OS32)。原文 /sys/licenses/h264bsd.txt | [許諾文](LICENSES/h264bsd.txt) |
| [nestegg](https://github.com/mozilla/nestegg) | `767aab25013acefbdcc6d68a2a7a2c9081303e3f` | ISC | `lib/media/nestegg/` (mplay) | 変更点と SHA-256 は [README.OS32](lib/media/nestegg/README.OS32)。原文 /sys/licenses/nestegg.txt | [許諾文](lib/media/nestegg/LICENSE) |
| [tremor](https://gitlab.xiph.org/xiph/tremor) | `820fb3237ea81af44c9cc468c8b4e20128e3e5ad` | BSD-3-Clause | `lib/media/tremor/` (mplay) | 上流のファイルは無改変。SHA-256 は [README.OS32](lib/media/tremor/README.OS32)。原文 /sys/licenses/tremor.txt | [許諾文](LICENSES/tremor.txt) |
| [libogg](https://github.com/xiph/ogg) | `06a5e0262cdc28aa4ae6797627a783b5010440f0` | BSD-3-Clause | `lib/media/ogg/` (mplay) | 上流のファイルは無改変。SHA-256 は [README.OS32](lib/media/ogg/README.OS32)。原文 /sys/licenses/libogg.txt | [許諾文](LICENSES/libogg.txt) |

Rust の標準ライブラリの一部が GUI アプリに静的にリンクされます。配布する許諾文は OS32 本体の `LICENSES/rust.txt` にあります。
