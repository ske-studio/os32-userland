# OS32 userland

OS32 のコマンドと man ページ、GUI アプリ。コマンド名は配置先に合わせて `/bin` は commands、`/usr/bin` は usr-commands、GUI アプリ名は apps に記す。上流の出所・変更点は THIRD_PARTY.md、許諾原文は LICENSES/、lib/*/LICENSE と各ソースを参照。

GNU Make、Python 3、対象の配布 SDK とクロスツールチェーンを用意する。
SDK は [OS32 本体](https://github.com/ske-studio/os32-v3) で `make sdk` (出力 `build/sdk`)、
PowerMac 用は `make ARCH=ppc PLATFORM=powermac sdk` (出力 `build/sdk-ppc`) で作る。

### Rust の GUI アプリ

SDK の `rust/rust-toolchain.toml` の channel を使い、`rustup toolchain install nightly-2026-04-29 --component rust-src` で準備する。
3 本のアプリに crates.io の依存はないが、初回は build-std が標準ライブラリの依存を取得するためネットワークが必要になる。
Cargo は更新時刻を見るので、SDK を替えたら外の木の `out/` を消してから組む。

外の木の `userland/rust/<名前>/` にアプリを置き、`apps` の各行を `RUST_APPS` に渡す。
`command.mk` が外の木の `sdk` と `userland/rust/libos32gui_stub` にシンボリックリンクを作る。
スタブはこの配置で `../../../sdk/rust/os32api` を参照する。

KAPI ABI の世代を上げる時だけ対応世代を更新する。関数の追加だけならそのまま組める。

OS32_SDK は展開した対象 SDK のルート (この木の `sdk` には置かない。組む時にリンクを張る名前)、CROSS_DIR は i386-elf、
PPC_CROSS_DIR は powerpc-elf のインストール先に設定する。

```sh
make OS32_TARGET=x86-pc98 OS32_SDK="$SDK_X86"
make OS32_TARGET=ppc-powermac OS32_SDK="$SDK_PPC"
```

文言には libos32msg.a と i18n/ を含む SDK が要る。命令固有の訳は assets/i18n/ の両 po に置き、common は SDK から取り込む。

出力は out/ 以下の機種名別。cal [MONTH YEAR] は月のカレンダーを表示し、
sleep SECONDS は指定秒数待つ。
