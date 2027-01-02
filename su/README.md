# Basa Pemrograman SOK

**SOK** (*Sunda Objektif Kreatif*) nyaéta basa pamrograman vérsi awal anu kecap paréntah jeung wangun kalimahna nyokot ilham tina basa Sunda sapopoé (basa Sunda loma). Berkas sumberna maké tungtung ngaran `.sok`.

 > **Kaayaan proyék:** vérsi `0.1.0`. Juru basa rujukan Python mangrupa palaksanaan anu stabil pikeun vérsi ieu; kompilator/mesin bytecode jeung palaksanaan asli C11 masih ékspérimén. Ieu rilis netepkeun kontrak basa awal anu kawates, lain SOK 1.0.

## Milih palaksanaan

| Palaksanaan | Kagunaan ayeuna | Wates anu kudu dipikanyaho |
|---|---|---|
| Juru basa rujukan Python | Nangtukeun harti paripolah basa ayeuna sarta miboga kamampuh panglengkepna | Merlukeun Python vérsi 3.10 atawa leuwih anyar |
| Kompilator jeung mesin bytecode Python | Jalur ngajalankeun anu masih ékspérimén | Ngarojong sabagian fitur; wangun anu teu dirojong bakal ditolak sacara écés |
| Palaksanaan asli C11 | Palaksanaan mandiri jeung paréntah terminal anu masih ékspérimén | Teu acan sarua lengkep jeung Python; tingali [daptar kasaluyuan](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md) |
| Mesin bytecode mandiri asli | Ngajalankeun berkas `.sokbc` anu geus dikompilasi | Teu bisa ngompilasi berkas sumber |

Pikeun diajar basana, mimitian ku juru basa rujukan Python. Paké palaksanaan asli lamun memang merlukeun jalur mandiri sarta daék narima wates-watesna.

## Masang jeung ngajalankeun maké Python

Merlukeun Python vérsi 3.10 atawa leuwih anyar.

```sh
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
```

Jalankeun rohangan paréntah interaktif ku paréntah `sok` atawa `python -m sok`. Rapihkeun kodeu ku `sok format examples/hello.sok`. Jalankeun pangladén basa ku `sok lsp` atawa `sok-lsp`.

Pikeun ngajalankeun sakabéh tés tina salinan gudang kodeu:

```sh
python -m unittest discover -s tests -v
```

Paréntah pamasangan di luhur masang proyék dina modeu édit tina salinan gudang kodeu. Éta lain pakét roda atawa sebaran binér vérsi tetep anu geus diterbitkeun.

## Program munggaran

```sok
tulis "Halo dunya!"

tetep ngaran = "SOK"
robah jumlah = 2
jumlah = jumlah + 3

mun jumlah >= 5 {
    tulis ngaran
    tulis "Wilujeng!"
} lain {
    tulis "Can cukup"
}

fungsi tambah(a, b) {
    balikeun a + b
}

tulis tambah(10, 20)
```

## Dasar-dasar basa

### Kecap paréntah

| Kecap | Hartina |
|---|---|
| `tulis` | Nuliskeun hiji ajén kana kaluaran baku |
| `tetep` | Nyieun ngaran anu teu meunang diganti deui |
| `robah` | Nyieun ngaran anu ajénna bisa dirobah |
| `mun` / `lain` | Sarat / bagian sabalikna |
| `salila` | Ngulang salila saratna bener |
| `keur` / `dina` | Ngideran unggal unsur dina kumpulan |
| `fungsi` / `balikeun` | Nyieun fungsi / mulangkeun ajén |
| `leres` / `salah` / `kosong` | Bener / salah / kosong |
| `jeung` / `atawa` / `teu` | AND / OR / NOT logika |
| `paké` | Ngamuat modul sumber lokal |

### Ngaran jeung ajén

`tetep` nyegah ngaganti deui ajén hiji ngaran. `robah` nyieun ngaran anu bisa dibéré ajén anyar.

```sok
tetep ngaran = "SOK"
robah angka = 10
angka = angka + 5
tulis angka
```

Palaksanaan rujukan Python ngarojong angka, téks, bener-salah, kosong, daptar, jeung kamus. Daptar jeung kamus tetep bisa dirobah sanajan disimpen dina ngaran `tetep`.

### Operator

- Itungan: `+`, `-`, `*`, `/`, `%`
- Babandingan: `==`, `!=`, `<`, `<=`, `>`, `>=`
- Logika: `jeung`, `atawa`, `teu`; tanda `!` ogé bisa dipaké pikeun NOT.
- Kumpulan: wangun daptar `[a, b]`, wangun kamus `{"konci": ajén}`, jeung nyokot unsur `data[index]`.

