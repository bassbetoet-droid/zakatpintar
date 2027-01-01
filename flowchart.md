# Flowchart Program ZakatApp

Diagram dibagi menjadi tiga bagian: **flowchart utama** (startup, pemuatan data, dan menu utama), **Menu 1 + perhitungan Zakat Maal**, serta **Menu 3 distribusi**. Menu 2, 4, dan 5 alurnya sederhana dan dijelaskan pada tabel di bagian akhir.

> File ini memakai sintaks [Mermaid](https://mermaid.js.org/). Buka di VS Code (preview Markdown), GitHub, atau tempel isi blok `mermaid` ke mermaid.live untuk mengekspornya menjadi gambar PNG/SVG untuk laporan dan slide.

---

## 1. Flowchart Utama — Startup & Menu Utama

```mermaid
flowchart TD
    A([MULAI]) --> B{Keempat file data<br/>belum ada?}
    B -->|Ya| C["seedDataAwal()<br/>buat data contoh awal"]
    C --> S1[("simpanData()<br/>autosave 4 file .txt")]
    B -->|Tidak| D["muatData()<br/>muat config + data<br/>baris kosong dilewati, baris rusak dilaporkan (cerr)<br/>maks. 100 record per array<br/>peringatan bila salur > masuk"]
    D --> E["hitungUlangBaitulMaal()<br/>saldo = total masuk − tersalurkan"]
    S1 --> E
    E --> F[/Tampilkan Menu Utama 1–6/]
    F --> G[/Input pilihan menu<br/>bacaAngka 1–6, validasi rentang/]
    G -->|tidak valid| F
    G -->|1| M1[[Menu 1: Input & Hitung Zakat<br/>+ Lihat Data Muzakki]]
    G -->|2| M2[[Menu 2: Kelola Data Mustahik<br/>Tambah / Lihat]]
    G -->|3| M3[[Menu 3: Proses Distribusi Zakat<br/>Uang / Beras]]
    G -->|4| M4[[Menu 4: Laporan Rekapitulasi]]
    G -->|5| M5[[Menu 5: Pengaturan Acuan Harga]]
    G -->|6| Z([SELESAI<br/>Keluar — data sudah autosave])
    M1 --> F
    M2 --> F
    M3 --> F
    M4 --> F
    M5 --> F
```

---

## 2. Flowchart Menu 1 — Input Zakat, Khususnya Zakat Maal

```mermaid
flowchart TD
    A([Masuk Menu 1]) --> B[/Tampilkan submenu<br/>1 Input · 2 Lihat Muzakki · 0 Kembali/]
    B -->|2| L["tampilkanMuzakki()"] --> B
    B -->|0| Z([Kembali ke Menu Utama])
    B -->|1| C{Kapasitas muzakki<br/>sudah 100?}
    C -->|Ya| C1["Pesan: kapasitas penuh"] --> B
    C -->|Tidak| D[/Input nama muzakki<br/>bacaTeks: tidak kosong, tanpa '|'/]
    D --> E[/Pilih jenis zakat<br/>1 Fitrah Uang · 2 Fitrah Beras · 3 Maal · 0 Batal/]
    E -->|0| B

    E -->|1 atau 2| F[/Input jumlah jiwa 1–100/]
    F --> G{Cek overflow<br/>jiwa × acuan ≤ batas?}
    G -->|Tidak| G1["Pesan: nominal melebihi batas"] --> B
    G -->|Ya| H["Buat record Fitrah<br/>uang = jiwa × fitrahUangPerJiwa<br/>atau berasGram = jiwa × takaran (gram)"]
    H --> I["Tambah ke BaitulMaal<br/>uang / berasGram sesuai jenis"]
    I --> J[(simpanData — autosave)] --> B

    E -->|3| K[/Input harta bersih<br/>asumsi: utang & kebutuhan sudah<br/>dikurangi di luar program/]
    K --> M[/Sudah mencapai haul? ya/tidak/]
    M --> N["nisab = 85 × hargaEmasPerGram<br/>nilai input langsung dibandingkan"]
    N --> O{hartaBersih ≥ nisab?}
    O -->|Tidak| O1["Pesan: harta bersih di bawah nisab<br/>BELUM WAJIB — data TIDAK dicatat"] --> B
    O -->|Ya| P{Sudah haul?}
    P -->|Tidak| P1["Pesan: belum haul<br/>BELUM WAJIB — data TIDAK dicatat"] --> B
    P -->|Ya| Q["zakat = (hartaBersih × 25) / 1000<br/>Buat record Maal (harta bersih disimpan)"]
    Q --> R["baitulmaal.uang += zakat"] --> J
```

---

## 3. Flowchart Menu 3 — Distribusi dari BaitulMaal

```mermaid
flowchart TD
    A([Masuk Menu 3]) --> B[/Pilih sesi: 1 Uang · 2 Beras · 0 Kembali<br/>tampilkan saldo BaitulMaal terkait/]
    B -->|0| Z([Kembali ke Menu Utama])
    B -->|1 atau 2| C["Hitung kandidat penerima<br/>jenisBantuan sesuai &<br/>belum diterima (sudahMenerima)"]
    C --> D{jumlahPenerimaSiapSalur = 0?}
    D -->|Ya| D1["Pesan: tidak ada penerima<br/>— distribusi dibatalkan"] --> B
    D -->|Tidak| F["jatah tetap per mustahik:<br/>Uang Rp500.000 · Beras 2.500 gram<br/>totalDibutuhkan = jatah × jumlahPenerimaSiapSalur<br/>tampilkan penerima, total dibutuhkan, saldo"]
    F --> G{saldo ≥ totalDibutuhkan?}
    G -->|Tidak| G1["Pesan: saldo kurang<br/>tampilkan nominal kekurangan<br/>— distribusi dibatalkan"] --> B
    G -->|Ya| H{Kapasitas distribusi cukup?<br/>jumlahDistribusi + penerima ≤ 100}
    H -->|Tidak| H1["Pesan: kapasitas tidak cukup<br/>— distribusi dibatalkan"] --> B
    H -->|Ya| I[/Tampilkan sisa saldo setelah distribusi<br/>Konfirmasi jalankan? ya/tidak/]
    I -->|Tidak| B
    I -->|Ya| J["Untuk setiap kandidat:<br/>catat HasilDistribusi sebesar jatah paket"]
    J --> K["Saldo BaitulMaal −= totalDibutuhkan<br/>(sisa saldo tetap di BaitulMaal)"]
    K --> L[(simpanData — autosave)]
    L --> B
```

---

## 4. Alur Menu 2, 4, dan 5

| Menu | Alur ringkas |
| :--- | :--- |
| **Menu 2 — Mustahik** | Submenu `Tambah`: cek kapasitas → input nama (tanpa `\|`) → pilih asnaf 1–8 → pilih jenis bantuan Uang/Beras → buat ID `MSxxx` → simpan ke array → **autosave**. Submenu `Lihat`: tampilkan seluruh mustahik. |
| **Menu 4 — Laporan** | Hitung total per sumber (`totalFitrahUang`, `totalMaalWajib`, `totalMasukBerasGram`) dan total tersalurkan → tampilkan sisa BaitulMaal → loop 8 asnaf untuk rekap jumlah penerima, uang, dan beras → peringatan bila invarian saldo tidak konsisten. |
| **Menu 5 — Pengaturan** | Tampilkan config saat ini → pilih nilai yang diubah → input tervalidasi (`> 0`, dalam rentang) → simpan ke `config.txt`; bila simpan gagal, nilai lama dikembalikan. |

## 5. Aturan Global yang Berlaku di Semua Alur

- **Autosave:** setiap perubahan yang berhasil (input zakat, tambah mustahik, distribusi, ubah config) langsung ditulis ke 4 file `.txt` melalui `simpanData()`.
- **BaitulMaal:** fitrah uang dan zakat maal wajib masuk kantong **uang**; fitrah beras masuk kantong **beras (gram)**. Saldo selalu sama dengan *total masuk − total tersalurkan*.
- **Beras selalu dalam gram** — tidak ada konversi ke satuan lain di seluruh program.
- **Validasi input** di semua prompt: hanya digit untuk angka (dengan batas panjang sebelum konversi), teks tidak boleh kosong/berisi `|`, dan jawaban ya/tidak dibatasi.
