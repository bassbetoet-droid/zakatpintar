# Sistem Hitung & Distribusi Zakat (ZakatApp)

Program CLI (*Command Line Interface*) berbasis **C++** untuk membantu panitia zakat menghitung kewajiban zakat, mendata pemberi (*muzakki*) dan penerima (*mustahik*), menampung dana wajib salur di **BaitulMaal**, serta menyalurkan dana tersebut secara merata.

Proyek UAS **Fundamental Programming** — S1 Ilmu Komputer, UNU Blitar.

**Kelompok:** Azril · Anwar · Julia

> Seluruh perhitungan memakai konsep dasar C++ (array statis, `struct`, fungsi modular, percabangan, perulangan, `fstream`) tanpa materi DSA (`vector`, sorting, searching lanjutan, dan sebagainya).

---

## Fitur Utama

- **Zakat Fitrah (uang & beras)** — dihitung per jiwa dari acuan yang dapat diubah di Menu 5. Beras selalu disimpan dan ditampilkan dalam **gram**.
- **Zakat Maal** — nilai yang diinput pengguna **diasumsikan sudah berupa harta bersih** (utang dan kebutuhan pokok dianggap sudah dikurangi di luar program), langsung dibandingkan dengan nisab 85 gram emas dan syarat *haul* 1 tahun. Maal yang tidak wajib **tidak dicatat**.
- **BaitulMaal** — menampung dana siap salur: kantong uang (fitrah uang + zakat maal wajib) dan kantong beras (fitrah beras).
- **Pendataan mustahik** berdasarkan 8 golongan asnaf dan jenis bantuan (`Uang`/`Beras`).
- **Distribusi paket tetap** per sesi berdasarkan jenis bantuan (Rp500.000 per mustahik untuk uang, 2.500 gram per mustahik untuk beras), boleh dilakukan beberapa kali bila saldo mencukupi, dengan sisa saldo tetap menjadi saldo BaitulMaal.
- **Laporan rekapitulasi** per sumber dana dan per asnaf.
- **Autosave** ke file `.txt` setelah setiap perubahan berhasil — data tetap utuh meski program ditutup tanpa Menu 6.

---

## Cara Mengompilasi & Menjalankan

Persyaratan: compiler C++ (`g++`, misalnya dari MinGW) tersedia di `PATH`.

Di PowerShell, dari folder proyek ini:

```powershell
g++ -Wall -Wextra -std=c++17 ZakatApp.cpp -o ZakatApp.exe
.\ZakatApp.exe
```

