# Katerangan Basa Pamrograman SOK

**Édisi:** Basa Sunda  
**Kontrak basa:** juru basa rujukan Python anu ayeuna  
**Vérsi proyék:** `0.1.0` (kontrak rujukan Python; lain SOK 1.0)

Katerangan ieu ngajelaskeun paripolah basa anu ditetepkeun dina `SPECIFICATION.md` ayeuna. Juru basa Python jadi rujukan utama pikeun harti paripolah basa. Mesin bytecode Python jeung palaksanaan asli C11 mangrupa jalur ékspérimén anu misah; ulah nganggap paripolahna geus sarua.

## 1. Berkas sumber jeung wangun program

Berkas sumber SOK maké tungtung ngaran `.sok`. Hiji program diwangun ku paréntah jeung éksprési. Kurung kurawal dipaké pikeun ngawatesan blok. Titik koma henteu diwajibkeun. Baris anyar henteu jadi panangtukeun tungtung paréntah; tata basa jeung kurung kurawal anu nangtukeunana.

Koméntar dimimitian ku tanda `#` sarta lumangsung nepi ka tungtung éta baris.

```sok
# Ieu conto program saderhana
tetep salam = "Halo dunya!"
tulis salam
```

Ngaran dipaké pikeun nyebut variabel, parameter, jeung modul. Ngaran dimimitian ku hurup ASCII, garis handap (`_`), atawa `é`; karakter saterusna bisa ditambahan ku angka ASCII. Hurup Unicode séjén jeung angka non-ASCII can ditarima dina ngaran dina vérsi ieu. Kecap paréntah miboga harti husus dina basa SOK, ku kituna teu bisa dipaké minangka ngaran biasa.

## 2. Kecap paréntah

| Kecap | Harti |
|---|---|
| `tulis` | Nuliskeun hiji ajén kana kaluaran baku |
| `tetep` | Nyieun ngaran anu teu meunang diganti deui |
| `robah` | Nyieun ngaran anu ajénna bisa dirobah |
| `mun` / `lain` | Ngamimitian sarat / nyadiakeun bagian sabalikna |
| `salila` | Ngulang salila saratna dianggap bener |
| `keur` / `dina` | Ngideran unggal unsur dina kumpulan |
| `fungsi` / `balikeun` | Nyieun fungsi / mulangkeun hiji ajén |
| `leres` / `salah` / `kosong` | Bener / salah / euweuh ajén |
| `jeung` / `atawa` / `teu` | AND / OR / NOT logika |
| `paké` | Ngamuat modul sumber lokal |

Tanda operator unary `!` ogé ditarima minangka gaganti kecap `teu`.

## 3. Ajén jeung jinis data

Juru basa rujukan Python ngarojong:

- **Angka:** bilangan bulat jeung bilangan desimal maké répréséntasi angka Python.
- **Téks:** ajén tulisan anu ditulis ku tanda kekenteng.
- **Bener-salah:** `leres` jeung `salah`.
- **Kosong:** `kosong`.
- **Daptar:** runtuyan ajén anu miboga urutan, indéks dimimitian ti nol, sarta bisa dirobah.
- **Kamus:** kumpulan pasangan konci jeung ajén anu bisa dirobah.
- **Fungsi:** ajén anu bisa ditelepon.

Daptar jeung kamus bisa ngandung rupa-rupa jinis ajén. Ngaran anu dijieun ku `tetep` teu bisa dibéré ajén anyar, tapi éta henteu ngajadikeun daptar atawa kamus di jerona jadi teu bisa dirobah.

```sok
tetep aktip = leres
tetep barang = ["apel", 12, salah]
robah profil = {"kota": "Garut"}
profil["kota"] = "Bandung"
tulis barang[0]
tulis profil["kota"]
```

Konci kamus kudu mangrupa ajén anu bisa dijadikeun konci. Téks jeung angka mangrupa pilihan anu ilahar. Maca konci anu teu kapanggih bakal ngahasilkeun kasalahan palaksanaan. Nulis kana konci anu geus aya bakal ngaganti ajénna; konci anyar bakal ditambahkeun. Lamun hiji konci ditulis sababaraha kali dina wangun kamus, ajén anu pamungkas anu dipaké.

## 4. Ngaran, parobahan ajén, jeung rohangan lingkup

Paké `tetep ngaran = éksprési` pikeun ngaran anu teu meunang dibéré ajén anyar. Paké `robah ngaran = éksprési` lamun ajénna kudu bisa dirobah.

