# Matriks Palaksanaan jeung Kamapanjuran SOK

**Dasar catetan:** kaayaan gudang kodeu sanggeus Gate B1 ditarima jeung provenance SOKBC v2 disaluyukeun tanggal 2026-12-23.  
**Kontrak basa:** juru basa rujukan Python jeung `SPECIFICATION.md` di diréktori utama.  
**Kaayaan rilis:** saméméh vérsi 1.0; euweuh fitur dina matriks ieu anu jadi jangji kamapanjuran SOK 1.0.

Matriks ieu ngabédakeun harti basa jeung kamampuh unggal sasaran palaksanaan. "Dirojong ku rujukan" hartina geus dilaksanakeun ku juru basa Python sarta dijelaskeun dina spésifikasi ayeuna. Éta henteu hartina kontrak basana geus dikonci. "Ékspérimén" hartina palaksanaanna geus aya, tapi cakupan fitur atawa kasaluyuanana can jadi jaminan anu tetep.

## Ringkesan sasaran palaksanaan

| Sasaran | Status | Pancén |
|---|---|---|
| Juru basa rujukan Python | **Dirojong ku rujukan; saméméh 1.0** | Jadi rujukan harti basa sarta palaksanaan anu panglengkepna |
| Kompilator jeung mesin bytecode Python | **Subset ékspérimén** | Ngompilasi jeung ngajalankeun wangun kodeu anu dirojong ngaliwatan mesin stack dina mémori |
| Palaksanaan asli C11 | **Subset ékspérimén** | Ngajalankeun kodeu sumber sacara mandiri ku lexer, parser, kompilator, validator, jeung mesin VM sorangan |
| Mesin bytecode asli (`sok-vm`) | **Ékspérimén** | Ngajalankeun berkas `.sokbc` anu geus divalidasi; henteu ngompilasi kodeu sumber |
| Bootstrap kompilator SOK (`sok-compile-vm`) | **Self-hosting dina subset Gate B1 anu geus disatujuan; ékspérimén di luar éta** | Genep tahap rebuild anu diisolasi ngawangun deui sakabéh salapan berkas sumber kompilator SOK; VM/codec C11 asli, orkestrasi CLI, jeung adaptasi déskriptor tetep jadi layanan host anu dipercaya |

## Matriks fitur

| Widang fitur | Juru basa rujukan Python | Mesin bytecode Python | Palaksanaan asli C11 |
|---|---|---|---|
| Lexer jeung parser kodeu sumber | Palaksanaan rujukan pikeun basa anu ditetepkeun | Maké kompilator anu dijieun ku Python; wangun anu teu dirojong ditolak nalika kompilasi | Lexer/parser asli; ngan subset anu geus didokuméntasikeun anu dilaksanakeun |
| Wangun ajén jeung literal | Angka, téks, boolean, `kosong`, daptar, kamus, fungsi | Ngarojong literal jeung wangun kumpulan/fungsi anu geus didaptarkeun | Ngarojong literal, ajén anu boga tanda jinis, daptar, kamus, jeung fungsi dina wates palaksanaan asli |
| Harti angka | Répréséntasi angka bulat jeung desimal Python | Ajén mesin VM anu dijieun ku Python; diuji béda-paripolahna pikeun subset anu didokuméntasikeun | C `double` / binary64; henteu sarua jeung angka bulat Python anu bisa gedé tanpa wates |
| Téks jeung Unicode | Paripolah string Python dina juru basa rujukan | Ngagunakeun ajén runtime Python pikeun operasi anu dirojong | UTF-8 pikeun jalur anu geus dilaksanakeun; can luyu lengkep jeung Unicode |
| Ngaran jeung rohangan lingkup | `tetep` teu bisa diganti, `robah` bisa diganti, rohangan blok léksikal | Deklarasi, parobahan ajén, rohangan lingkup, jeung closure léksikal dirojong | Lingkungan léksikal anu nyambung ka indungna, ngaran anu bisa/teu bisa dirobah, jeung closure geus dilaksanakeun |
| Sarat jeung pangulangan | `mun`/`lain`, `salila`, jeung `keur` pikeun daptar/téks | `mun`/`lain`, `salila`, jeung `keur` kaasup subset anu dirojong | `mun`/`lain`, `salila`, jeung `keur` pikeun daptar/téks geus didokuméntasikeun |
| Fungsi jeung closure | Parameter posisi, mulangkeun ajén, rekursi, closure léksikal | Fungsi pamaké, parameter posisi, mulangkeun ajén, rekursi, jeung closure léksikal | Fungsi, argumén posisi, mulangkeun ajén, rekursi/closure dina jalur asli anu geus dilaksanakeun |
| Daptar jeung indéks | Daptar anu bisa dirobah; indéks ti nol jeung ngarobah unsur | Literal daptar, indéks jero, jeung ngarobah unsur daptar | Daptar anu bisa dirobah, nyokot unsur, jeung ngarobah unsur |
| Kamus | Kamus anu bisa dirobah kalayan konci anu bisa dijadikeun konci | Literal kamus, indéks jero, jeung ngarobah unsur | Kamus anu bisa dirobah kalayan konci téks, angka, jeung boolean; konci obyék can dirojong |
| Fungsi bawaan | Sakabéh fungsi bawaan anu didaptarkeun dina katerangan basa | Paréntah nelepon fungsi bawaan geus aya; ulah nganggap sakabéh kaayaan hususna geus sarua | Ngawengku `nilai`; urutan konci/eusi kamus asli teu tangtu, béda jeung urutan diasupkeun dina Python; sababaraha paripolah séjén ogé béda |
| Modul sumber lokal | `paké`, cache, deteksi siklus, panolakan ngaran papaséaan, jeung panyalindungan diréktori proyék | Pamuatan modul henteu kaasup kana subset bytecode anu didokuméntasikeun | Pamuat lokal `paké`, cache, deteksi siklus, panolakan ngaran papaséaan, jeung panyalindungan diréktori proyék/pustaka |
| Pustaka baku | Pakakas inti mangrupa fungsi bawaan; modul SOK murni lain pakét Python anu stabil | Can aya pakét pustaka baku misah anu dipasang sacara stabil | Diréktori `stdlib/` ékspérimén; kudu dipilih ku `--stdlib DIR` |
| REPL | Dirojong ku `sok` jeung `python -m sok` | Teu disadiakeun ku mesin bytecode | Teu didaptarkeun minangka fitur palaksanaan asli |
| Pangrapih kodeu | `sok format`, `--check`, jeung `--stdout` | Teu disadiakeun ku mesin bytecode | Teu disadiakeun ku mesin asli |
| Pangladén basa | LSP awal: diagnostik, saran kecap/fungsi bawaan, jeung katerangan hover | Teu disadiakeun ku mesin bytecode | Teu disadiakeun ku mesin asli |
| Bytecode anu disimpen | Format mesin Python vérsi 1 aya dina mémori, lain ABI `.sokbc` asli | Format dina mémori vérsi 1 | Wadah `.sokbc` asli vérsi 2; `sok-vm` ngajalankeun berkasna tanpa ngompilasi kodeu sumber |
| Bukti konformansi | Tés konformansi tingkat basa jadi rujukan utama | Tés béda-paripolah ngawengku itungan, kontrol alur, kumpulan data, fungsi bawaan, fungsi pamaké, rekursi, jeung closure | Tés konformansi jeung béda-paripolah asli ngawengku paripolah anu dipilih; kasaluyuan lengkep can kabuktian |

