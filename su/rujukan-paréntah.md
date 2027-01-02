# Rujukan Paréntah Terminal SOK

Ieu kaca ngajelaskeun paréntah terminal anu ayeuna disadiakeun. Pikeun diajar basa, dianjurkeun ngamimitian ku paréntah rujukan Python. Paréntah palaksanaan asli masih ékspérimén sarta rojongan fiturna leuwih heureut.

## Paréntah rujukan Python

Pasang tina salinan gudang kodeu:

```sh
python -m pip install -e .
```

| Paréntah | Kagunaan |
|---|---|
| `sok berkas.sok` | Ngajalankeun berkas sumber ku juru basa rujukan Python |
| `sok` | Muka rohangan paréntah interaktif REPL |
| `python -m sok berkas.sok` | Ngajalankeun berkas sumber ngaliwatan modul Python |
| `python -m sok` | Muka REPL ngaliwatan modul Python |
| `sok bytecode berkas.sok` | Ngompilasi jeung ngajalankeun subset bytecode Python anu ékspérimén |
| `sok bytecode --disassemble berkas.sok` | Ngompilasi tuluy mintonkeun parentah bytecode tanpa ngajalankeunana |
| `sok format berkas.sok` | Ngarapihkeun berkas ku pangrapih kodeu anu konservatif |
| `sok format --check berkas.sok` | Mariksa rapihna kodeu tanpa ngarobah berkas |
| `sok format --stdout berkas.sok` | Mintonkeun hasil rapihan kana kaluaran baku |
| `sok lsp` | Ngamimitian pangladén Language Server Protocol awal |
| `sok-lsp` | Ngamimitian pangladén LSP anu sarua ngaliwatan paréntah anu dipasang |

Paréntah `sok` biasa maké juru basa Python, iwal lamun milih subparéntah `bytecode`, `format`, atawa `lsp`. Jalur bytecode masih ékspérimén sarta henteu ngagantikeun juru basa rujukan.

## Paréntah palaksanaan asli C11

Wangun tina diréktori utama gudang kodeu:

```sh
make -C runtime/native
```

Hasil wangunan aya dina `runtime/native/build/`.

| Paréntah | Kagunaan |
|---|---|
| `sok run berkas.sok` | Ngompilasi jeung ngajalankeun kodeu sumber ku palaksanaan asli mandiri |
| `sok run --stdlib DIR berkas.sok` | Ngajalankeun kodeu sumber kalayan diréktori panéangan pustaka baku anu dipilih |
| `sok compile-native --compiler DIR sumber.sok hasil.sokbc` | Ngompilasi sumber ku panggerak kompilator tulisan SOK sarta nyieun bytecode asli |
| `sok run-bytecode berkas.sokbc` | Ngajalankeun gambar bytecode asli anu geus disimpen |
| `sok run-bytecode --stdlib DIR berkas.sokbc` | Ngajalankeun bytecode kalayan diréktori panéangan modul bytecode anu dipilih |
| `sok-vm [--stdlib DIR] berkas.sokbc` | Ngajalankeun bytecode ku mesin mandiri anu ngan narima bytecode |
| `sok-compile-vm [--stdlib DIR] panggerak.sokbc sumber.sok hasil.sokbc` | Ngajalankeun panggerak kompilator tulisan SOK di jero mesin bytecode wungkul |

Paréntah `sok` asli can boga pilihan husus `--help` atawa `--version`. Lamun pamakéanana salah, paréntah bakal mintonkeun wangun pamakéan anu dirojong sarta mulangkeun status 64. Paréntah `sok-vm --help` jeung `sok-compile-vm --help` mintonkeun katerangan pamakéan.

### Masang palaksanaan asli

Pasang binér palaksanaan asli:

```sh
make -C runtime/native install PREFIX=/usr/local
```

Pikeun masang heula kana diréktori panampung, contona keur pakét jeung tés:

```sh
make -C runtime/native install DESTDIR=/tmp/sok-stage PREFIX=/usr/local
```

Pikeun miceunana, paké deui prefix jeung diréktori panampung anu sarua:

```sh
make -C runtime/native uninstall PREFIX=/usr/local
```

Dina Termux, paké prefix anu misah, contona `native_prefix="$HOME/.local/sok-native"; make -C runtime/native install PREFIX="$native_prefix"`, tuluy tambahkeun `"$native_prefix/bin"` ka hareup `PATH` ngan lamun rék milih CLI asli. Ulah maké `$PREFIX` umum Termux lamun pakét Python geus dipasang di dinya, sabab duanana masang paréntah anu ngaranna `sok`. Diréktori sumber `stdlib/` henteu otomatis dipasang; pilih sacara écés ku `--stdlib DIR`.

**Pépéling ngeunaan ngaran paréntah:** pamasangan Python jeung asli duanana nyadiakeun paréntah `sok`. Lamun dipasang dina diréktori `bin` anu sarua, pamasangan asli bakal nimpa CLI Python, ari uninstall asli bakal mupus jalur anu sarua. Tetepkeun CLI Python minangka pilihan utama, atawa paké prefix misah pikeun palaksanaan asli, contona `make -C runtime/native install PREFIX="$HOME/.local/sok-native"`, tuluy tambahkeun `"$HOME/.local/sok-native/bin"` ka hareup `PATH` ngan nalika rék maké CLI asli. `sok-vm` jeung `sok-compile-vm` henteu papaséaan.

## Status kaluar jeung diagnostik

- Pangajalankeun sumber Python mulangkeun status lain nol lamun aya kasalahan sumber, sintaksis, atawa palaksanaan.
- Paréntah asli maké status kaluar anu béda pikeun pamakéan anu salah, kasalahan sumber/bytecode, jeung kagagalan palaksanaan; kecap pasti dina diagnostik henteu dijamin tetep.
- Wangun bytecode atawa basa asli anu teu dirojong kudu ditolak sacara écés. Program anu hasil dina Python henteu otomatis hartina bakal hasil dina palaksanaan asli atawa bytecode.

## Kamapanjuran

Paréntah rujukan Python mangrupa antarbeungeut pangwangunan anu dirojong pikeun kontrak basa saméméh vérsi 1.0. Mesin bytecode Python jeung sakabéh paréntah asli masih ékspérimén. Can aya jaminan kasaluyuan paréntah terminal anu dikonci pikeun SOK 1.0.

## Bacaan salajengna

- [Pituduh mimiti Basa Sunda](README.md)
- [Katerangan basa Sunda](katerangan-basa.md)
- [Matriks palaksanaan jeung kamapanjuran](matriks-palaksanaan.md)
- [Kontrak palaksanaan asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Kesiapan rilis](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
