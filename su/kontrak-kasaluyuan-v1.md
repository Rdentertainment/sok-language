# Kontrak Kasaluyuan SOK 1.0 — Wengkuan anu Disatujuan

**Kaayaan:** wengkuan kasaluyuan geus disatujuan ku nu boga proyék; sarat panarimaan rilis téknis masih kudu lulus.  
**Persetujuan nu boga proyék:** 23 Désémber 2026.  
**Dasar pamariksaan:** cabang `main` dina commit `6c6f26929caccf31a72389aeff565481e0b9ec5c`, 23 Désémber 2026.
**Tambahan palaksanaan engké:** palaksanaan asli ayeuna narima konci kamus téks, angka, jeung boolean sarta ngajaga urutan `konci`/`nilai`; konci obyék, kasaluyuan Unicode lengkep, jeung palaksanaan stabil lengkep can dirojong. Tambahan ieu henteu ngarobah wengkuan sasaran stabil anu geus disatujuan.

Usulan ieu ngawatesan rilis stabil munggaran kana paripolah anu miboga hiji palaksanaan rujukan sarta tés konformansi anu bisa dijalankeun. Jalur palaksanaan ékspérimén henteu otomatis dijadikeun jangji kasaluyuan.

## 1. Rujukan anu nangtukeun

Pikeun SOK 1.0:

1. Berkas utama `SPECIFICATION.md` nangtukeun harti basa.
2. Juru basa rujukan Python jadi palaksanaan utama pikeun harti éta.
3. `tests/conformance/` jadi kumpulan tés panarimaan tingkat basa. Parobahan spésifikasi anu ngarobah hasil program kudu dibarengan ku parobahan tés jeung dua édisi dokuméntasi.
4. Dokuméntasi basa Inggris jeung basa Sunda ngajelaskeun kontrak anu sarua dina édisi anu misah. Ulah ngahijikeun dua basa dina hiji kaca.

Paripolah anu henteu ditetepkeun atawa diuji dina kontrak anu geus ditarima henteu otomatis jadi jangji kasaluyuan.

## 2. Paripolah basa anu diusulkeun stabil

Sasaran stabil anu geus disatujuan nyaéta juru basa rujukan Python, ngawengku:

- ngaran jeung ajén, operator, sipat bener-salah, sarat, pangulangan, fungsi, closure léksikal, daptar, kamus, jeung indéks;
- fungsi bawaan anu didaptarkeun dina `SPECIFICATION.md`, kaasup mariksa jumlah jeung jinis argumén sarta hasil anu geus dijelaskeun;
- pamuatan modul lokal ku `paké`, cache, panolakan siklus, panolakan ngaran ékspor anu papaséaan, jeung panyalindungan diréktori proyék;
- kamampuh REPL, pangrapih kodeu, jeung LSP awal anu geus dijelaskeun.

Paripolah juru basa rujukan jadi patokan harti basa. Kecap-kecap pesen kasalahan, wangun traceback, struktur AST internal, jeung rinci palaksanaan anu henteu didokuméntasikeun lain antarbeungeut anu dijangjikeun stabil.

### Kumpulan data jeung urutan kamus

Juru basa rujukan ngajaga urutan unsur kamus sakumaha urutan diasupkeun. Dina sasaran rujukan, `konci(kamus)` jeung `nilai(kamus)` mulangkeun konci jeung ajén nurutkeun urutan éta.

Palaksanaan asli C11 narima konci kamus téks, angka, jeung boolean, tapi henteu konci obyék. Operasi `konci` jeung `nilai` ngajaga urutan diasupkeun asli pikeun konci anu dirojong; kasaluyuan urutan asli/Python can luar tina sasaran stabil. Ieu wates kasaluyuan palaksanaan asli anu écés; palaksanaan asli henteu kaasup kana sasaran stabil 1.0 anu diusulkeun.

## 3. Status unggal sasaran palaksanaan

