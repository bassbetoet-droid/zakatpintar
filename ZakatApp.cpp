// ============================================================================
// ZakatApp.cpp — Sistem Hitung & Distribusi Zakat (CLI)
// Mata Kuliah : Fundamental Programming (C++)
// Program Studi: S1 Ilmu Komputer — UNU Blitar
// Kelompok    : Azril, Anwar, Julia
//
// Konsep yang digunakan (tanpa DSA):
//   array statis + counter, struct, fungsi modular, percabangan,
//   perulangan, dan fstream (autosave setelah setiap perubahan).
// BaitulMaal menampung dana wajib salur: fitrah uang + zakat maal wajib
// (kantong uang) dan fitrah beras (kantong beras, dalam gram).
// Zakat Maal yang tidak memenuhi nisab/haul TIDAK dicatat.
// Ukuran beras selalu ditampilkan dalam gram.
// ============================================================================

#include <cctype>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// ----------------------------------------------------------------------------
// Konstanta kapasitas array & acuan zakat
// ----------------------------------------------------------------------------
const int MAKS_DATA = 100;
const int JUMLAH_ASNAF = 8;
const int NISAB_EMAS_GRAM = 85;
const long long MAKS_NOMINAL = 1000000000000000LL; // cegah overflow
const long long MAKS_HARGA = 1000000000LL;
const int MAKS_JIWA = 100;

// Jatah paket tetap per mustahik pada Menu 3 (sistem paket, bukan bagi habis)
const long long JATAH_UANG_PER_MUSTAHIK = 500000LL;  // Rp500.000 per mustahik
const long long JATAH_BERAS_PER_MUSTAHIK = 2500LL;   // 2.500 gram per mustahik

// Nama file penyimpanan permanen
const string FILE_MUZAKKI = "data_muzakki.txt";
const string FILE_MUSTAHIK = "data_mustahik.txt";
const string FILE_DISTRIBUSI = "data_distribusi.txt";
const string FILE_CONFIG = "config.txt";

// Array statis daftar 8 golongan asnaf
const string DAFTAR_ASNAF[JUMLAH_ASNAF] = {
    "Fakir", "Miskin", "Amil", "Muallaf",
    "Riqab", "Gharimin", "Fisabilillah", "Ibnu Sabil"};

// Menyimpan acuan harga yang dapat disesuaikan (Menu 5)
struct Config {
    long long hargaEmasPerGram;
    long long fitrahUangPerJiwa;
    long long fitrahBerasGramPerJiwa; // gram per jiwa, default 2500
};

// Menyimpan saldo dana siap salur milik BaitulMaal
struct BaitulMaal {
    long long uang = 0;       // fitrah uang + zakat maal wajib - tersalurkan
    long long berasGram = 0;  // fitrah beras - tersalurkan (gram)
};

// Menyimpan data pemberi zakat & hasil perhitungannya (Menu 1)
// Catatan: record Maal hanya dibuat jika wajib zakat.
struct Muzakki {
    string id;                 // contoh: MZ001
    string nama;
    string jenis;              // "Fitrah-Uang", "Fitrah-Beras", "Maal"
    int jumlahJiwa;            // 0 untuk Zakat Maal
    long long nominalUang;     // Rp yang masuk BaitulMaal (0 utk fitrah beras)
    long long beratBerasGram;  // gram (0 selain fitrah beras)
    long long hartaMaal;  // harta BERSIH khusus Maal (input diasumsikan
                          // sudah dikurangi utang/kebutuhan), 0 selain Maal
};

// Menyimpan data penerima zakat (Menu 2)
struct Mustahik {
    string id;            // contoh: MS001
    string nama;
    string asnaf;         // salah satu dari DAFTAR_ASNAF
    string jenisBantuan;  // "Uang" atau "Beras"
};