> **Catatan:** nama file sumber harus persis `ZakatApp.cpp` (huruf `A` besar). Kesalahan huruf akan menghasilkan error `No such file or directory`. Tanda `.\` wajib dipakai di PowerShell saat menjalankan program.

Pada Linux/macOS:

```bash
g++ -Wall -Wextra -std=c++17 ZakatApp.cpp -o ZakatApp
./ZakatApp
```

Saat pertama kali dijalankan, program membuat **data contoh awal (seed)** dan langsung menyimpannya jika keempat file data belum ada. File data dibuat di folder kerja tempat program dijalankan.

---

## Menu Program

```text
1. Input & Hitung Zakat (Muzakki)   → submenu: Input Zakat / Lihat Data Muzakki
2. Kelola Data Mustahik             → submenu: Tambah / Lihat / Kembali
3. Proses Distribusi Zakat          → submenu: Distribusi Uang / Beras / Kembali
4. Laporan Rekapitulasi
5. Pengaturan Acuan Harga           → harga emas, fitrah uang, takaran beras (gram)
6. Keluar
```

### 1. Input & Hitung Zakat

- **Fitrah Uang:** `jumlahJiwa × fitrahUangPerJiwa`, masuk BaitulMaal uang.
- **Fitrah Beras:** `jumlahJiwa × fitrahBerasGramPerJiwa` (default **2.500 gram/jiwa**), masuk BaitulMaal beras.
- **Zakat Maal:**

  Nilai harta yang dimasukkan pengguna diasumsikan **sudah merupakan harta bersih** (setelah dikurangi kebutuhan dan utang di luar program), sehingga sistem langsung membandingkannya dengan nisab:

  ```text
  nisab = 85 × hargaEmasPerGram
  wajib = (hartaBersih ≥ nisab) dan sudah haul (1 tahun)
  zakat = (hartaBersih × 25) / 1000        ← 2,5% dari harta bersih
  ```

  Contoh: harta bersih Rp100.000.000 → zakat = 2,5% × Rp100.000.000 = **Rp2.500.000**.
  Maal yang wajib dicatat dan dananya masuk BaitulMaal; yang tidak wajib hanya ditampilkan alasannya dan **tidak dicatat**.

### 2. Kelola Data Mustahik

Mustahik terdaftar pada satu golongan dari **8 asnaf** (Fakir, Miskin, Amil, Muallaf, Riqab, Gharimin, Fisabilillah, Ibnu Sabil) dan satu jenis bantuan (`Uang` atau `Beras`).

### 3. Proses Distribusi Zakat

- Kandidat (*penerima siap salur*) adalah mustahik sesuai jenis bantuan yang **belum pernah** menerima.
- Sistem **paket tetap**: setiap penerima menerima `JATAH_UANG_PER_MUSTAHIK` = Rp500.000 (sesi uang) atau `JATAH_BERAS_PER_MUSTAHIK` = 2.500 gram (sesi beras). Program menampilkan jumlah penerima, `totalDibutuhkan = jatah × jumlahPenerimaSiapSalur`, dan saldo BaitulMaal saat ini.
- Bila `saldo < totalDibutuhkan`, program menampilkan pesan saldo kurang beserta **nominal kekurangannya** dan membatalkan distribusi tanpa mengubah saldo.
- Bila saldo mencukupi, program menampilkan sisa saldo setelah distribusi (`saldo − totalDibutuhkan`, tetap di BaitulMaal), meminta konfirmasi, mencatat setiap penerima sebesar jatah paket, lalu autosave. Distribusi juga dibatalkan bila tidak ada penerima siap salur atau kapasitas data distribusi tidak cukup.
- Boleh dijalankan berkali-kali; sesi berikutnya hanya membagikan mustahik baru yang memenuhi syarat dari saldo tersisa.

### 4. Laporan Rekapitulasi

Menampilkan fitrah uang, zakat maal wajib, total uang, fitrah beras (gram), total tersalurkan, sisa BaitulMaal, serta rekap penerima/uang/beras per asnaf. Invarian yang selalu dijaga:

```text
sisa uang  = (fitrah uang + maal wajib) − tersalurkan uang
sisa beras = fitrah beras − tersalurkan beras
```

### 5. Pengaturan Acuan Harga

Mengubah harga emas per gram, fitrah uang per jiwa, dan takaran beras per jiwa (**gram**). Nilai harus lebih dari `0` dan langsung tersimpan ke `config.txt`. Perubahan hanya memengaruhi perhitungan berikutnya; record lama tidak dihitung ulang.

### 6. Keluar

Tidak menyimpan apa pun karena semua perubahan sudah di-autosave.

---

## File Data

| File | Isi |
| :--- | :--- |
| `config.txt` | Tiga angka dipisahkan spasi: `hargaEmasPerGram`, `fitrahUangPerJiwa`, `fitrahBerasGramPerJiwa` |
| `data_muzakki.txt` | `id\|nama\|jenis\|jumlahJiwa\|nominalUang\|beratBerasGram\|hartaMaal` |
| `data_mustahik.txt` | `id\|nama\|asnaf\|jenisBantuan` |
| `data_distribusi.txt` | `idMustahik\|nama\|asnaf\|jenisBantuan\|diterimaUang\|diterimaBerasGram` |

Catatan:

- **Seed** hanya dibuat jika **keempat** file tidak ada. Jika hanya `config.txt` yang hilang/rusak, config kembali ke default dan file data lain tetap dimuat.
- Baris kosong atau rusak dilewati; pembacaan berhenti pada kapasitas maksimum **100 record** per array.
- Baris file data yang rusak/formatnya tidak valid dilaporkan sebagai peringatan saat program dimuat (nama file + nomor baris), bukan dilewati diam-diam. Bila total tersalurkan melebihi total masuk (misalnya setelah edit manual), program juga memberi peringatan eksplisit dan saldo terkait dianggap `0`.
- Nominal uang dan beras memakai `long long` (Rupiah dan gram) agar tidak ada selisih pecahan; input berangka sangat panjang ditolak sebelum konversi untuk mencegah *overflow*.

---

## Struktur Kode

Satu file `ZakatApp.cpp` (+- 1000 baris), dibagi menjadi bagian per anggota:

| Bagian | Isi |
| :--- | :--- |
| **Azril** | Konstanta & `struct` (`Config`, `BaitulMaal`, `Muzakki`, `Mustahik`, `HasilDistribusi`, `DataZakat`), utilitas input tervalidasi (`bacaAngka`, `bacaTeks`, …), format Rupiah/gram, `buatId()`, file handling (`muatData`, `simpanData`, `seedDataAwal`, `hitungUlangBaitulMaal`), `main()` |
| **Anwar** | Menu 1 (`hitungZakatFitrah`, `hitungZakatMaal`, `tampilkanMuzakki`), total per sumber dana, Menu 4 (`tampilkanLaporan`), Menu 5 (`menuPengaturan`) |
| **Julia** | Menu 2 (`tambahMustahik`, `tampilkanMustahik`), `sudahMenerima()`, Menu 3 (`distribusiZakat`) |

Arsitektur data: tiga array statis berkapasitas 100 (`muzakki`, `mustahik`, `distribusi`) beserta counter jumlahnya, dibungkus `struct DataZakat`. Saldo BaitulMaal adalah variabel di dalam `DataZakat` yang diperbarui saat input/distribusi dan direkonstruksi dari record saat data dimuat — tidak ada file terpisah untuk BaitulMaal.

```
zakatpintar/
├── ZakatApp.cpp
├── README.md
├── plan_proyek_zakat_tanpa_dsa.md
├── config.txt            (dibuat otomatis)
├── data_muzakki.txt      (dibuat otomatis)
├── data_mustahik.txt     (dibuat otomatis)
└── data_distribusi.txt   (dibuat otomatis)
```

---

## Skenario Uji yang Telah Diverifikasi

- Seed awal terbuat otomatis saat keempat file dihapus.
- Maal di bawah nisab dan belum haul tidak tercatat dan tidak mengubah saldo; Maal tepat nisab + haul wajib dengan zakat 2,5% dari harta bersih.
- Asumsi harta bersih: input Rp100.000.000 langsung dibandingkan dengan nisab → zakat Rp2.500.000 bila nisab dan haul terpenuhi; input di bawah nisab tidak dicatat.
- Distribusi paket tetap berfungsi: sesi uang memberi Rp500.000 per penerima dan sesi beras 2.500 gram per penerima, sisa saldo tetap di BaitulMaal, penerima tidak tercatat dua kali, distribusi kedua hanya untuk mustahik baru.
- Kasus saldo kurang (uang maupun beras) menampilkan nominal kekurangan dan membatalkan distribusi tanpa mengubah saldo; pengaman kapasitas penuh juga membatalkan distribusi.
- Input huruf, `12abc`, dan karakter `|` pada nama ditolak dengan rapi.
- Data tetap utuh setelah program ditutup dan dibuka kembali (autosave); ID baru tidak bertabrakan walau file data memiliki celah nomor ID (nomor berikutnya diambil dari ID maksimum yang ada).
- Baris rusak pada file data dilaporkan saat dimuat; anomali total salur melebihi total masuk diperingatkan secara eksplisit.