| Sasaran | Status anu diusulkeun pikeun 1.0 | Kontrak |
|---|---|---|
| Juru basa rujukan Python | Sasaran stabil | Kudu luyu jeung spésifikasi anu ditarima sarta tés konformansi basa |
| Kompilator/mesin bytecode Python | Ékspérimén | Teu aya jangji kasaluyuan harti lengkep atawa ABI bytecode |
| Palaksanaan sumber C11 asli | Ékspérimén | Ngan subset anu geus dijelaskeun; béda angka, kamus, Unicode, fungsi bawaan, tampilan, jeung diagnostik masih aya |
| Mesin bytecode asli `.sokbc` | Ékspérimén | Format jeung paripolah runtime bisa robah saméméh ABI stabil ditetepkeun misah |
| Bootstrap kompilator SOK | Ékspérimén; self-hosting pikeun subset anu geus dibekukeun | Ngawangun deui salapan berkas sumber kompilator ku modul kompilator hasil SOK; VM/codec C11 asli tetep jadi layanan host; henteu ngajangjikeun kasaluyuan basa lengkep atawa kompilator stabil |

Tés anu lulus dina hiji sasaran ngan ngabuktikeun paripolah anu diuji dina sasaran éta. Éta henteu ngabuktikeun yén sakabéh palaksanaan geus sarua.

## 4. Wates runtime jeung distribusi

- Pakét Python netepkeun sarat Python vérsi 3.10 atawa leuwih anyar.
- Bukti tés juru basa rujukan ngawengku CPython 3.10–3.14 dina runner x86_64 GitHub Actions Ubuntu 22.04 jeung Ubuntu 24.04.
- Pamasangan wheel anu beresih geus diuji dina dua vérsi Ubuntu éta. Wheel jeung source distribution hasil prosés rilis geus dipasang sarta diuji dina lingkungan virtual anu beresih dina Ubuntu 24.04.
- Pamariksaan native strict C11, pamasangan staged, ASan, jeung UBSan dijalankeun dina Ubuntu 24.04; éta henteu ngalegaan jangji platform pikeun sasaran Python stabil.
- Windows, macOS, arsitéktur séjén, jeung distribusi Linux séjén can diverifikasi sarta henteu kaasup kana matriks rojongan SOK 1.0 anu geus disatujuan.
- Diréktori `stdlib/` mangrupa kode sumber SOK ékspérimén. Éta can jadi pakét stabil anu dipasang otomatis sarta miboga vérsi.
- `paké` ngan pikeun ngamuat modul lokal, lain pangatur pakét. Can aya daptar pakét, panyusun kagumantungan, manifest, atawa panangtuan vérsi.

## 5. Sarat self-hosting pikeun rilis

Kamampuh self-hosting anu sabenerna mangrupa sarat wajib saméméh rilis stabil SOK 1.0 munggaran. Ieu kaputusan rilis ti nu boga proyék sarta ngagantikeun sakabéh usulan saméméhna anu rék nunda self-hosting sanggeus vérsi 1.0.

Gate B1 geus lulus dina 23 Désémber 2026 pikeun subset kompilator bootstrap anu geus disatujuan ku nu boga proyék. Bootstrap genep tahap tina clean checkout ngawangun deui salapan berkas sumber kompilator: Tahap 1 nyieun seed native anu dipercaya, sedengkeun Tahap 2–6 maké modul bytecode SOK ti generasi saméméhna pikeun ngawangun deui sakabéh tangkal sumber kalayan hasil byte anu sarua. Kompilator Tahap 6 lulus 15 tés positif jeung lima tés panolakan semantik kompilator, 18 tés lexer, 13 tés parser éksprési, jeung 10 tés parser pernyataan. Mode bytecode-only jeung tés négatif fallback ngabuktikeun yén kompilasi sumber ku host C henteu dipaké deui sanggeus seed dipercaya. C tetep nyadiakeun native VM, codec, orkestrasi CLI, jeung adaptasi descriptor; Python ngan dipaké pikeun harness tés rujukan jeung provenance. Manifest ayeuna nyatet `self_hosting: true` pikeun kompilator SOK anu wengkuanana diwatesan ku subset ieu. Ieu henteu ngajangjikeun kasaluyuan basa lengkep, runtime anu ditulis dina SOK, atawa ABI kompilator/bytecode anu stabil. Kontrak kasaluyuan jeung matriks rojongan geus disatujuan, tapi rilis SOK 1.0 tetep NO-GO nepi ka pamariksaan normatif `SPECIFICATION.md` jeung sakabéh tés release candidate ahir lulus.