```sok
tetep basa = "SOK"
robah jumlah = 1
jumlah = jumlah + 1
tulis jumlah
```

Paréntah ngarobah ajén ngan bisa ngarobah ngaran anu geus aya sarta bisa dirobah. Éta henteu ngarobah ngaran anu teu bisa dirobah jadi ngaran anu bisa dirobah. Unggal blok boga rohangan lingkup sorangan. Blok di jero bisa maca ngaran ti blok luarna; parobahan kana ngaran luar bakal ngarobah éta ngaran lamun sipatna bisa dirobah. Ngaran anyar diasupkeun kana rohangan lingkup tempat éta dijieun.

Unggal puteran `salila` miboga rohangan blok sorangan. Unggal puteran `keur` ogé miboga rohangan blok sorangan. Ngaran pikeun unsur anu keur diideran teu bisa dirobah sarta ngan aya salila blok éta.

## 5. Éksprési jeung operator

| Golongan | Operator |
|---|---|
| OR logika | `atawa` |
| AND logika | `jeung` |
| Sarua atawa henteu | `==`, `!=` |
| Babandingan | `<`, `<=`, `>`, `>=` |
| Tambah jeung kurang | `+`, `-` |
| Kali, bagi, sésa bagi | `*`, `/`, `%` |
| Unary | `teu`, `!`, unary `-` |

Urutan prioritas ti panghandapna nyaéta OR, AND, sarua, babandingan, tambah/kurang, kali/bagi/sésa bagi, tuluy operator unary. Kurung biasa bisa dipaké pikeun netelakeun kelompok itungan.

Operator `jeung` jeung `atawa` bisa eureun ngitung bagian katuhu lamun hasilna geus bisa dipastikeun tina bagian kénca. Duanana ngarobah sipat bener-salah tina operand jadi hasil boolean.

```sok
tetep bisa_lanjut = leres jeung teu salah
tetep kudu_eureun = salah atawa bisa_lanjut
mun kudu_eureun {
    tulis "lanjut"
}
```

Sarat dina juru basa rujukan maké aturan truthiness. Operator NOT mulangkeun hasil boolean.

## 6. Paréntah sarat

Paréntah `mun` mariksa hiji sarat. Lamun saratna dianggap bener, blok kahiji dijalankeun. Bagian `lain` anu sipatna pilihan dijalankeun lamun saratna dianggap salah.

```sok
robah peunteun = 12
mun peunteun >= 10 {
    tulis "lulus"
} lain {
    tulis "can lulus"
}
```

## 7. Pangulangan

### Pangulangan salila

`salila` mariksa sarat saméméh unggal puteran. Eusi blok terus dijalankeun salila saratna dianggap bener.

```sok
robah indéks = 0
salila indéks < 3 {
    tulis indéks
    indéks = indéks + 1
}
```

### Ngideran kumpulan

`keur unsur dina kumpulan` ngideran daptar nurutkeun urutanana, atawa ngideran unggal karakter dina hiji téks. Jinis ajén séjén henteu bisa diideran dina vérsi ieu sarta bakal ngahasilkeun kasalahan palaksanaan. Kumpulan kosong henteu ngahasilkeun puteran.

```sok
tetep bungbuahan = ["Apel", "Jeruk", "Mangga"]
keur buah dina bungbuahan {
    tulis buah
}
```

Ngaran pikeun unsur anu keur diideran teu bisa dirobah sarta ngan aya dina blok puteran éta.

## 8. Daptar jeung nyokot unsur

Daptar ditulis ku kurung siku. Daptar miboga urutan, indéks dimimitian ti nol, sarta eusina bisa dirobah. Nyokot unsur dipaké pikeun maca ajén; paréntah nulis unsur dipaké pikeun ngarobah ajén anu geus aya.

```sok
tetep angka = [10, 20, 30]
tulis angka[0]

robah data = [1, 2, 3]
data[1] = 99
tulis data[1]
```

Téks bisa dicokot karakter individualna ku indéks pikeun dibaca. Indéks anu kaluar tina wates atawa operasi indéks anu teu sah bakal ngahasilkeun kasalahan palaksanaan. Daptar tetep bisa dirobah sanajan ngaran panyimpenna dijieun ku `tetep`.

## 9. Kamus

Wangun kamus maké kurung kurawal jeung pasangan konci-ajén:

```sok
tetep jalma = {
    "ngaran": "SOK",
    "umur": 1
}
tulis jalma["ngaran"]

robah setelan = {"tema": "poek"}
setelan["tema"] = "caang"
```

Kamus bisa dirobah. Maca konci anu teu aya bakal gagal nalika program dijalankeun. Nulis kana konci anu geus aya ngaganti ajénna; nulis kana konci anyar nambahan éntri. Lamun aya konci anu sarua dina hiji wangun kamus, ajén anu pamungkas anu dipaké. Juru basa rujukan narima konci anu bisa dijadikeun konci. Palaksanaan asli C11 narima konci téks, angka, jeung boolean; konci obyék can dirojong.

## 10. Fungsi

Fungsi dijieun ku kecap `fungsi`. Parameter ditarima nurutkeun urutan posisina. Paké `balikeun éksprési` pikeun mulangkeun ajén. Lamun mulangkeun tanpa éksprési, hasilna `kosong`.

```sok
fungsi tambah(a, b) {
    balikeun a + b
}
tulis tambah(2, 3)
```

Fungsi mangrupa ajén anu bisa ditelepon sarta bisa nyekel rohangan lingkup tempat fungsi dijieun. Palaksanaan rujukan ngarojong rekursi jeung closure. Jumlah argumén anu salah atawa operasi anu teu sah bakal ngahasilkeun kasalahan palaksanaan SOK.

## 11. Fungsi bawaan

Juru basa rujukan nyadiakeun ngaran global anu teu bisa ditimpa ku deklarasi biasa ieu. Jumlah argumén jeung jinis ajénna dipariksa.

| Fungsi | Kagunaan |
|---|---|
| `panjang(ajén)` | Panjang téks, daptar, atawa kamus |
| `konci(kamus)` | Daptar konci nurutkeun urutan diasupkeun |
| `nilai(kamus)` | Daptar ajén nurutkeun urutan diasupkeun |
| `jinis(ajén)` | Ngaran jinis: `angka`, `teks`, `boolean`, `kosong`, `list`, `kamus`, atawa `fungsi` |
| `asupkeun(daptar, ajén)` | Nambahkeun unsur; mulangkeun `kosong` |
| `cabut(daptar, indéks)` | Miceun jeung mulangkeun unsur dina indéks dimimitian ti nol |
| `gedekeun(téks)` / `leutikkeun(téks)` | Ngarobah jadi aksara gedé / leutik |
| `potong(téks, pamisah)` | Mecah téks; pamisah teu meunang kosong |
| `mutlak(angka)` | Nilai mutlak |
| `buleudkeun(angka)` | Ngabuleudkeun ka integer pangdeukeutna; angka satengah dibuleudkeun ngajauhan nol |
| `handap(angka)` / `luhur(angka)` | Ngabuleudkeun ka handap / ka luhur |
| `pangluhurna(daptar)` / `panghandapna(daptar)` | Angka panggedéna / pangleutikna dina daptar angka anu henteu kosong |
| `rapihkeun(téks)` | Miceun rohangan bodas di awal jeung ahir |
| `ganti(téks, heubeul, anyar)` | Ngaganti sakabéh kajadian téks heubeul |
| `aya(téks, bagian)` | Mariksa naha potongan téks aya |
| `kana_teks(ajén)` | Ngarobah angka, téks, boolean, atawa kosong jadi téks |
| `kana_angka(téks)` | Maca téks angka jadi integer lamun buleud, atawa angka desimal |

Fungsi angka nolak ajén boolean. Fungsi panggedéna/pangleutikna merlukeun daptar anu henteu kosong sarta eusina angka. `kana_teks` nulis boolean jadi `leres` atawa `salah`, sarta ajén kosong jadi `kosong`. `kana_angka` nolak téks anu lain angka jeung angka anu nilaina henteu kawates.

```sok
tulis mutlak(-8)
tulis buleudkeun(2.5)
tulis handap(3.9)
tulis luhur(3.1)
tulis pangluhurna([3, 9, 2])
tulis panghandapna([3, 9, 2])
tulis rapihkeun("  SOK  ")
tulis ganti("halo dunya", "dunya", "SOK")
tulis aya("halo dunya", "dunya")
tulis kana_teks(24)
tulis kana_angka("3.5")
```

## 12. Modul lokal