`jeung` jeung `atawa` henteu salawasna ngitung bagian katuhu lamun hasilna geus bisa ditangtukeun tina bagian kénca. Hasilna mangrupa ajén bener atawa salah dumasar kana sipat ajénna.

### Sarat jeung pangulangan

```sok
robah angka = 0
salila angka < 3 {
    tulis angka
    angka = angka + 1
}

tetep buah = ["Apel", "Jeruk", "Mangga"]
keur item dina buah {
    tulis item
}
```

Dina juru basa rujukan, pangulangan `keur` ngarojong daptar jeung téks. Ngaran pikeun unggal unsur teu meunang diganti sarta ngan aya dina rohangan blok éta.

### Fungsi

```sok
fungsi tambah(a, b) {
    balikeun a + b
}

tulis tambah(2, 3)
```

Fungsi narima argumén nurutkeun runtuyan posisina. Lamun mulangkeun tanpa nulis éksprési, hasilna `kosong`.

### Fungsi bawaan

Juru basa rujukan nyadiakeun fungsi bawaan ieu:

| Fungsi | Kagunaan |
|---|---|
| `panjang(ajén)` | Panjang téks, daptar, atawa kamus |
| `konci(kamus)` / `nilai(kamus)` | Konci / ajén dina kamus |
| `jinis(ajén)` | Ngaran jinis ajén SOK |
| `asupkeun(daptar, ajén)` / `cabut(daptar, indéks)` | Nambah / miceun unsur daptar |
| `gedekeun(téks)` / `leutikkeun(téks)` | Ngarobah kana aksara gedé / leutik |
| `potong(téks, pamisah)` | Mecah téks jadi daptar |
| `mutlak(angka)`, `buleudkeun(angka)` | Nilai mutlak / ngabuleudkeun |
| `handap(angka)` / `luhur(angka)` | Ngabuleudkeun ka handap / ka luhur |
| `pangluhurna(daptar)` / `panghandapna(daptar)` | Angka panggedéna / pangleutikna dina daptar anu henteu kosong |
| `rapihkeun(téks)`, `ganti(téks, heubeul, anyar)`, `aya(téks, bagian)` | Miceun spasi tungtung / ngaganti / mariksa ayana potongan téks |
| `kana_teks(ajén)` / `kana_angka(téks)` | Ngarobah kana téks / maca téks angka |

Lamun jumlah argumén atawa jinis ajénna salah, juru basa bakal mintonkeun kasalahan palaksanaan SOK. Kecap-kecap pasti dina pesen kasalahan can dijadikeun jangji antarbeungeut anu tetep.

## Modul

Paréntah `paké` ngamuat berkas sumber `.sok` anu padeukeut jeung berkas anu ngamuatna.

```sok
# matematika.sok
fungsi tambah(a, b) {
    balikeun a + b
}

# main.sok
paké matematika
tulis tambah(10, 20)
```

Pamuat modul Python jeung pamuat modul asli nyimpen modul anu hasil dimuat, nolak impor anu muter deui ka dirina sorangan, sarta nolak ngaran ékspor anu papaséaan. Pamuat asli ngan narima ngaran modul anu diwangun ku aksara ASCII sarta ngajaga jalur berkas sangkan tetep aya dina diréktori proyék. Pikeun néangan pustaka baku dina palaksanaan asli, kudu ditambahkeun pilihan `--stdlib DIR`. Ieu ngan pamuat modul lokal, lain pangatur pakét: can aya daptar pakét, panyusun kagumantungan, berkas katerangan pakét, atawa panangtuan vérsi.

## Palaksanaan asli C11

Palaksanaan asli diwangun misah sarta henteu merlukeun Python pikeun ngajalankeun binér hasil wangunanna. Tina diréktori utama gudang kodeu:

```sh
make -C runtime/native clean test
make -C runtime/native
./runtime/native/build/sok run examples/hello.sok
```

Pasang paréntah palaksanaan asli:

```sh
make -C runtime/native install PREFIX=/usr/local
```

Dina Termux, paké prefix anu misah sangkan paréntah asli `sok` henteu nimpa CLI Python: `native_prefix="$HOME/.local/sok-native"; make -C runtime/native install PREFIX="$native_prefix"`. Tambahkeun `"$native_prefix/bin"` ka hareup `PATH` ngan lamun rék maké CLI asli. Pikeun miceunana, paké prefix anu sarua: `make -C runtime/native uninstall PREFIX="$native_prefix"`.