Saméméh B1 lulus, metadata pakét jeung status rilis kudu tetep pra-1.0 sarta teu meunang nyieun tag atawa rilis stabil.

## 6. Sarat panarimaan rilis

Wengkuan kontrak 1.0 geus disatujuan; sarat panarimaan rilis anu masih kudu diréngsékeun:

- [x] Nu boga proyék geus satuju kana wengkuan sasaran stabil: ngan juru basa rujukan Python (23 Désémber 2026).
- [ ] Ngaréngsékeun pamariksaan unggal aturan normatif dina `SPECIFICATION.md` sangkan luyu jeung tés konformansi rujukan.
- [x] Nambahkeun tés paripolah anu bener, jumlah argumén salah, jeung jinis argumén salah pikeun fungsi bawaan anu didokuméntasikeun; kaasup tés jinis jeung kaayaan husus.
- [x] Nangtukeun matriks rojongan anu geus disatujuan: CPython 3.10–3.14 dina Ubuntu 22.04/24.04 x86_64, sarta nguji sakabéh matriks ku CI.
- [x] Mariksa conto SOK dina unggal kaca dokuméntasi basa Inggris jeung basa Sunda ku juru basa rujukan Python.
- [x] Ngadokuméntasikeun wates sasaran ékspérimén dina dua édisi basa.
- [x] Nambahkeun pakét wheel jeung source distribution anu dipariksa tag/verisina, validasi Twine, checksum SHA-256, tés pamasangan artefak anu beresih, jeung ngahijikeun changelog.
- [x] Ngajaga kasaluyuan native lengkep minangka tujuan konformansi anu misah; netepkeun self-hosting anu sabenerna minangka sarat wajib rilis SOK 1.0.
- [x] Lulus sakabéh sarat panarimaan self-hosting Gate B1 dina `SELF_HOSTING_BOOTSTRAP.md` pikeun subset kompilator anu geus disatujuan (23 Désémber 2026).

Wengkuan kasaluyuan geus disatujuan ku nu boga proyék sarta Gate B1 geus lulus pikeun subset kompilator anu dibekukeun. Status SOK 1.0 tetep NO-GO nepi ka pamariksaan normatif spésifikasi jeung tés release candidate ahir lulus.

## 6. Wengkuan konformansi kompilator bootstrap anu geus dibekukeun (disatujuan ku nu boga proyék)

Bagian ieu ngajelaskeun subset anu ayeuna dirojong ku **kompilator bootstrap anu ditulis dina SOK**. Ieu lain klaim yén runtime C11 asli atawa mesin bytecode Python geus jadi sasaran stabil SOK 1.0. Sasaran palaksanaan stabil 1.0 anu geus disatujuan tetep juru basa rujukan Python.

### Wates léksikal

Lexer SOK ayeuna mikawanoh kecap konci `tulis`, `tetep`, `robah`, `mun`, `lain`, `salila`, `keur`, `dina`, `fungsi`, `paké`, `balikeun`, `leres`, `salah`, `kosong`, `jeung`, `atawa`, jeung `teu`; literal bilangan bulat jeung desimal; téks anu dikurung ku tanda petik tunggal atawa ganda; koméntar anu dimimitian ku `#`; baris anyar; sarta operator jeung tanda baca anu dipaké ku parser di handap.

Karakter identifier diwatesan ku hurup ASCII, angka sanggeus karakter kahiji, garis handap, jeung `é` (dipikabutuh pikeun kecap konci `paké`). Rojongan identifier Unicode XID lengkep can aya dina lexer bootstrap ieu. Eusi string bisa ngandung téks Unicode; éta henteu hartina identifier Unicode geus sarua rojonganana.

