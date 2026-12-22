# Kontrak Kasaluyuan SOK 1.0 — Usulan

**Kaayaan:** usulan wengkuan rilis; can ditarima minangka kontrak ahir vérsi 1.0.  
**Dasar pamariksaan:** cabang `main` sanggeus PR #168, 22 Désémber 2026.

Usulan ieu ngawatesan rilis stabil munggaran kana paripolah anu miboga hiji palaksanaan rujukan sarta tés konformansi anu bisa dijalankeun. Jalur palaksanaan ékspérimén henteu otomatis dijadikeun jangji kasaluyuan.

## 1. Rujukan anu nangtukeun

Pikeun SOK 1.0:

1. Berkas utama `SPECIFICATION.md` nangtukeun harti basa.
2. Juru basa rujukan Python jadi palaksanaan utama pikeun harti éta.
3. `tests/conformance/` jadi kumpulan tés panarimaan tingkat basa. Parobahan spésifikasi anu ngarobah hasil program kudu dibarengan ku parobahan tés jeung dua édisi dokuméntasi.
4. Dokuméntasi basa Inggris jeung basa Sunda ngajelaskeun kontrak anu sarua dina édisi anu misah. Ulah ngahijikeun dua basa dina hiji kaca.

Paripolah anu henteu ditetepkeun atawa diuji dina kontrak anu geus ditarima henteu otomatis jadi jangji kasaluyuan.

## 2. Paripolah basa anu diusulkeun stabil

Sasaran stabil anu diusulkeun nyaéta juru basa rujukan Python, ngawengku:

- ngaran jeung ajén, operator, sipat bener-salah, sarat, pangulangan, fungsi, closure léksikal, daptar, kamus, jeung indéks;
- fungsi bawaan anu didaptarkeun dina `SPECIFICATION.md`, kaasup mariksa jumlah jeung jinis argumén sarta hasil anu geus dijelaskeun;
- pamuatan modul lokal ku `paké`, cache, panolakan siklus, panolakan ngaran ékspor anu papaséaan, jeung panyalindungan diréktori proyék;
- kamampuh REPL, pangrapih kodeu, jeung LSP awal anu geus dijelaskeun.

Paripolah juru basa rujukan jadi patokan harti basa. Kecap-kecap pesen kasalahan, wangun traceback, struktur AST internal, jeung rinci palaksanaan anu henteu didokuméntasikeun lain antarbeungeut anu dijangjikeun stabil.

### Kumpulan data jeung urutan kamus

Juru basa rujukan ngajaga urutan unsur kamus sakumaha urutan diasupkeun. Dina sasaran rujukan, `konci(kamus)` jeung `nilai(kamus)` mulangkeun konci jeung ajén nurutkeun urutan éta.

Palaksanaan asli C11 ayeuna ngan narima konci kamus mangrupa téks sarta maké urutan iterasi tabel hash anu henteu ditangtukeun. Hasil `konci` jeung `nilai` dina palaksanaan asli henteu ngajangjikeun urutan diasupkeun saperti Python. Ieu wates kasaluyuan palaksanaan asli anu écés; palaksanaan asli henteu kaasup kana sasaran stabil 1.0 anu diusulkeun.

## 3. Status unggal sasaran palaksanaan

| Sasaran | Status anu diusulkeun pikeun 1.0 | Kontrak |
|---|---|---|
| Juru basa rujukan Python | Sasaran stabil | Kudu luyu jeung spésifikasi anu ditarima sarta tés konformansi basa |
| Kompilator/mesin bytecode Python | Ékspérimén | Teu aya jangji kasaluyuan harti lengkep atawa ABI bytecode |
| Palaksanaan sumber C11 asli | Ékspérimén | Ngan subset anu geus dijelaskeun; béda angka, kamus, Unicode, fungsi bawaan, tampilan, jeung diagnostik masih aya |
| Mesin bytecode asli `.sokbc` | Ékspérimén | Format jeung paripolah runtime bisa robah saméméh ABI stabil ditetepkeun misah |
| Bootstrap kompilator SOK | Ékspérimén | Henteu ngabuktikeun yén SOK geus self-hosting |

Tés anu lulus dina hiji sasaran ngan ngabuktikeun paripolah anu diuji dina sasaran éta. Éta henteu ngabuktikeun yén sakabéh palaksanaan geus sarua.

## 4. Wates runtime jeung distribusi

- Pakét Python netepkeun sarat Python vérsi 3.10 atawa leuwih anyar.
- Bukti pamasangan bersih jeung tés ayeuna ngawengku CPython 3.10, 3.11, jeung 3.12 dina runner Linux GitHub Actions.
- Windows, macOS, vérsi Python séjén, arsitéktur séjén, jeung distribusi Linux séjén can diuji ku CI rilis anu sarua. Ulah nyebut éta platform geus diverifikasi pikeun vérsi 1.0 saméméh diuji.
- Diréktori `stdlib/` mangrupa kode sumber SOK ékspérimén. Éta can jadi pakét stabil anu dipasang otomatis sarta miboga vérsi.
- `paké` ngan pikeun ngamuat modul lokal, lain pangatur pakét. Can aya daptar pakét, panyusun kagumantungan, manifest, atawa panangtuan vérsi.

## 5. Usulan kawijakan self-hosting

Kamampuh self-hosting lengkep diusulkeun jadi tahap anu misah, lain sarat wajib pikeun SOK 1.0. Rilis 1.0 kudu ngajelaskeun bootstrap kompilator anu ayeuna kalayan bener sarta henteu meunang ngaku yén SOK geus bisa ngompilasi jeung ngawangun deui kompilatorna sorangan sacara bisa diulang.

Tahap self-hosting tetep can réngsé nepi ka sakabéh panarimaan dina `SELF_HOSTING_BOOTSTRAP.md` lulus, kaasup ngagunakeun kompilator SOK pikeun ngompilasi kodeu kompilatorna sorangan sarta ngawangun deui vérsi salajengna.

## 6. Sarat panarimaan rilis

Saméméh usulan ieu bisa dijadikeun kontrak ahir vérsi 1.0:

- [ ] Tilik jeung tarima wengkuan sasaran stabil: ngan juru basa rujukan Python.
- [ ] Mariksa unggal aturan normatif dina `SPECIFICATION.md` sangkan luyu jeung tés konformansi rujukan.
- [ ] Mastikeun unggal fungsi bawaan miboga tés hasil anu bener, jumlah argumén salah, jeung jinis argumén salah lamun éta kaayaan bisa lumangsung.
- [ ] Nangtukeun matriks sistem operasi, arsitéktur, jeung vérsi Python anu dirojong, tuluy ngajalankeun CI pamasangan bersih pikeun unggal eusina.
- [ ] Mariksa sakabéh conto basa Inggris jeung basa Sunda ku sasaran palaksanaan anu disebutkeun.
- [ ] Ngadokuméntasikeun wates sasaran ékspérimén dina dua édisi basa.
- [ ] Nambahkeun prosés pakét rilis, checksum, changelog, catetan rilis, jeung pamariksaan artefak anu bisa diulang.
- [ ] Ngajaga self-hosting jeung kasaluyuan asli lengkep minangka tujuan misah, iwal proyék sacara écés ngarobah kawijakan ieu.

Saméméh sakabéh sarat ditarima jeung diverifikasi, ieu dokumén tetep mangrupa usulan sarta status SOK 1.0 tetep NO-GO.