`paké ngaran_modul` ngamuat berkas `.sok` anu padeukeut jeung berkas sumber anu ngandung paréntah impor. Ngaran modul mangrupa hiji identifier. Kabéh deklarasi tingkat pangluhurna dina modul diasupkeun kana rohangan lingkup anu ngamuatna. Vérsi ayeuna can boga sintaksis alias rohangan ngaran.

```sok
# matematika.sok
fungsi tambah(a, b) {
    balikeun a + b
}

# main.sok
paké matematika
tulis tambah(10, 20)
```

Modul dijalankeun sakali pikeun unggal juru basa atawa pamuat, tuluy disimpen dina cache dumasar kana jalur berkas anu geus diréngsékeun. Impor deui maké modul anu aya dina cache. Ngaran anu diékspor dibagikeun, kaasup ajén anu bisa dirobah. Lamun aya ngaran impor anu papaséaan jeung ngaran lokal, impor ditolak. Impor anu muter deui ka dirina sorangan ogé ditolak.

Pamuat Python ngajaga sangkan jalur modul tetep aya di jero diréktori sumber titik asup; tautan simbolis anu nunjuk ka luar ditolak. Dina REPL, panéangan dimimitian ti diréktori gawé ayeuna. Pamuat asli masih ékspérimén, ngan narima ngaran modul ASCII, sarta boga jalur pustaka baku tambahan anu kudu dipilih ku `--stdlib DIR`. Mode sumber asli leuwih heula milih modul `.sokbc`, tuluy `.sok`; mesin bytecode mandiri ngan narima `.sokbc`. Ieu lain pangatur pakét: can aya daptar pakét, manifest, panyusun kagumantungan, atawa modél vérsi.

## 13. Kasalahan jeung posisi sumber

Kasalahan léksikal, sintaksis, jeung palaksanaan mintonkeun nomer baris jeung kolom anu dimimitian ti hiji. Posisi kasalahan léksikal nuduhkeun karakter anu teu dipikawanoh atawa tanda kekenteng awal dina téks anu teu ditutup. Posisi kasalahan sintaksis nuduhkeun token tempat prosés maca teu bisa diteruskeun. Posisi kasalahan palaksanaan nuduhkeun titik AST pangjerona anu patali jeung operasi anu gagal; dina éksprési gabungan, kolomna bisa nuduhkeun token pamungkas anu kabaca pikeun éta titik.

Pesen kasalahan palaksanaan ngawengku baris sumber jeung tanda panuduh kolom. Kecap-kecap pasti dina pesen kasalahan henteu dijamin tetep.

## 14. Rohangan paréntah interaktif (REPL)

Jalankeun `sok` atawa `python -m sok` tanpa ngaran berkas sumber pikeun muka REPL rujukan Python. Unggal paréntah anu diasupkeun maké lingkungan juru basa anu sarua, ku kituna ngaran jeung fungsi tetep aya antara hiji paréntah jeung paréntah saterusna. Kurung biasa, kurung siku, kurung kurawal, jeung téks anu can ditutup bisa diteruskeun dina sababaraha baris.

Ketik `keluar` atawa `exit` dina ajakan kosong pikeun kaluar. EOF ogé nutup REPL. Lamun aya paréntah sababaraha baris anu can réngsé nalika EOF, éta dilaporkeun minangka kasalahan asupan.

## 15. Pangrapih kode jeung pangladén basa

Paréntah rujukan nyadiakeun:

- `sok format file.sok`: ngaropéa indentasi dumasar kana tingkat kurung kurawal, miceun rohangan tungtung di luar téks sababaraha baris, sarta mastikeun aya baris anyar di tungtung berkas.
- `sok format --check file.sok`: mariksa rapihna kode tanpa ngarobah berkas.
- `sok format --stdout file.sok`: mintonkeun hasil rapihan kana kaluaran.
- `sok lsp` atawa `sok-lsp`: ngamimitian pangladén Language Server Protocol.

Pangrapih ngajaga koméntar jeung eusi téks; éta henteu ngarobah operator, éksprési, atawa susunan paréntah. LSP awal maké JSON-RPC ngaliwatan input/output baku sarta sinkronisasi sakabéh dokumén. Fitur anu aya ngawengku béwara muka/robah/nutup dokumén, diagnostik léksikal jeung sintaksis, saran kecap paréntah jeung fungsi bawaan, sarta katerangan nalika hover. Can aya saran ngaran dumasar kana harti program, ngarobah ngaran, indit ka asal definisi, rapih otomatis, atawa code action.