### Wates éksprési jeung pernyataan

Modul parser/kompilator SOK ayeuna nerapkeun subset kawates ieu:

- Literal, rujukan variabel, tanda kurung, négasi unary, jeung NOT logis.
- Operator aritmetika, babandingan, sarua-teu sarua, jeung logika short-circuit nurutkeun prioritasna.
- Pamanggilan fungsi, indexing, literal list, jeung literal dictionary.
- Impor modul, deklarasi immutable jeung mutable, pernyataan output, pernyataan éksprési, return, assignment variabel, jeung assignment ngaliwatan indeks.
- Déklarasi fungsi jeung parameter, blok nyarang, cabang `mun ... lain`, loop `salila`, jeung iterasi `keur ... dina`.

Pamariksaan semantik SOK ayeuna mariksa néangan ngaran dina lingkup, deklarasi ganda dina hiji lingkup, assignment deui kana binding immutable, variabel loop immutable, jeung posisi return. Ieu can nyieun inferensi tipe éksprési, mariksa jumlah argumén fungsi, atawa ngabuktikeun yén unggal jalur kontrol mulangkeun nilai. Antarbeungeut modul kompilator dihasilkeun pikeun daptar modul kompilator anu geus ditangtukeun; ieu lain panemuan ékspor dinamis umum pikeun sakabéh modul proyék.

### Bukti diferensial ayeuna

Bootstrap CI ngajalankeun driver Tahap 6 jeung tangkal modul Tahap 6 dina mode bytecode-only pikeun kumpulan tés kawates ieu:

| Kumpulan tés | Fixture ayeuna | Nu dibandingkeun |
|---|---:|---|
| `tests/test_sok_written_compiler.py` | 15 positif + 5 négatif | Hasil ahir dibandingkeun jeung juru basa rujukan Python; panolakan semantik jeung diagnostik anu dipilih |
| `tests/test_sok_written_lexer.py` | 18 | Jinis token, leksim, ajén, posisi, jeung kasalahan léksikal |
| `tests/test_sok_written_parser.py` | 13 | Wangun AST éksprési jeung lokasi kasalahan parsing |
| `tests/test_sok_written_statements.py` | 10 | Wangun AST pernyataan/blok jeung lokasi sumber |

Lima fixture négatif kompilator ayeuna ngawengku variabel anu teu kapanggih, assignment deui kana variabel immutable, deklarasi ganda, return di luar fungsi, jeung ngarobah variabel loop immutable. Jumlah ieu ngajelaskeun kumpulan tés ayeuna; lain bukti yén sakabéh grammar atawa semantik geus diuji lengkep.

### Pangaluaran jeung wates anu écés

Subset bootstrap ieu henteu ngajangjikeun kasaluyuan lengkep jeung juru basa rujukan Python, identifier Unicode lengkep, sakabéh grammar basa, pamariksaan tipe statis lengkep, validasi jumlah argumén fungsi, analisis return unggal jalur kontrol, antarbeungeut modul dinamis umum, ABI bytecode stabil, atawa paripolah runtime asli anu stabil. Sintaks jeung kasus semantik anu can dirojong kudu tetep jadi panolakan anu écés, lain disebut geus dirojong.

**Kaputusan nu boga proyék kacatet (23 Désémber 2026):** nu boga proyék geus satuju kana subset ieu, pangaluaranana, jeung daptar fixture kawates minangka wengkuan konformansi kompilator bootstrap Gate B1 anu geus dibekukeun, sarta sacara misah geus satuju kana kontrak kasaluyuan jeung matriks rojongan SOK 1.0. Gate B1 geus lulus pikeun subset kompilator ieu; manifest bootstrap nyatet `self_hosting: true` kalayan wengkuan anu écés diwatesan kana kompilator SOK. Rilis SOK 1.0 tetep NO-GO nepi ka pamariksaan normatif spésifikasi jeung tés release candidate ahir lulus.
