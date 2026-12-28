# Katerangan Pustaka Baku SOK

**Kaayaan:** modul sumber SOK murni anu masih ékspérimén pikeun palaksanaan asli C11.  
**Lokasi:** diréktori gudang kodeu `stdlib/`.  
**Pamuatan:** kudu dipilih sacara écés; henteu dipasang atawa kapanggih otomatis.

Modul-modul ieu mangrupa berkas sumber dina gudang kodeu, lain antarbeungeut pustaka baku anu geus boga vérsi tetep. Fungsi di handap ngajelaskeun palaksanaan sumber anu ayeuna. Éta gumantung kana subset anu dirojong ku palaksanaan asli, ku kituna ulah nganggap paripolahna sarua dina sakabéh sasaran palaksanaan.

## Ngamuat modul

Ti diréktori utama gudang kodeu:

```sh
make -C runtime/native
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

Program anu ngamuat modul bisa maké paréntah `paké ngaran_modul`. Paréntah palaksanaan asli néangan heula dina diréktori berkas anu ngamuat, tuluy dina diréktori pustaka baku anu dipilih ku pilihan paréntah.

## Modul jeung fungsina

### `dasar.sok`

Fungsi kumpulan data anu dipaké ku modul séjén.

| Fungsi | Kontrak |
|---|---|
| `jumlahkeun(angka)` | Nambahkeun unggal angka anu diideran dina hiji daptar, tuluy mulangkeun jumlahna. Itungan dimimitian ti nol sarta palaksanaanana henteu mariksa jinis unggal unsur sacara ketat. |

### `matematika.sok`

Ngamuat modul `dasar`.

| Fungsi | Kontrak |
|---|---|
| `tambah(a, b)` | Mulangkeun hasil `a + b`. |
| `kuadrat(angka)` | Mulangkeun angka dikali ku angka éta sorangan. |
| `kubik(angka)` | Mulangkeun angka dikali ku angka éta sorangan nepi ka tilu kali. |
| `rata_rata(angka)` | Mulangkeun `kosong` lamun daptar kosong; lamun henteu, mulangkeun `jumlahkeun(angka) / panjang(angka)`. |

### `teks.sok`

| Fungsi | Kontrak |
|---|---|
| `gabungkeun(daftar, pamisah)` | Ngarobah unggal unsur jadi téks ku `kana_teks`, tuluy ngahijikeunana maké téks pamisah. Daptar kosong ngahasilkeun téks kosong. |

### `koleksi.sok`

| Fungsi | Kontrak |
|---|---|
| `salin_daptar(daptar)` | Mulangkeun daptar anyar anu eusina sarua sarta urutanana tetep. |
| `balikkeun_daptar(daptar)` | Mulangkeun daptar anyar anu urutan eusina dibalikkeun. |
| `gabungkeun_daptar(kahiji, kadua)` | Mulangkeun daptar anyar anu eusina daptar kahiji dituturkeun ku daptar kadua. |

Fungsi ieu nyieun daptar luar anu anyar. Éta henteu nyalin deui unsur di jero daptar sacara jero.

### `angka.sok`

| Fungsi | Kontrak |
|---|---|
| `genap(angka)` | Mulangkeun bener lamun `angka % 2 == 0`. |
| `ganjil(angka)` | Mulangkeun bener lamun `angka % 2 != 0`. |
| `faktorial(angka)` | Mulangkeun hasil kali angka ti 1 nepi ka ajén asupan. Asupan négatif mulangkeun `kosong`; nol mulangkeun 1. |
| `prima(angka)` | Mariksa naha angka kaasup bilangan prima ku nguji pembagi salila `pembagi * pembagi <= angka`. Ajén 1 atawa leuwih leutik mulangkeun `salah`. |
| `barisan_fibonacci(jumlah)` | Mulangkeun runtuyan Fibonacci kahiji anu dimimitian ti 0. Jumlah nol atawa négatif mulangkeun daptar kosong. |

Fungsi angka ngarepkeun asupan anu wangunna angka bulat lamun algoritmana merlukeun, tapi henteu mariksa jinis angka bulat sacara ketat. Ulah ngandelkeun ayana validasi otomatis, panyalindungan overflow, atawa kontrak kasalahan anu tetep.

## Kamapanjuran jeung wates

- Modul-modul ieu masih ékspérimén sarta can boga jaminan kasaluyuan vérsi semantik.
- Modul henteu otomatis dipasang babarengan jeung binér palaksanaan asli.
- Pilih diréktori sumberna sacara écés ku `--stdlib DIR`.
- Palaksanaan asli ayeuna maké angka C `double` sarta narima konci kamus téks, angka, jeung boolean; konci obyék can dirojong. Tingali [kontrak palaksanaan asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md).
- Pustaka ieu lain pangatur pakét sarta henteu nyadiakeun daptar pakét, manifest, panyusun kagumantungan, atawa panangtuan vérsi.
- Uji paripolah modul ku palaksanaan jeung vérsi anu sarua jeung anu dipaké ku aplikasi.

## Bacaan salajengna

- [Pituduh mimiti Basa Sunda](README.md)
- [Katerangan basa Sunda](katerangan-basa.md)
- [Kontrak palaksanaan asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Pedaran sumber pustaka baku](https://github.com/Rdentertainment/sok-language/blob/main/stdlib/README.md)