Palaksanaan asli ngarojong sabagian fitur anu geus didaptarkeun, di antarana variabel, éksprési, sarat, pangulangan, fungsi, panutupan fungsi, daptar, kamus, nyokot jeung ngarobah unsur, fungsi bawaan, sarta modul lokal. Tapi éta **can sarua lengkep** jeung juru basa rujukan Python. Angka asli maké C `double`, konci kamus ngan narima téks, ari Unicode jeung sabagian paripolah fungsi bawaan masih béda. Baca [Katerangan Palaksanaan Asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md) jeung [Daptar Kasaluyuan Mesin Asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md) saméméh ngandelkeun paripolah husus palaksanaan asli.

**Pépéling pamasangan:** pakét Python jeung palaksanaan asli duanana masang paréntah anu ngaranna `sok`. Lamun dipasang dina diréktori `bin` anu sarua, pamasangan asli bakal nimpa paréntah Python; prosés uninstall asli ogé bakal mupus jalur `sok` éta. Tetepkeun CLI Python minangka pilihan utama, atawa pasang paréntah asli dina prefix anu béda, contona `make -C runtime/native install PREFIX="$HOME/.local/sok-native"`. Tambahkeun `"$HOME/.local/sok-native/bin"` ka hareup `PATH` ngan lamun rék maké CLI asli. Ngaran `sok-vm` jeung `sok-compile-vm` henteu papaséaan.

### Parabot bytecode

Wangunan palaksanaan asli nyadiakeun `sok-vm` pikeun ngajalankeun berkas bytecode `.sokbc` anu geus disusun. Éta henteu ngompilasi kodeu sumber. `sok-compile-vm` mangrupa jalur ékspérimén pikeun ngamimitian kompilator anu ngajalankeun panggerak kompilator tulisan SOK di jero mesin mandiri. Ieu **lain kamampuh ngawangun sakabéh pakakas ku dirina sorangan**: jasa palaksanaan asli jeung panyambung déskriptor masih dipaké.

## Tanda rojongan jeung kamapanjuran

- **Dirojong ku rujukan:** paripolah anu geus dilaksanakeun ku juru basa Python sarta dijelaskeun dina katerangan basa.
- **Ékspérimén:** mesin bytecode, palaksanaan asli, modul pustaka baku tulisan SOK, jeung komponén ngamimitian kompilator.
- **Can disadiakeun:** kasaluyuan lengkep antara Python jeung palaksanaan asli, daptar pakét, pustaka baku vérsi tetep anu dipasang otomatis, atawa kompilator anu ngawangun dirina sorangan.

## Katerangan basa lengkep

Baca [katerangan basa lengkep dina Basa Sunda](katerangan-basa.md) pikeun pedaran rinci ngeunaan ajén, operator jeung prioritasna, rohangan lingkup, kumpulan data, fungsi bawaan, modul, kasalahan, REPL, pangrapih kode, LSP, jeung wates unggal palaksanaan.

## Matriks palaksanaan

[Matriks palaksanaan jeung kamapanjuran](matriks-palaksanaan.md) ngabandingkeun rojongan fitur jeung wates unggal sasaran palaksanaan.

[Usulan kontrak kasaluyuan SOK 1.0](kontrak-kasaluyuan-v1.md) ngajelaskeun wengkuan sasaran stabil anu keur diusulkeun sarta misahkeunana ti jalur palaksanaan ékspérimén. Ieu masih usulan, lain jangji rilis anu geus ditarima.

## Rujukan paréntah terminal

Tingali [rujukan paréntah terminal Basa Sunda](rujukan-paréntah.md) pikeun paréntah Python jeung asli, rapih kodeu, bytecode, LSP, pamasangan, jeung status kaluar.

## Audit tatabasa jeung palaksanaan

Tingali [audit bukti tatabasa, opcode, jeung pungsi bawaan](audit-tatabasa-opcode-pungsi.md) pikeun daptar fitur jeung bukti tésna.

## Bacaan salajengna

- [Katerangan basa lengkep](katerangan-basa.md)
- [Katerangan lengkep basa utama](https://github.com/Rdentertainment/sok-language/blob/main/SPECIFICATION.md)
- [Katerangan palaksanaan asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Daptar kasaluyuan mesin asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md)
- [Wates komponén kompilator](https://github.com/Rdentertainment/sok-language/blob/main/compiler/README.md)
- [Rarancang ngamimitian kompilator](https://github.com/Rdentertainment/sok-language/blob/main/SELF_HOSTING_BOOTSTRAP.md)
- [Kesiapan rilis jeung pancén anu can réngsé](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