## 16. Sasaran palaksanaan jeung tingkat rojongan

| Sasaran | Status | Wates penting |
|---|---|---|
| Juru basa rujukan Python | Rujukan harti basa | Palaksanaan panglengkepna; merlukeun Python 3.10+ |
| Kompilator/mesin bytecode Python | Subset ékspérimén | Sintaksis anu teu dirojong ditolak nalika kompilasi |
| Palaksanaan asli C11 | Subset mandiri ékspérimén | Teu sarua lengkep jeung Python |
| `sok-vm` asli | Pangajalankeun bytecode ékspérimén | Ngajalankeun `.sokbc`; henteu ngompilasi kode sumber |
| `sok-compile-vm` | Jalur bootstrap ékspérimén | Lain kamampuh self-hosting lengkep |

Mesin bytecode Python boga vérsi format dina mémori sorangan, nyaéta vérsi 1. Wadah bytecode asli `.sokbc` maké vérsi format 2. Dua angka vérsi éta henteu silih ngagantikeun.

Palaksanaan asli maké angka C `double` sarta kamus anu narima konci téks, angka, jeung boolean. Konci obyék, paripolah Unicode lengkep, jeung sababaraha fungsi bawaan can dirojong atawa masih béda. Diréktori `stdlib/` mangrupa kode sumber SOK anu masih ékspérimén; pamaké palaksanaan asli kudu milihna sacara écés ku `sok run --stdlib DIR file.sok`. Pustaka éta can dipasang otomatis sarta can boga vérsi pakét anu tetep.

SOK can bisa ngawangun sakabéh pakakasna ku dirina sorangan. Jalur bootstrap masih merlukeun jasa palaksanaan asli jeung panyambung déskriptor. Ayana komponén kompilator anu ditulis ku SOK henteu jadi bukti yén kamampuh self-hosting geus kahontal.

## 17. Kawijakan kasaluyuan jeung tés konformansi

Saméméh vérsi 1.0, parobahan anu teu cocog jeung vérsi saméméhna masih diidinan sarta kudu dicatet dina changelog. Lamun conto jeung spésifikasi henteu sajalan, `SPECIFICATION.md` di diréktori utama anu jadi rujukan.

Tés konformansi program lengkep aya dina `tests/conformance/`. Jalankeun sakabéh tés Python tina salinan gudang kodeu:

```sh
python -m unittest discover -s tests -v
```

Tés unit pikeun hiji métode parser atawa juru basa wungkul henteu cukup pikeun ngabuktikeun hiji fitur basa geus luyu. Conto dina dokuméntasi kudu dijalankeun ku palaksanaan anu disebutkeun dina éta dokuméntasi saméméh nyieun klaim kesiapan rilis.

## Pustaka baku

Pedaran modul SOK murni anu masih ékspérimén aya dina [katerangan pustaka baku Basa Sunda](pustaka-baku.md). Modul ieu can jadi antarbeungeut anu vérsina tetep sarta can dipasang otomatis.

## Matriks palaksanaan jeung kamapanjuran

Tingali [matriks palaksanaan jeung kamapanjuran Basa Sunda](matriks-palaksanaan.md) pikeun ngabandingkeun fitur juru basa rujukan Python, mesin bytecode Python, jeung palaksanaan asli C11.

## Paréntah terminal

[Rujukan paréntah terminal Basa Sunda](rujukan-paréntah.md) ngajelaskeun paréntah Python jeung asli katut wates kamapanjuranna.

## Audit bukti palaksanaan

[Audit tatabasa, opcode, jeung pungsi bawaan](audit-tatabasa-opcode-pungsi.md) nyatet tatabasa rujukan, parentah mesin VM ékspérimén, jeung rujukan tés langsung.

## Bacaan salajengna

- [Pituduh mimiti](README.md)
- [Spésifikasi basa utama](https://github.com/Rdentertainment/sok-language/blob/main/SPECIFICATION.md)
- [Kontrak palaksanaan asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Daptar kasaluyuan mesin asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md)
- [Wates komponén kompilator](https://github.com/Rdentertainment/sok-language/blob/main/compiler/README.md)
- [Rarancang bootstrap](https://github.com/Rdentertainment/sok-language/blob/main/SELF_HOSTING_BOOTSTRAP.md)
- [Kesiapan rilis](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
