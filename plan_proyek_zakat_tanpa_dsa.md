# Plan Pengerjaan Project UAS: Sistem Hitung & Distribusi Zakat (C++ CLI)

**Mata Kuliah:** Fundamental Programming (C++)
**Program Studi:** S1 Ilmu Komputer — UNU Blitar
**Anggota Kelompok:**

1. **Azril**
2. **Anwar**
3. **Julia**

**Jadwal Presentasi & Wawancara:** 11 – 15 Januari 2027
**Target Selesai:** 10 Januari 2027 (H-1 gladi resik)

---

## 1. Gambaran Proyek

Program CLI (*Command Line Interface*) berbasis C++ yang membantu panitia zakat masjid, mushola, atau kampus dalam menghitung kewajiban zakat, mengelola data pemberi (*muzakki*) dan penerima (*mustahik*), menyerahkan dana yang wajib zakat ke **BaitulMaal**, serta menyalurkan dana tersebut secara merata.

Proyek ini khusus menggunakan **konsep dasar pemrograman C++** (tanpa materi *Data Structures & Algorithms* / DSA seperti `vector`, `queue`, atau algoritma *sorting*/*searching* lanjutan), sehingga memanfaatkan **array statis**, **`struct`**, **fungsi modular**, **percabangan**, **perulangan**, dan **`fstream`**.

- **Masalah:** Pencatatan zakat manual rawan kesalahan saat memeriksa nisab, menghitung nominal 2,5%, mendata pemberi/penerima, dan membagi bantuan secara merata.
- **Tujuan & Fitur Utama:**
  - **Perhitungan zakat:** Zakat Fitrah (uang/beras) dan Zakat Maal dengan pemeriksaan nisab 85 gram emas dan haul.
  - **BaitulMaal:** Menampung dana yang wajib disalurkan — fitrah uang dan zakat maal masuk kantong uang, fitrah beras masuk kantong beras.
  - **Pendataan:** Muzakki dan mustahik (8 asnaf, jenis bantuan `Uang`/`Beras`) menggunakan array statis.
  - **Distribusi & laporan:** Penyaluran paket tetap (Rp500.000 untuk uang, 2.500 gram untuk beras) per mustahik berdasarkan jenis bantuan, boleh beberapa sesi bila saldo mencukupi, rekap per asnaf, dan penyimpanan permanen otomatis ke file `.txt`.

### Alur dana

```text
Zakat Fitrah Uang ─┐
Zakat Maal wajib  ─┼─> BaitulMaal Uang ────> Mustahik jenis "Uang"
                   │
Zakat Fitrah Beras ───> BaitulMaal Beras ──> Mustahik jenis "Beras"

Zakat Maal tidak wajib ─> tidak dicatat, tidak masuk BaitulMaal
```

Ukuran beras **selalu ditampilkan dalam gram saja** (misalnya `2.500 gram`). Secara internal beras disimpan sebagai bilangan bulat gram (`long long`), bukan desimal.

---

## 2. Daftar Topik C++ Dasar yang Digunakan (Tanpa DSA)

- [ ] **Variabel, tipe data & `const`:** `long long` untuk Rupiah dan gram beras agar bebas selisih pecahan; `const` untuk kapasitas array, nisab emas (85 gram), dan nama file.
- [ ] **Array statis (1D):** `Muzakki[MAKS_DATA]`, `Mustahik[MAKS_DATA]`, `HasilDistribusi[MAKS_DATA]` beserta counter `jumlahMuzakki`, `jumlahMustahik`, `jumlahDistribusi`.
- [ ] **Struct (`struct`):** `Config`, `Muzakki`, `Mustahik`, `HasilDistribusi`, `BaitulMaal`, dan `DataZakat`.
- [ ] **Percabangan (`if-else` & `switch-case`):** Menu utama 1–6, submenu, jenis zakat, syarat nisab & haul, pemisahan penerima uang vs beras.
- [ ] **Perulangan (`do-while`, `for`, `while`):** Menu utama, validasi input, penjumlahan total, iterasi distribusi, laporan.
- [ ] **Fungsi modular:** Fungsi-fungsi kecil dengan tugas jelas (tanpa rekursif dan tanpa template).
- [ ] **File handling (`fstream`):** Simpan dan muat 4 file `.txt` (`data_muzakki.txt`, `data_mustahik.txt`, `data_distribusi.txt`, `config.txt`). **Autosave setelah setiap perubahan berhasil** — tidak ada file terpisah untuk BaitulMaal.

---

## 3. Struktur Menu Program (6 Menu Utama)

### Menu 1 — Input & Hitung Zakat (submenu)

```text
1. Input Zakat
2. Lihat Data Muzakki
0. Kembali
```

Aturan `Input Zakat`:

- **Fitrah-Uang:** `uang = jumlahJiwa × fitrahUangPerJiwa`.
- **Fitrah-Beras:** `berasGram = jumlahJiwa × fitrahBerasGramPerJiwa` (default 2500 gram per jiwa).
- **Maal:** nilai yang diinput pengguna **diasumsikan sudah berupa harta bersih** (setelah dikurangi kebutuhan dan utang di luar program), sehingga sistem langsung membandingkannya dengan nisab, lalu:
  - `nisab = 85 × hargaEmasPerGram`
  - wajib hanya jika `hartaBersih >= nisab` **dan** sudah haul (1 tahun)
  - jika wajib: `zakat = (hartaBersih × 25) / 1000`, dicatat sebagai record `Maal`, dan nominal zakat ditambahkan ke `baitulmaal.uang`
  - jika tidak wajib: tampilkan alasan, **tidak dicatat sama sekali**, saldo BaitulMaal tidak berubah
- Perubahan config (Menu 5) hanya memengaruhi pemeriksaan Maal berikutnya; record lama tidak dihitung ulang.

### Menu 2 — Kelola Data Mustahik (submenu: tambah / lihat / kembali)

Menambah dan menampilkan penerima beserta golongan **8 asnaf** dan **jenis bantuan** (`Uang` atau `Beras`). Setiap mustahik terdaftar untuk satu jenis bantuan saja.

### Menu 3 — Proses Distribusi Zakat (submenu: Uang / Beras / kembali)

- Pilih sesi berdasarkan jenis bantuan; sistem **paket tetap** global per jenis bantuan, bukan per asnaf dan bukan membagi habis saldo.
- Kandidat = mustahik sesuai jenis bantuan yang **belum pernah** menerima (dicek `sudahMenerima()`), disebut *penerima siap salur*.
- Jatah paket tetap: `JATAH_UANG_PER_MUSTAHIK = 500000` (Rp500.000) dan `JATAH_BERAS_PER_MUSTAHIK = 2500` gram.
- Tampilkan jumlah penerima siap salur, total dibutuhkan (`jatah × jumlahPenerimaSiapSalur`), dan saldo BaitulMaal saat ini.
- Jika `saldo < totalDibutuhkan`: tampilkan pesan saldo kurang beserta nominal kekurangannya, lalu batalkan seluruh distribusi.
- Jika saldo mencukupi: tampilkan sisa saldo setelah distribusi (`saldo − totalDibutuhkan`, tetap di BaitulMaal), minta konfirmasi, lalu setiap penerima dicatat menerima sebesar jatah paket.
- Boleh dilakukan **beberapa kali** (sesi berikutnya memakai saldo tersisa dan mustahik baru yang memenuhi syarat).
- Pengaman lain: batalkan bila tidak ada penerima siap salur atau kapasitas array distribusi tidak cukup untuk semua penerima sekaligus.
- Jika berhasil: kurangi saldo BaitulMaal sebesar `totalDibutuhkan`, catat `HasilDistribusi`, lalu autosave.

### Menu 4 — Laporan Rekapitulasi

Menampilkan terpisah menurut sumber dan penyaluran:

```text
Fitrah uang masuk       : ...
Zakat Maal wajib masuk  : ...
Total uang masuk        : ...
Fitrah beras masuk      : ... gram

Tersalurkan uang        : ...
Tersalurkan beras       : ... gram
Sisa BaitulMaal uang    : ...
Sisa BaitulMaal beras   : ... gram

Rekap per asnaf (8 golongan): jumlah penerima, total uang, total beras (gram)
```

Invarian yang harus selalu benar:

```text
sisa uang  = (fitrah uang + maal wajib) - tersalurkan uang
sisa beras = fitrah beras - tersalurkan beras
```

Nilai sisa pada laporan adalah saldo `baitulmaal` saat ini.

### Menu 5 — Pengaturan Acuan Harga

Ubah harga emas per gram, nominal fitrah uang per jiwa, dan takaran fitrah beras per jiwa **(gram)**. Semua nilai wajib `> 0` dan disimpan ke `config.txt`. Tampilan beras hanya dalam gram.

### Menu 6 — Keluar

Tidak menyimpan apa pun (semua perubahan sudah di-autosave). Program berakhir.

---

## 4. Rancangan Struktur Data (Berbasis Array Statis)

```cpp
// Konstanta kapasitas array & acuan zakat
const int MAKS_DATA          = 100;
const int JUMLAH_ASNAF       = 8;
const int NISAB_EMAS_GRAM    = 85;
const long long MAKS_NOMINAL = 1000000000000000LL; // cegah overflow
const long long MAKS_HARGA   = 1000000000LL;
const int MAKS_JIWA          = 100;

// Nama file penyimpanan permanen
const std::string FILE_MUZAKKI    = "data_muzakki.txt";
const std::string FILE_MUSTAHIK   = "data_mustahik.txt";
const std::string FILE_DISTRIBUSI = "data_distribusi.txt";
const std::string FILE_CONFIG     = "config.txt";

// Array statis daftar 8 golongan asnaf
const std::string DAFTAR_ASNAF[JUMLAH_ASNAF] = {
    "Fakir", "Miskin", "Amil", "Muallaf",
    "Riqab", "Gharimin", "Fisabilillah", "Ibnu Sabil"
};

// Menyimpan acuan harga yang dapat disesuaikan (Menu 5)
struct Config {
    long long hargaEmasPerGram;
    long long fitrahUangPerJiwa;
    long long fitrahBerasGramPerJiwa;  // gram per jiwa, default 2500
};

// Menyimpan saldo dana siap salur milik BaitulMaal
struct BaitulMaal {
    long long uang = 0;        // fitrah uang + zakat maal wajib - tersalurkan
    long long berasGram = 0;   // fitrah beras - tersalurkan (gram)
};

// Menyimpan data pemberi zakat & hasil perhitungannya (Menu 1)
// Catatan: record Maal hanya dibuat jika wajib zakat.
struct Muzakki {
    std::string id;            // contoh: MZ001
    std::string nama;
    std::string jenis;         // "Fitrah-Uang", "Fitrah-Beras", "Maal"
    int jumlahJiwa;            // 0 untuk Zakat Maal
    long long nominalUang;     // Rp yang masuk BaitulMaal (0 untuk fitrah beras)
    long long beratBerasGram;  // gram (0 selain fitrah beras)
    long long hartaMaal;       // harta BERSIH khusus Maal (input diasumsikan sudah bersih), 0 selain Maal
};

// Menyimpan data penerima zakat (Menu 2)
struct Mustahik {
    std::string id;            // contoh: MS001
    std::string nama;
    std::string asnaf;         // salah satu dari DAFTAR_ASNAF
    std::string jenisBantuan;  // "Uang" atau "Beras"
};

// Menyimpan riwayat penyaluran per penerima (Menu 3 & Menu 4)
struct HasilDistribusi {
    std::string idMustahik;
    std::string nama;
    std::string asnaf;
    std::string jenisBantuan;       // "Uang" atau "Beras"
    long long diterimaUang;         // Rp (0 jika menerima beras)
    long long diterimaBerasGram;    // gram (0 jika menerima uang)
};

// Wadah utama berbasis array statis & counter jumlah elemen
struct DataZakat {
    Muzakki muzakki[MAKS_DATA];
    int jumlahMuzakki = 0;

    Mustahik mustahik[MAKS_DATA];
    int jumlahMustahik = 0;

    HasilDistribusi distribusi[MAKS_DATA];
    int jumlahDistribusi = 0;

    BaitulMaal baitulmaal;
    Config config = {2500000LL, 50000LL, 2500LL};
};
```

**Saldo BaitulMaal** diperbarui saat input, distribusi, dan rekonstruksi setelah data dimuat. Tidak disimpan ke file tersendiri, melainkan dihitung ulang oleh `hitungUlangBaitulMaal()`:

```cpp
baitulmaal.uang      = totalMasukUang(data) - totalSalurUang(data);
baitulmaal.berasGram = totalMasukBerasGram(data) - totalSalurBerasGram(data);
```

### Format file

| File | Format per baris |
| :--- | :--- |
| `data_muzakki.txt` | `id\|nama\|jenis\|jumlahJiwa\|nominalUang\|beratBerasGram\|hartaMaal` |
| `data_mustahik.txt` | `id\|nama\|asnaf\|jenisBantuan` |
| `data_distribusi.txt` | `idMustahik\|nama\|asnaf\|jenisBantuan\|diterimaUang\|diterimaBerasGram` |
| `config.txt` | tiga angka `long long` dipisahkan spasi (harga emas, fitrah uang, fitrah beras gram) |

Aturan muat data:

- Seed awal hanya dibuat jika **keempat file tidak ada**, lalu langsung disimpan (autosave).
- Jika hanya `config.txt` yang hilang/rusak, gunakan nilai default dan file data lain tetap dimuat.
- Baris kosong dilewati diam-diam; baris dengan jumlah field/format tidak valid **dilaporkan ke `cerr`** (nomor baris + nama file) lalu dilewati. Bila total tersalurkan melebihi total masuk (misalnya file diedit manual), muat data menampilkan peringatan eksplisit dan saldo terkait dianggap `0`.
- Pembacaan berhenti setelah `MAKS_DATA` record.

---

## 5. Daftar Fungsi Modular (Tanpa DSA)

| Nama Fungsi | Pemilik | Tugas Utama |
| :--- | :--- | :--- |
| `bacaBaris()`, `keAngka()`, `bacaAngka()`, `bacaNominal()`, `bacaTeks()`, `bacaYaTidak()` | **Azril** | Membaca dan memvalidasi input (digit saja, dibatasi panjangnya sebelum konversi agar tidak overflow, hanya rentang yang diizinkan). |
| `formatRibuan()`, `rupiah()` | **Azril** | Memformat Rupiah (`Rp50.000`) dan gram (`2.500 gram`) dari `long long`. |
| `buatId()` | **Azril** | Membuat ID urut berformat `MZ001` / `MS001` dari counter saat ini. |
| `muatData()`, `simpanData()`, `seedDataAwal()`, `hitungUlangBaitulMaal()` | **Azril** | Memuat/menyimpan array ke 4 file `.txt`, membuat seed (hanya jika keempat file tidak ada), dan merekonstruksi saldo BaitulMaal setelah pemuatan. |
| `main()` | **Azril** | Alur utama dan `switch-case` menu 1–6. |
| `hitungZakatFitrah()`, `hitungZakatMaal()`, `menuInputZakat()`, `tampilkanMuzakki()` | **Anwar** | Menu 1: submenu input & lihat Muzakki. Maal wajib saja yang dicatat dan dananya ditambahkan ke `baitulmaal.uang`; yang tidak wajib tidak dicatat. |
| `jumlahkanNominalUang()`, `totalMasukUang()`, `totalMasukBerasGram()`, `totalSalurUang()`, `totalSalurBerasGram()`, `tampilkanLaporan()` | **Anwar** | Menghitung akumulasi per sumber dana (helper `jumlahkanNominalUang` berparameter jenis; kosong = semua) dan menampilkan rekap BaitulMaal + 8 asnaf + sisa kapasitas (Menu 4). |
| `menuPengaturan()` | **Anwar** | Mengubah harga emas dan acuan fitrah di `config`; takaran beras dalam gram (Menu 5). |
| `tampilkanMustahik()`, `tambahMustahik()`, `menuMustahik()` | **Julia** | Menambah dan menampilkan data penerima beserta asnaf & jenis bantuan (Menu 2). |
| `sudahMenerima()` | **Julia** | Mengecek dengan `for` apakah ID mustahik sudah ada di array `distribusi`. |
| `distribusiZakat()` | **Julia** | Menyalurkan paket tetap BaitulMaal per sesi (uang Rp500.000 / beras 2.500 gram per mustahik), memeriksa kecukupan saldo terhadap total kebutuhan, mengurangi saldo, menampilkan sisa saldo (Menu 3). |

Kesepakatan antarmuka: fungsi yang mengubah data menerima `DataZakat &`, fungsi baca-saja menerima `const DataZakat &`. Pemilik menu memanggil `simpanData()` setelah perubahan berhasil (**autosave**); jika gagal, tampilkan pesan error.

**Checklist antisipasi bug:**

- [ ] **Batas array:** cek kapasitas sebelum menambah satu data, dan cek `jumlahDistribusi + jumlahPenerima <= MAKS_DATA` sebelum distribusi *batch*.
- [ ] **Maal tidak wajib:** jangan buat record, jangan ubah saldo, jangan ubah file.
- [ ] **Overflow Maal:** validasi `harta <= MAKS_NOMINAL` sebelum menghitung `harta × 25`.
- [ ] **Pembagian nol:** batalkan distribusi jika `jumlahPenerima == 0`, `saldo == 0`, atau `jatah == 0`.
- [ ] **Satu penerima satu jenis:** `jenisBantuan` hanya `"Uang"`/`"Beras"`, dan `sudahMenerima()` mencegah pencatatan ganda.
- [ ] **BaitulMaal konsisten:** saldo hasil update saat runtime harus sama dengan hasil `hitungUlangBaitulMaal()` setelah reload.
- [ ] **Beras selalu gram:** semua field beras `long long` gram; tampilan hanya `"... gram"`, tidak ada satuan lain.
- [ ] **Input aman:** gunakan `getline()`, tolak karakter `|` pada nama agar format file tidak rusak.

---

## 6. Pembagian Tugas Kelompok

| Anggota | Fokus Utama | Bagian Kode |
| :--- | :--- | :--- |
| **Azril** | Struktur data, validasi, file handling, autosave & menu utama | Konstanta, `struct` (termasuk `BaitulMaal`), helper input/format/`buatId()`, `muatData()`/`simpanData()`/`seedDataAwal()`/`hitungUlangBaitulMaal()`, `main()` (Menu 6 = keluar). |
| **Anwar** | Perhitungan zakat, BaitulMaal (sisi pemasukan), laporan & pengaturan | `menuInputZakat()` + `tampilkanMuzakki()` (Menu 1), `tampilkanLaporan()` (Menu 4), `menuPengaturan()` (Menu 5). |
| **Julia** | Data mustahik & distribusi (sisi penyaluran BaitulMaal) | `menuMustahik()` (Menu 2), `sudahMenerima()`, `distribusiZakat()` (Menu 3). |

Tahapan integrasi: Azril membuat skeleton satu file yang sudah dapat dikompilasi (semua fungsi ada sebagai stub), kemudian Anwar dan Julia mengisi fungsi masing-masing secara paralel.

---

## 7. Jadwal Pengerjaan & Skenario Uji (Menuju 11–15 Jan 2027)

### Tahap pengerjaan

- [ ] **Tahap 0:** Bekukan struktur data, tanda tangan fungsi, format file, dan skeleton yang dapat dikompilasi.
- [ ] **Tahap 1:** Implementasikan `ZakatApp.cpp` array statis + 6 menu sesuai dokumen ini.
- [ ] **Tahap 2:** Compile dengan `g++ -Wall -Wextra -std=c++17 ZakatApp.cpp -o ZakatApp` hingga bebas error dan warning.
- [ ] **Tahap 3:** Jalankan skenario uji wajib dan ambil screenshot untuk laporan.
- [ ] **Tahap 4:** Perbarui flowchart, laporan PDF, slide presentasi, dan latihan wawancara.

### Skenario uji wajib

- [ ] Hapus semua file `.txt` → jalankan program → seed awal terbuat dan langsung tersimpan.
- [ ] Input Maal di bawah nisab dan di atas nisab tetapi belum haul → tampil tidak wajib, **jumlah record dan saldo BaitulMaal tidak berubah**.
- [ ] Input Maal tepat di nisab (harta bersih) + sudah haul → wajib, tercatat, zakat `(hartaBersih × 25) / 1000` masuk BaitulMaal.
- [ ] Input Maal berupa harta bersih Rp100.000.000 (diasumsikan utang/kebutuhan sudah dikurangi di luar program) dengan nisab terpenuhi + haul → zakat Rp2.500.000 tercatat; dan input harta bersih di bawah nisab → tidak dicatat.
- [ ] Input fitrah uang dan fitrah beras → total per sumber benar; beras tampil hanya dalam gram (mis. `2.500 gram`).
- [ ] Ubah harga emas di Menu 5 → record Maal lama tidak berubah nominal/statusnya.
- [ ] Tambah mustahik penerima **Uang** dan **Beras** dari asnaf berbeda.
- [ ] Distribusi Uang lalu Beras → setiap penerima menerima paket tetap (Rp500.000 / 2.500 gram), sisa saldo tetap di BaitulMaal, penerima tidak tercatat dua kali.
- [ ] Sesi dengan penerima siap salur terlalu banyak hingga `saldo < totalDibutuhkan` → pesan saldo kurang beserta nominal kekurangan tampil, distribusi batal, saldo tidak berubah.
- [ ] Distribusi kedua setelah mustahik baru ditambahkan → hanya mustahik baru yang menerima dari saldo tersisa.
- [ ] Jumlah penerima `0`, saldo `0`, dan `jatah == 0` → distribusi batal, saldo tidak berubah.
- [ ] Menu 1 submenu *Lihat Data Muzakki* menampilkan seluruh record yang tercatat.
- [ ] Menu 4: pastikan `fitrah uang + maal wajib = tersalurkan uang + sisa BaitulMaal uang` dan `fitrah beras = tersalurkan beras + sisa BaitulMaal beras`.
- [ ] Input huruf / `12abc` / karakter `|` → tertolak dengan rapi, tanpa loop tak berakhir.
- [ ] Setelah perubahan apa pun, tutup program dan buka ulang (tanpa Menu 6) → data tetap utuh berkat autosave; saldo BaitulMaal hasil muat sama dengan sebelum ditutup.
- [ ] Hapus hanya `config.txt` → config kembali ke default, file data lain tetap termuat.