## Wates kasaluyuan anu penting

1. **Python jadi rujukan harti basa.** Lamun hiji sasaran palaksanaan béda, paripolah juru basa Python jeung `SPECIFICATION.md` anu nangtukeun kontrak basa ayeuna.
2. **Palaksanaan asli lain gaganti anu sarua lengkep.** Éta maké angka binary64, narima konci kamus téks/angka/boolean tapi henteu obyék, sarta boga wates dina Unicode jeung sababaraha fungsi bawaan.
3. **Vérsi bytecode béda.** Format bytecode Python dina mémori vérsi 1 jeung format `.sokbc` asli vérsi 2 mangrupa dua format anu béda.
4. **Pamuatan modul gumantung kana sasaran.** Juru basa Python jeung pamuat asli boga paripolah modul lokal anu geus dijelaskeun. Subset mesin bytecode Python henteu ngajangjikeun pamuatan modul sumber.
5. **Pustaka baku SOK murni masih ékspérimén.** Éta mangrupa kodeu sumber dina gudang pikeun paréntah asli, kudu dipilih ku `--stdlib`, henteu dipasang atawa dibéré vérsi otomatis.
6. **Gate B1 geus lulus pikeun subset kompilator anu diwatesan dina 23 Désémber 2026.** Kompilator anu ditulis dina SOK ngawangun deui sakabéh salapan berkas sumberna ngaliwatan bootstrap genep tahap jeung korpus tés béda-paripolah anu geus dibekukeun. Klaim self-hosting ieu ngan pikeun kompilator dina wengkuan éta: VM C11 asli, codec, orkestrasi CLI, jeung adaptasi déskriptor tetep jadi layanan host anu dipercaya. Ieu henteu ngabuktikeun kasaluyuan basa lengkep atawa runtime anu ditulis ku SOK.

## Istilah kamapanjuran

- **Dirojong ku rujukan (saméméh 1.0):** paripolah anu geus dilaksanakeun ku juru basa Python sarta dijelaskeun dina `SPECIFICATION.md`; parobahan anu teu cocog masih bisa kajadian.
- **Ékspérimén:** palaksanaan geus aya, tapi cakupan, kasaluyuan, atawa distribusina can dijamin minangka kontrak anu stabil.
- **Teu disadiakeun / teu didokuméntasikeun:** teu aya klaim yén sasaran éta miboga kamampuh anu dimaksud dina wengkuan rilis ayeuna.
- **Rarancang:** henteu dipaké dina matriks ieu iwal aya rarancang nyata anu dicatet dina dokumén séjén.

Ayeuna can aya daptar fitur SOK 1.0 anu geus dikonci. Hiji fitur kakara bisa disebut stabil lamun hartina, rojongan sasaran, tés, kawijakan kasaluyuan, jeung dokuméntasi rilisna geus ditarima babarengan.

## Bacaan salajengna

- [Katerangan basa Sunda](katerangan-basa.md)
- [Katerangan pustaka baku Basa Sunda](pustaka-baku.md)
- [Kontrak palaksanaan asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Daptar kasaluyuan mesin asli](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md)
- [Pancén kesiapan rilis](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