// Menyimpan riwayat penyaluran per penerima (Menu 3 & Menu 4)
struct HasilDistribusi {
    string idMustahik;
    string nama;
    string asnaf;
    string jenisBantuan;          // "Uang" atau "Beras"
    long long diterimaUang;       // Rp (0 jika menerima beras)
    long long diterimaBerasGram;  // gram (0 jika menerima uang)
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

// ============================================================================
// BAGIAN AZRIL — Utilitas input & format tampilan
// ============================================================================

// Membuang spasi di awal dan akhir teks.
string trimStr(const string &teks) {
    string hasil;
    size_t awal = 0;
    size_t akhir = teks.size();
    while (awal < akhir && isspace(static_cast<unsigned char>(teks[awal]))) awal++;
    while (akhir > awal && isspace(static_cast<unsigned char>(teks[akhir - 1]))) akhir--;
    for (size_t i = awal; i < akhir; i++) hasil += teks[i];
    return hasil;
}

// Mengubah teks menjadi huruf kecil (untuk perbandingan ya/tidak).
string hurufKecil(const string &teks) {
    string hasil = teks;
    for (size_t i = 0; i < hasil.size(); i++)
        hasil[i] = static_cast<char>(tolower(static_cast<unsigned char>(hasil[i])));
    return hasil;
}

// Membaca satu baris penuh dari input pengguna.
string bacaBaris() {
    string baris;
    getline(cin, baris);
    return baris;
}

// Mengubah teks menjadi angka. Hanya digit yang diterima; panjang string
// dibatasi sebelum konversi agar tidak overflow. Mengembalikan false jika
// teks bukan bilangan bulat tidak negatif yang valid.
bool keAngka(const string &teksMentah, long long &hasil) {
    string teks = trimStr(teksMentah);
    if (teks.empty() || teks.size() > 18) return false;
    for (size_t i = 0; i < teks.size(); i++) {
        if (!isdigit(static_cast<unsigned char>(teks[i]))) return false;
    }
    // Aman tanpa try/catch: teks sudah terbukti semua digit dan
    // maksimal 18 digit, sehingga selalu muat dalam long long.
    hasil = stoll(teks);
    return true;
}

// Membaca angka dalam rentang [minNilai, maksNilai], mengulang sampai valid.
long long bacaAngka(const string &prompt, long long minNilai, long long maksNilai) {
    while (!cin.eof()) {
        cout << prompt;
        long long nilai;
        if (keAngka(bacaBaris(), nilai) && nilai >= minNilai && nilai <= maksNilai)
            return nilai;
        if (cin.eof()) break;
        cout << "Input tidak valid. Masukkan angka antara "
             << minNilai << " sampai " << maksNilai << ".\n";
    }
    return minNilai;
}

// Membaca nominal Rupiah/gram tidak negatif hingga MAKS_NOMINAL.
long long bacaNominal(const string &prompt) {
    return bacaAngka(prompt, 0, MAKS_NOMINAL);
}

// Membaca teks bebas: tidak boleh kosong, tidak boleh mengandung '|'
// (pemisah format file), dan dibatasi panjangnya.
string bacaTeks(const string &prompt) {
    while (!cin.eof()) {
        cout << prompt;
        string teks = trimStr(bacaBaris());
        if (cin.eof()) break;
        if (!teks.empty() && teks.size() <= 60 &&
            teks.find('|') == string::npos)
            return teks;
        cout << "Input tidak valid. Teks tidak boleh kosong, maksimal "
                "60 karakter, dan tidak boleh mengandung karakter '|'.\n";
    }
    return "";
}

// Membaca jawaban ya/tidak. Mengembalikan true untuk ya, false untuk tidak.
bool bacaYaTidak(const string &prompt) {
    while (!cin.eof()) {
        cout << prompt << " (ya/tidak): ";
        string jawaban = hurufKecil(trimStr(bacaBaris()));
        if (cin.eof()) break;
        if (jawaban == "y" || jawaban == "ya" || jawaban == "yes") return true;
        if (jawaban == "t" || jawaban == "tidak" || jawaban == "no") return false;
        cout << "Jawaban tidak dikenal. Ketik 'ya' atau 'tidak'.\n";
    }
    return false;
}

// Memformat bilangan bulat dengan pemisah ribuan titik (contoh: 2.500).
string formatRibuan(long long nilai) {
    bool negatif = nilai < 0;
    unsigned long long sisa = negatif
        ? static_cast<unsigned long long>(-(nilai + 1)) + 1ULL
        : static_cast<unsigned long long>(nilai);
    string digit;
    if (sisa == 0) digit = "0";
    while (sisa > 0) {
        digit = static_cast<char>('0' + (sisa % 10)) + digit;
        sisa /= 10;
    }
    string hasil;
    for (size_t i = 0; i < digit.size(); i++) {
        if (i > 0 && (digit.size() - i) % 3 == 0) hasil += ".";
        hasil += digit[i];
    }
    return negatif ? "-" + hasil : hasil;
}

// Memformat nominal Rupiah (contoh: Rp50.000).
string rupiah(long long nilai) {
    return "Rp" + formatRibuan(nilai);
}

// Membuat ID urut berformat MZ001 / MS001 dari nomor urut berikutnya.
string buatId(const string &prefix, int nomor) {
    string angka = to_string(nomor);
    while (angka.size() < 3) angka = "0" + angka;
    return prefix + angka;
}

// Mengambil nomor dari akhir ID, misalnya "MZ007" -> 7 (0 bila tak ada digit).
int nomorDariId(const string &id) {
    int nomor = 0;
    int pengali = 1;
    for (int i = static_cast<int>(id.size()) - 1; i >= 0; i--) {
        if (!isdigit(static_cast<unsigned char>(id[i]))) break;
        nomor += (id[i] - '0') * pengali;
        pengali *= 10;
    }
    return nomor;
}

// Nomor urut berikutnya diambil dari ID MAKSIMUM yang sudah ada di array,
// bukan dari jumlah data, sehingga ID tidak bertabrakan walau ada celah
// nomor (misalnya data hasil edit manual berisi MZ001 dan MZ003).
int nomorBerikutnyaMuzakki(const DataZakat &data) {
    int maks = 0;
    for (int i = 0; i < data.jumlahMuzakki; i++) {
        int nomor = nomorDariId(data.muzakki[i].id);
        if (nomor > maks) maks = nomor;
    }
    return maks + 1;
}

int nomorBerikutnyaMustahik(const DataZakat &data) {
    int maks = 0;
    for (int i = 0; i < data.jumlahMustahik; i++) {
        int nomor = nomorDariId(data.mustahik[i].id);
        if (nomor > maks) maks = nomor;
    }
    return maks + 1;
}

// Memeriksa apakah teks termasuk nilai yang diizinkan dalam array pilihan.
bool termasukPilihan(const string &teks, const string pilihan[], int jumlah) {
    for (int i = 0; i < jumlah; i++) {
        if (teks == pilihan[i]) return true;
    }
    return false;
}

// Memecah satu baris file berdasarkan pemisah '|'.
// Mengisi field[] dan mengembalikan jumlah field (dibatasi maksField).
int potongBaris(const string &baris, string field[], int maksField) {
    int jumlah = 0;
    string sisa = baris;
    while (jumlah < maksField) {
        size_t pos = sisa.find('|');
        if (pos == string::npos) {
            field[jumlah] = sisa;
            jumlah++;
            break;
        }
        field[jumlah] = sisa.substr(0, pos);
        jumlah++;
        sisa = sisa.substr(pos + 1);
    }
    return jumlah;
}

// ============================================================================
// BAGIAN ANWAR — Total dana per sumber (dipakai juga untuk BaitulMaal)
// ============================================================================

// Satu helper menjumlahkan nominal uang berdasarkan jenis zakat;
// jenis kosong ("") berarti menjumlahkan seluruh record.
long long jumlahkanNominalUang(const DataZakat &data,
                               const string &jenis) {
    long long total = 0;
    for (int i = 0; i < data.jumlahMuzakki; i++) {
        if (jenis.empty() || data.muzakki[i].jenis == jenis)
            total += data.muzakki[i].nominalUang;
    }
    return total;
}

long long totalMasukUang(const DataZakat &data) {
    return jumlahkanNominalUang(data, "");
}

long long totalMasukBerasGram(const DataZakat &data) {
    long long total = 0;
    for (int i = 0; i < data.jumlahMuzakki; i++)
        total += data.muzakki[i].beratBerasGram;
    return total;
}

long long totalSalurUang(const DataZakat &data) {
    long long total = 0;
    for (int i = 0; i < data.jumlahDistribusi; i++)
        total += data.distribusi[i].diterimaUang;
    return total;
}

long long totalSalurBerasGram(const DataZakat &data) {
    long long total = 0;
    for (int i = 0; i < data.jumlahDistribusi; i++)
        total += data.distribusi[i].diterimaBerasGram;
    return total;
}

// ============================================================================
// BAGIAN AZRIL — File handling, seed awal & rekonstruksi BaitulMaal
// ============================================================================

// Menghitung ulang saldo BaitulMaal dari seluruh record yang tercatat:
// saldo = total masuk - total tersalurkan (tidak pernah negatif).
void hitungUlangBaitulMaal(DataZakat &data) {
    long long uang = totalMasukUang(data) - totalSalurUang(data);
    long long beras = totalMasukBerasGram(data) - totalSalurBerasGram(data);
    data.baitulmaal.uang = uang < 0 ? 0 : uang;
    data.baitulmaal.berasGram = beras < 0 ? 0 : beras;
}

// Menyimpan seluruh array ke 4 file .txt. Mengembalikan false jika gagal.
bool simpanData(const DataZakat &data) {
    ofstream fm(FILE_MUZAKKI, ios::trunc);
    if (!fm) return false;
    for (int i = 0; i < data.jumlahMuzakki; i++) {
        const Muzakki &m = data.muzakki[i];
        fm << m.id << '|' << m.nama << '|' << m.jenis << '|' << m.jumlahJiwa
           << '|' << m.nominalUang << '|' << m.beratBerasGram << '|'
           << m.hartaMaal << '\n';
    }
    fm.close();
    if (!fm) return false;

    ofstream fk(FILE_MUSTAHIK, ios::trunc);
    if (!fk) return false;
    for (int i = 0; i < data.jumlahMustahik; i++) {
        const Mustahik &m = data.mustahik[i];
        fk << m.id << '|' << m.nama << '|' << m.asnaf << '|'
           << m.jenisBantuan << '\n';
    }
    fk.close();
    if (!fk) return false;

    ofstream fd(FILE_DISTRIBUSI, ios::trunc);
    if (!fd) return false;
    for (int i = 0; i < data.jumlahDistribusi; i++) {
        const HasilDistribusi &h = data.distribusi[i];
        fd << h.idMustahik << '|' << h.nama << '|' << h.asnaf << '|'
           << h.jenisBantuan << '|' << h.diterimaUang << '|'
           << h.diterimaBerasGram << '\n';
    }
    fd.close();
    if (!fd) return false;

    ofstream fc(FILE_CONFIG, ios::trunc);
    if (!fc) return false;
    fc << data.config.hargaEmasPerGram << ' ' << data.config.fitrahUangPerJiwa
       << ' ' << data.config.fitrahBerasGramPerJiwa << '\n';
    fc.close();
    return fc.good() || !fc.fail();
}

// Autosave setelah perubahan berhasil; melaporkan kegagalan kepada pengguna.
bool simpanOtomatis(const DataZakat &data) {
    if (simpanData(data)) {
        cout << "Data tersimpan otomatis.\n";
        return true;
    }
    cout << "PERINGATAN: gagal menyimpan data ke file.\n";
    return false;
}

// Membuat data contoh awal. Hanya dipanggil jika keempat file tidak ada.
void seedDataAwal(DataZakat &data) {
    data.jumlahMuzakki = 0;
    data.jumlahMustahik = 0;
    data.jumlahDistribusi = 0;
    data.baitulmaal.uang = 0;
    data.baitulmaal.berasGram = 0;
    data.config = {2500000LL, 50000LL, 2500LL};

    data.muzakki[0] = {"MZ001", "Budi Santoso", "Fitrah-Uang",
                       4, 200000LL, 0LL, 0LL};
    data.muzakki[1] = {"MZ002", "Siti Aminah", "Fitrah-Beras",
                       3, 0LL, 7500LL, 0LL};
    data.muzakki[2] = {"MZ003", "Ahmad Hidayat", "Maal",
                       0, 2500000LL, 0LL, 100000000LL};
    data.jumlahMuzakki = 3;

    data.mustahik[0] = {"MS001", "Pasangan Karso", "Fakir", "Uang"};
    data.mustahik[1] = {"MS002", "Keluarga Rohim", "Miskin", "Uang"};
    data.mustahik[2] = {"MS003", "Mak Tun", "Fakir", "Beras"};
    data.jumlahMustahik = 3;

    hitungUlangBaitulMaal(data);
}

// Memeriksa apakah sebuah file ada (dapat dibuka untuk dibaca).
bool fileAda(const string &namaFile) {
    ifstream f(namaFile);
    return f.good();
}

// Memuat config dari config.txt; nilai tidak valid mempertahankan default.
void muatConfig(DataZakat &data) {
    ifstream f(FILE_CONFIG);
    if (!f) return;
    long long hargaEmas, fitrahUang, fitrahBeras;
    if (f >> hargaEmas >> fitrahUang >> fitrahBeras) {
        if (hargaEmas > 0 && hargaEmas <= MAKS_HARGA &&
            fitrahUang > 0 && fitrahUang <= MAKS_HARGA &&
            fitrahBeras > 0 && fitrahBeras <= MAKS_HARGA) {
            data.config.hargaEmasPerGram = hargaEmas;
            data.config.fitrahUangPerJiwa = fitrahUang;
            data.config.fitrahBerasGramPerJiwa = fitrahBeras;
        }
    }
}

// Memuat seluruh data. Seed dibuat hanya jika keempat file tidak ada.
void muatData(DataZakat &data) {
    bool adaMuzakki = fileAda(FILE_MUZAKKI);
    bool adaMustahik = fileAda(FILE_MUSTAHIK);
    bool adaDistribusi = fileAda(FILE_DISTRIBUSI);
    bool adaConfig = fileAda(FILE_CONFIG);

    if (!adaMuzakki && !adaMustahik && !adaDistribusi && !adaConfig) {
        seedDataAwal(data);
        simpanData(data);
        return;
    }

    muatConfig(data);

    const string jenisMuzakki[3] = {"Fitrah-Uang", "Fitrah-Beras", "Maal"};
    const string jenisBantuan[2] = {"Uang", "Beras"};

    // Baris yang tidak valid dilaporkan secara eksplisit (tidak lagi
    // diam-diam dilewati) agar kerusakan/edit manual file mudah diaudit.
    if (adaMuzakki) {
        ifstream f(FILE_MUZAKKI);
        string baris;
        int nomorBaris = 0;
        int barisDitolak = 0;
        while (f && data.jumlahMuzakki < MAKS_DATA &&
               getline(f, baris)) {
            nomorBaris++;
            if (trimStr(baris).empty()) continue;
            string field[7];
            long long jiwa, uang, beras, harta;
            bool valid =
                potongBaris(baris, field, 8) == 7 &&
                keAngka(field[3], jiwa) && keAngka(field[4], uang) &&
                keAngka(field[5], beras) && keAngka(field[6], harta) &&
                !field[0].empty() && !field[1].empty() &&
                termasukPilihan(field[2], jenisMuzakki, 3) &&
                jiwa <= MAKS_JIWA && uang <= MAKS_NOMINAL &&
                beras <= MAKS_NOMINAL && harta <= MAKS_NOMINAL;
            if (!valid) {
                cerr << "Peringatan muatData: baris " << nomorBaris
                     << " di " << FILE_MUZAKKI
                     << " dilewati (format tidak valid).\n";
                barisDitolak++;
                continue;
            }
            Muzakki &m = data.muzakki[data.jumlahMuzakki];
            m.id = field[0];
            m.nama = field[1];
            m.jenis = field[2];
            m.jumlahJiwa = static_cast<int>(jiwa);
            m.nominalUang = uang;
            m.beratBerasGram = beras;
            m.hartaMaal = harta;
            data.jumlahMuzakki++;
        }
        if (barisDitolak > 0)
            cerr << "Peringatan muatData: " << barisDitolak
                 << " baris di " << FILE_MUZAKKI << " tidak termuat.\n";
    }

    if (adaMustahik) {
        ifstream f(FILE_MUSTAHIK);
        string baris;
        int nomorBaris = 0;
        int barisDitolak = 0;
        while (f && data.jumlahMustahik < MAKS_DATA &&
               getline(f, baris)) {
            nomorBaris++;
            if (trimStr(baris).empty()) continue;
            string field[4];
            bool valid =
                potongBaris(baris, field, 5) == 4 &&
                !field[0].empty() && !field[1].empty() &&
                termasukPilihan(field[2], DAFTAR_ASNAF, JUMLAH_ASNAF) &&
                termasukPilihan(field[3], jenisBantuan, 2);
            if (!valid) {
                cerr << "Peringatan muatData: baris " << nomorBaris
                     << " di " << FILE_MUSTAHIK
                     << " dilewati (format tidak valid).\n";
                barisDitolak++;
                continue;
            }
            Mustahik &m = data.mustahik[data.jumlahMustahik];
            m.id = field[0];
            m.nama = field[1];
            m.asnaf = field[2];
            m.jenisBantuan = field[3];
            data.jumlahMustahik++;
        }
        if (barisDitolak > 0)
            cerr << "Peringatan muatData: " << barisDitolak
                 << " baris di " << FILE_MUSTAHIK << " tidak termuat.\n";
    }

    if (adaDistribusi) {
        ifstream f(FILE_DISTRIBUSI);
        string baris;
        int nomorBaris = 0;
        int barisDitolak = 0;
        while (f && data.jumlahDistribusi < MAKS_DATA &&
               getline(f, baris)) {
            nomorBaris++;
            if (trimStr(baris).empty()) continue;
            string field[6];
            long long uang, beras;
            bool valid =
                potongBaris(baris, field, 7) == 6 &&
                keAngka(field[4], uang) && keAngka(field[5], beras) &&
                !field[0].empty() &&
                termasukPilihan(field[2], DAFTAR_ASNAF, JUMLAH_ASNAF) &&
                termasukPilihan(field[3], jenisBantuan, 2) &&
                uang <= MAKS_NOMINAL && beras <= MAKS_NOMINAL;
            if (!valid) {
                cerr << "Peringatan muatData: baris " << nomorBaris
                     << " di " << FILE_DISTRIBUSI
                     << " dilewati (format tidak valid).\n";
                barisDitolak++;
                continue;
            }
            HasilDistribusi &h = data.distribusi[data.jumlahDistribusi];
            h.idMustahik = field[0];
            h.nama = field[1];
            h.asnaf = field[2];
            h.jenisBantuan = field[3];
            h.diterimaUang = uang;
            h.diterimaBerasGram = beras;
            data.jumlahDistribusi++;
        }
        if (barisDitolak > 0)
            cerr << "Peringatan muatData: " << barisDitolak
                 << " baris di " << FILE_DISTRIBUSI << " tidak termuat.\n";
    }

    // Anomali data (misalnya file diedit manual): total tersalurkan
    // melebihi total masuk diperingatkan secara eksplisit, bukan hanya
    // di-clamp menjadi 0 oleh hitungUlangBaitulMaal().
    if (totalSalurUang(data) > totalMasukUang(data))
        cerr << "Peringatan muatData: total tersalurkan uang melebihi "
                "total uang masuk; saldo BaitulMaal uang dianggap Rp0.\n";
    if (totalSalurBerasGram(data) > totalMasukBerasGram(data))
        cerr << "Peringatan muatData: total tersalurkan beras melebihi "
                "total beras masuk; saldo BaitulMaal beras dianggap "
                "0 gram.\n";

    hitungUlangBaitulMaal(data);
}

// ============================================================================
// BAGIAN ANWAR — Menu 1: Input & hitung zakat, Menu 4: Laporan, Menu 5
// ============================================================================

// Menampilkan daftar seluruh muzakki yang tercatat.
void tampilkanMuzakki(const DataZakat &data) {
    if (data.jumlahMuzakki == 0) {
        cout << "\nBelum ada data muzakki.\n";
        return;
    }
    cout << "\n=== Data Muzakki ===\n";
    for (int i = 0; i < data.jumlahMuzakki; i++) {
        const Muzakki &m = data.muzakki[i];
        cout << m.id << " | " << m.nama << " | " << m.jenis;
        if (m.jenis == "Fitrah-Uang" || m.jenis == "Fitrah-Beras")
            cout << " | " << m.jumlahJiwa << " jiwa";
        if (m.jenis == "Fitrah-Beras")
            cout << " | " << formatRibuan(m.beratBerasGram) << " gram";
        else
            cout << " | " << rupiah(m.nominalUang);
        if (m.jenis == "Maal")
            cout << " (dari harta bersih " << rupiah(m.hartaMaal) << ")";
        cout << "\n";
    }
}

// Menghitung dan mencatat zakat fitrah (uang atau beras).
// Mengembalikan true jika record berhasil dibuat.
bool hitungZakatFitrah(DataZakat &data, const string &nama, int jenisPilih) {
    if (data.jumlahMuzakki >= MAKS_DATA) {
        cout << "Kapasitas data muzakki penuh (" << MAKS_DATA << ").\n";
        return false;
    }
    long long jiwa = bacaAngka("Jumlah jiwa (1-" +
                               to_string(MAKS_JIWA) + "): ", 1, MAKS_JIWA);
    long long nominalUang = 0;
    long long berasGram = 0;
    string jenis;

    if (jenisPilih == 1) {
        jenis = "Fitrah-Uang";
        if (data.config.fitrahUangPerJiwa > MAKS_NOMINAL / jiwa) {
            cout << "Nominal melebihi batas maksimum.\n";
            return false;
        }
        nominalUang = jiwa * data.config.fitrahUangPerJiwa;
    } else {
        jenis = "Fitrah-Beras";
        if (data.config.fitrahBerasGramPerJiwa > MAKS_NOMINAL / jiwa) {
            cout << "Nominal melebihi batas maksimum.\n";
            return false;
        }
        berasGram = jiwa * data.config.fitrahBerasGramPerJiwa;
    }

    Muzakki &m = data.muzakki[data.jumlahMuzakki];
    m.id = buatId("MZ", nomorBerikutnyaMuzakki(data));
    m.nama = nama;
    m.jenis = jenis;
    m.jumlahJiwa = static_cast<int>(jiwa);
    m.nominalUang = nominalUang;
    m.beratBerasGram = berasGram;
    m.hartaMaal = 0;
    data.jumlahMuzakki++;

    data.baitulmaal.uang += nominalUang;
    data.baitulmaal.berasGram += berasGram;

    cout << "Tercatat " << jenis << " atas nama " << nama << ": ";
    if (jenis == "Fitrah-Uang")
        cout << rupiah(nominalUang) << " masuk BaitulMaal uang.\n";
    else
        cout << formatRibuan(berasGram) << " gram masuk BaitulMaal beras.\n";
    simpanOtomatis(data);
    return true;
}

// Kalkulasi murni (tanpa I/O): nisab maal dari harga emas per gram.
long long hitungNisab(const Config &config) {
    return NISAB_EMAS_GRAM * config.hargaEmasPerGram;
}

// Kalkulasi murni (tanpa I/O): nominal zakat maal = 2,5% dari harta
// bersih. Aman dari overflow karena harta bersih <= MAKS_NOMINAL.
long long hitungNominalZakatMaal(long long hartaBersih) {
    return (hartaBersih * 25LL) / 1000LL;
}

// Memeriksa syarat zakat maal. Hanya maal yang wajib yang dicatat dan
// dananya dimasukkan ke BaitulMaal; yang tidak wajib tidak dicatat sama
// sekali. Mengembalikan true jika record berhasil dibuat.
bool hitungZakatMaal(DataZakat &data, const string &nama) {
    if (data.jumlahMuzakki >= MAKS_DATA) {
        cout << "Kapasitas data muzakki penuh (" << MAKS_DATA << ").\n";
        return false;
    }
    // Asumsi: nilai yang diinput pengguna sudah berupa harta bersih
    // (utang dan kebutuhan pokok diasumsikan sudah dikurangi di luar
    // program), sehingga langsung dibandingkan dengan nisab.
    long long bersih = bacaNominal(
        "Harta bersih yang dimiliki (sudah dikurangi utang/kebutuhan) "
        "(Rp): ");
    bool sudahHaul = bacaYaTidak("Sudah mencapai haul (1 tahun)?");

    long long nisab = hitungNisab(data.config);
    cout << "Nisab saat ini: " << rupiah(nisab) << " (85 gram emas x "
         << rupiah(data.config.hargaEmasPerGram) << ").\n";

    if (bersih < nisab) {
        cout << "Harta bersih di bawah nisab sehingga zakat maal BELUM "
                "WAJIB. Data tidak dicatat.\n";
        return false;
    }
    if (!sudahHaul) {
        cout << "Harta belum mencapai haul sehingga zakat maal BELUM "
                "WAJIB. Data tidak dicatat.\n";
        return false;
    }

    long long zakat = hitungNominalZakatMaal(bersih);

    Muzakki &m = data.muzakki[data.jumlahMuzakki];
    m.id = buatId("MZ", nomorBerikutnyaMuzakki(data));
    m.nama = nama;
    m.jenis = "Maal";
    m.jumlahJiwa = 0;
    m.nominalUang = zakat;
    m.beratBerasGram = 0;
    m.hartaMaal = bersih;
    data.jumlahMuzakki++;

    data.baitulmaal.uang += zakat;

    cout << "WAJIB zakat maal. Zakat 2,5% x harta bersih "
         << rupiah(bersih) << " = " << rupiah(zakat)
         << " masuk BaitulMaal uang.\n";
    simpanOtomatis(data);
    return true;
}

// Menu 1: submenu input zakat dan lihat data muzakki.
void menuInputZakat(DataZakat &data) {
    while (!cin.eof()) {
        cout << "\n--- Menu 1: Input & Hitung Zakat ---\n"
             << "1. Input Zakat\n"
             << "2. Lihat Data Muzakki\n"
             << "0. Kembali\n";
        long long pilih = bacaAngka("Pilih: ", 0, 2);
        if (pilih == 0) return;

        if (pilih == 2) {
            tampilkanMuzakki(data);
            continue;
        }

        if (data.jumlahMuzakki >= MAKS_DATA) {
            cout << "Kapasitas data muzakki penuh (" << MAKS_DATA
                 << "). Input baru tidak dapat ditambahkan.\n";
            continue;
        }
        string nama = bacaTeks("Nama muzakki: ");
        if (nama.empty()) continue;

        cout << "Pilih jenis zakat:\n"
             << "1. Zakat Fitrah (uang)\n"
             << "2. Zakat Fitrah (beras)\n"
             << "3. Zakat Maal\n"
             << "0. Batal\n";
        long long jenis = bacaAngka("Pilih jenis: ", 0, 3);
        if (jenis == 0) continue;

        if (jenis == 3)
            hitungZakatMaal(data, nama);
        else
            hitungZakatFitrah(data, nama, static_cast<int>(jenis));
    }
}

// Menu 4: laporan rekapitulasi sumber dana, BaitulMaal, dan per asnaf.
void tampilkanLaporan(const DataZakat &data) {
    long long fitrahUang = jumlahkanNominalUang(data, "Fitrah-Uang");
    long long maalWajib = jumlahkanNominalUang(data, "Maal");
    long long totalUang = totalMasukUang(data);
    long long totalBeras = totalMasukBerasGram(data);
    long long salurUang = totalSalurUang(data);
    long long salurBeras = totalSalurBerasGram(data);

    cout << "\n=== Laporan Rekapitulasi ===\n"
         << "Fitrah uang masuk        : " << rupiah(fitrahUang) << "\n"
         << "Zakat Maal wajib masuk   : " << rupiah(maalWajib) << "\n"
         << "Total uang masuk         : " << rupiah(totalUang) << "\n"
         << "Fitrah beras masuk       : " << formatRibuan(totalBeras)
         << " gram\n"
         << "Tersalurkan uang         : " << rupiah(salurUang) << "\n"
         << "Tersalurkan beras        : " << formatRibuan(salurBeras)
         << " gram\n"
         << "Sisa BaitulMaal uang     : " << rupiah(data.baitulmaal.uang)
         << "\n"
         << "Sisa BaitulMaal beras    : "
         << formatRibuan(data.baitulmaal.berasGram) << " gram\n"
         << "Jumlah muzakki tercatat  : " << data.jumlahMuzakki << "\n"
         << "Jumlah mustahik terdaftar: " << data.jumlahMustahik << "\n"
         << "Jumlah penerima salur    : " << data.jumlahDistribusi << "\n"
         << "Sisa kapasitas (dari " << MAKS_DATA << " slot): muzakki "
         << (MAKS_DATA - data.jumlahMuzakki) << ", mustahik "
         << (MAKS_DATA - data.jumlahMustahik) << ", distribusi "
         << (MAKS_DATA - data.jumlahDistribusi) << " slot\n";

    cout << "\nRekap per asnaf (penerima yang sudah menerima):\n";
    for (int a = 0; a < JUMLAH_ASNAF; a++) {
        int jumlahPenerima = 0;
        long long totalUangAsnaf = 0;
        long long totalBerasAsnaf = 0;
        for (int i = 0; i < data.jumlahDistribusi; i++) {
            if (data.distribusi[i].asnaf == DAFTAR_ASNAF[a]) {
                jumlahPenerima++;
                totalUangAsnaf += data.distribusi[i].diterimaUang;
                totalBerasAsnaf += data.distribusi[i].diterimaBerasGram;
            }
        }
        cout << (a + 1) << ". " << DAFTAR_ASNAF[a]
             << " | penerima: " << jumlahPenerima
             << " | uang: " << rupiah(totalUangAsnaf)
             << " | beras: " << formatRibuan(totalBerasAsnaf) << " gram\n";
    }

    // Pemeriksaan invarian: sisa pada variabel BaitulMaal harus sama
    // dengan total masuk dikurangi total tersalurkan.
    if (totalUang - salurUang != data.baitulmaal.uang ||
        totalBeras - salurBeras != data.baitulmaal.berasGram)
        cout << "PERINGATAN: saldo BaitulMaal tidak konsisten dengan "
                "total tercatat.\n";
}

// Menu 5: pengaturan acuan harga (takaran beras dalam gram).
void menuPengaturan(DataZakat &data) {
    while (!cin.eof()) {
        cout << "\n--- Menu 5: Pengaturan Acuan Harga ---\n"
             << "Harga emas per gram    : "
             << rupiah(data.config.hargaEmasPerGram) << "\n"
             << "Fitrah uang per jiwa   : "
             << rupiah(data.config.fitrahUangPerJiwa) << "\n"
             << "Fitrah beras per jiwa  : "
             << formatRibuan(data.config.fitrahBerasGramPerJiwa)
             << " gram\n"
             << "1. Ubah harga emas per gram\n"
             << "2. Ubah fitrah uang per jiwa\n"
             << "3. Ubah fitrah beras per jiwa (gram)\n"
             << "0. Kembali\n";
        long long pilih = bacaAngka("Pilih: ", 0, 3);
        if (pilih == 0) return;

        // Seluruh acuan config memakai batas yang sama (1..MAKS_HARGA);
        // rollback memakai salinan Config, bukan pointer mentah.
        Config cadangan = data.config;
        if (pilih == 1) {
            data.config.hargaEmasPerGram =
                bacaAngka("Harga emas baru per gram (Rp): ",
                          1, MAKS_HARGA);
        } else if (pilih == 2) {
            data.config.fitrahUangPerJiwa =
                bacaAngka("Fitrah uang baru per jiwa (Rp): ",
                          1, MAKS_HARGA);
        } else {
            data.config.fitrahBerasGramPerJiwa =
                bacaAngka("Fitrah beras baru per jiwa (gram): ",
                          1, MAKS_HARGA);
        }
        if (!simpanData(data)) {
            data.config = cadangan;
            cout << "PERINGATAN: gagal menyimpan config, perubahan "
                    "dibatalkan.\n";
        } else {
            cout << "Config tersimpan otomatis.\n";
        }
    }
}

// ============================================================================
// BAGIAN JULIA — Menu 2: Mustahik, Menu 3: Distribusi dari BaitulMaal
// ============================================================================

// Menampilkan daftar seluruh mustahik yang terdaftar.
void tampilkanMustahik(const DataZakat &data) {
    if (data.jumlahMustahik == 0) {
        cout << "\nBelum ada data mustahik.\n";
        return;
    }
    cout << "\n=== Data Mustahik ===\n";
    for (int i = 0; i < data.jumlahMustahik; i++) {
        const Mustahik &m = data.mustahik[i];
        cout << m.id << " | " << m.nama << " | " << m.asnaf
             << " | bantuan: " << m.jenisBantuan << "\n";
    }
}

// Menambah satu mustahik baru (tugas Menu 2).
bool tambahMustahik(DataZakat &data) {
    if (data.jumlahMustahik >= MAKS_DATA) {
        cout << "Kapasitas data mustahik penuh (" << MAKS_DATA << ").\n";
        return false;
    }
    string nama = bacaTeks("Nama mustahik: ");
    if (nama.empty()) return false;

    cout << "Pilih golongan asnaf:\n";
    for (int i = 0; i < JUMLAH_ASNAF; i++)
        cout << (i + 1) << ". " << DAFTAR_ASNAF[i] << "\n";
    long long asnaf = bacaAngka("Pilih asnaf (1-" +
                                to_string(JUMLAH_ASNAF) + "): ",
                                1, JUMLAH_ASNAF);

    cout << "Pilih jenis bantuan:\n"
         << "1. Uang\n"
         << "2. Beras\n";
    long long jenis = bacaAngka("Pilih jenis bantuan: ", 1, 2);

    Mustahik &m = data.mustahik[data.jumlahMustahik];
    m.id = buatId("MS", nomorBerikutnyaMustahik(data));
    m.nama = nama;
    m.asnaf = DAFTAR_ASNAF[asnaf - 1];
    m.jenisBantuan = (jenis == 1) ? "Uang" : "Beras";
    data.jumlahMustahik++;

    cout << "Mustahik " << m.id << " (" << m.nama << ", " << m.asnaf
         << ", bantuan " << m.jenisBantuan << ") tercatat.\n";
    simpanOtomatis(data);
    return true;
}

// Menu 2: submenu kelola data mustahik.
void menuMustahik(DataZakat &data) {
    while (!cin.eof()) {
        cout << "\n--- Menu 2: Kelola Data Mustahik ---\n"
             << "1. Tambah Mustahik\n"
             << "2. Lihat Data Mustahik\n"
             << "0. Kembali\n";
        long long pilih = bacaAngka("Pilih: ", 0, 2);
        if (pilih == 0) return;
        if (pilih == 1)
            tambahMustahik(data);
        else
            tampilkanMustahik(data);
    }
}

// Mengecek dengan perulangan sederhana apakah ID mustahik sudah tercatat
// sebagai penerima pada array distribusi.
bool sudahMenerima(const DataZakat &data, const string &idMustahik) {
    for (int i = 0; i < data.jumlahDistribusi; i++) {
        if (data.distribusi[i].idMustahik == idMustahik) return true;
    }
    return false;
}

// Menu 3: penyaluran paket tetap dari saldo BaitulMaal untuk satu sesi.
// Setiap penerima menerima jatah paket tetap (JATAH_*_PER_MUSTAHIK);
// sesi hanya berjalan bila saldo mencukupi seluruh penerima siap salur,
// dan sisa saldo setelah dikurangi total kebutuhan tetap menjadi
// saldo BaitulMaal untuk sesi berikutnya.
void distribusiZakat(DataZakat &data) {
    while (!cin.eof()) {
        cout << "\n--- Menu 3: Proses Distribusi Zakat ---\n"
             << "Saldo BaitulMaal uang  : "
             << rupiah(data.baitulmaal.uang) << "\n"
             << "Saldo BaitulMaal beras : "
             << formatRibuan(data.baitulmaal.berasGram) << " gram\n"
             << "1. Distribusi Uang\n"
             << "2. Distribusi Beras\n"
             << "0. Kembali\n";
        long long pilih = bacaAngka("Pilih sesi: ", 0, 2);
        if (pilih == 0) return;

        string jenisBantuan = (pilih == 1) ? "Uang" : "Beras";
        long long saldo = (jenisBantuan == "Uang")
                              ? data.baitulmaal.uang
                              : data.baitulmaal.berasGram;

        long long jatah = (pilih == 1) ? JATAH_UANG_PER_MUSTAHIK
                                       : JATAH_BERAS_PER_MUSTAHIK;

        int jumlahPenerimaSiapSalur = 0;
        for (int i = 0; i < data.jumlahMustahik; i++) {
            if (data.mustahik[i].jenisBantuan == jenisBantuan &&
                !sudahMenerima(data, data.mustahik[i].id))
                jumlahPenerimaSiapSalur++;
        }

        if (jumlahPenerimaSiapSalur == 0) {
            cout << "Tidak ada mustahik " << jenisBantuan
                 << " yang belum menerima bantuan.\n";
            continue;
        }

        long long totalDibutuhkan = jatah * jumlahPenerimaSiapSalur;
        cout << "Jumlah penerima siap salur : "
             << jumlahPenerimaSiapSalur << " mustahik\n";
        if (pilih == 1) {
            cout << "Jatah per mustahik         : " << rupiah(jatah) << "\n"
                 << "Total dibutuhkan           : "
                 << rupiah(totalDibutuhkan) << "\n"
                 << "Saldo BaitulMaal saat ini  : " << rupiah(saldo) << "\n";
        } else {
            cout << "Jatah per mustahik         : " << formatRibuan(jatah)
                 << " gram\n"
                 << "Total dibutuhkan           : "
                 << formatRibuan(totalDibutuhkan) << " gram\n"
                 << "Saldo BaitulMaal saat ini  : " << formatRibuan(saldo)
                 << " gram\n";
        }

        if (saldo < totalDibutuhkan) {
            long long kekurangan = totalDibutuhkan - saldo;
            if (pilih == 1)
                cout << "Saldo BaitulMaal uang kurang "
                     << rupiah(kekurangan)
                     << " dari total yang dibutuhkan. "
                     << "Distribusi dibatalkan.\n";
            else
                cout << "Saldo BaitulMaal beras kurang "
                     << formatRibuan(kekurangan)
                     << " gram dari total yang dibutuhkan. "
                     << "Distribusi dibatalkan.\n";
            continue;
        }
        if (data.jumlahDistribusi + jumlahPenerimaSiapSalur > MAKS_DATA) {
            cout << "Kapasitas data distribusi tidak cukup: dibutuhkan "
                 << jumlahPenerimaSiapSalur << " slot, sisa slot "
                 << (MAKS_DATA - data.jumlahDistribusi) << " dari "
                 << MAKS_DATA << " slot. Distribusi dibatalkan.\n";
            continue;
        }

        long long sisaSaldo = saldo - totalDibutuhkan;
        if (pilih == 1)
            cout << "Sisa saldo setelah distribusi: " << rupiah(sisaSaldo)
                 << "\n";
        else
            cout << "Sisa saldo setelah distribusi: "
                 << formatRibuan(sisaSaldo) << " gram\n";
        if (!bacaYaTidak("Jalankan distribusi sekarang?")) {
            cout << "Distribusi dibatalkan.\n";
            continue;
        }

        for (int i = 0; i < data.jumlahMustahik; i++) {
            const Mustahik &m = data.mustahik[i];
            if (m.jenisBantuan != jenisBantuan ||
                sudahMenerima(data, m.id))
                continue;
            HasilDistribusi &h = data.distribusi[data.jumlahDistribusi];
            h.idMustahik = m.id;
            h.nama = m.nama;
            h.asnaf = m.asnaf;
            h.jenisBantuan = jenisBantuan;
            h.diterimaUang = (pilih == 1) ? jatah : 0;
            h.diterimaBerasGram = (pilih == 1) ? 0 : jatah;
            data.jumlahDistribusi++;
            if (pilih == 1)
                cout << m.id << " | " << m.nama << " menerima "
                     << rupiah(jatah) << "\n";
            else
                cout << m.id << " | " << m.nama << " menerima "
                     << formatRibuan(jatah) << " gram\n";
        }

        if (pilih == 1)
            data.baitulmaal.uang -= totalDibutuhkan;
        else
            data.baitulmaal.berasGram -= totalDibutuhkan;

        cout << "Sesi distribusi " << jenisBantuan
             << " selesai. Sisa saldo BaitulMaal: ";
        if (pilih == 1)
            cout << rupiah(data.baitulmaal.uang) << "\n";
        else
            cout << formatRibuan(data.baitulmaal.berasGram) << " gram\n";
        simpanOtomatis(data);
    }
}

// ============================================================================
// BAGIAN AZRIL — Menu utama
// ============================================================================

int main() {
    DataZakat data;
    muatData(data);

    cout << "========================================\n"
         << "   SISTEM HITUNG & DISTRIBUSI ZAKAT\n"
         << "========================================\n";

    while (!cin.eof()) {
        cout << "\n--- Menu Utama ---\n"
             << "1. Input & Hitung Zakat (Muzakki)\n"
             << "2. Kelola Data Mustahik\n"
             << "3. Proses Distribusi Zakat\n"
             << "4. Laporan Rekapitulasi\n"
             << "5. Pengaturan Acuan Harga\n"
             << "6. Keluar\n";
        long long pilih = bacaAngka("Pilih menu: ", 1, 6);
        // Saat EOF, bacaAngka mengembalikan nilai minimum (1); jangan
        // sampai nilai itu memicu satu iterasi switch tambahan.
        if (cin.eof()) break;

        switch (pilih) {
            case 1: menuInputZakat(data); break;
            case 2: menuMustahik(data); break;
            case 3: distribusiZakat(data); break;
            case 4: tampilkanLaporan(data); break;
            case 5: menuPengaturan(data); break;
            case 6:
                cout << "Terima kasih. Program berakhir.\n"
                        "(Seluruh perubahan sudah tersimpan otomatis.)\n";
                return 0;
        }
    }
    return 0;
}
