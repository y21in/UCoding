/* =====================================================================
   DLAUNDRY - Program Laundry Self-Service (Bahasa C)
   Tugas Besar Praktikum Daskom

   Mengikuti flowchart "Dlaundry_Flowchart.pdf" (18 halaman).
   Nomor "Flowchart hal." di komentar tiap fungsi = nomor halaman PDF itu.

   Compile : gcc dlaundry.c -o dlaundry
   Jalankan: ./dlaundry        (Windows: dlaundry.exe)

   File data (biner, fread/fwrite):
     akun.dat  cabang.dat  mesin.dat  paket.dat  transaksi.dat  log.dat
   File teks (.txt) HANYA untuk nota digital: nota_<ID transaksi>.txt

   Akun admin (Login Admin) : username "admin"  password "admin123"
   Pembayaran               : Dompet Digital Sintetis (simulasi, tidak ada
                              uang sungguhan yang berpindah)
   ===================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* ========================= KONSTANTA ========================= */
#define ADMIN_USERNAME      "admin"
#define ADMIN_PASSWORD      "admin123"
#define MAKS_KESEMPATAN     3        /* kesempatan Login Admin                    */
#define MIN_PASSWORD        8        /* "minimal 8 karakter" (hal. 2)             */

#define KUOTA_PAKET         50.0f    /* kg per bulan (hal. 9)                     */
#define LAMA_KUNCI_DETIK    3600     /* mesin ditahan paling lama 1 jam (hal. 10) */
#define MESIN_AWAL_CABANG   5        /* jumlah mesin otomatis saat cabang dibuat  */

#define PERAN_USER          1
#define PERAN_ADMIN         2

#define STATUS_KOSONG       0
#define STATUS_DIPAKAI      1
#define STATUS_RUSAK        2

#define BELUM_LUNAS         0
#define LUNAS               1

#define METODE_DOMPET_1     1        /* Dompet Digital Sintetis 1 */
#define METODE_DOMPET_2     2        /* Dompet Digital Sintetis 2 */

#define INPUT_SALAH        -999999   /* hasil bacaInt() bila input bukan angka    */

/* Nama file data (biner) */
#define FILE_AKUN           "akun.dat"
#define FILE_CABANG         "cabang.dat"
#define FILE_MESIN          "mesin.dat"
#define FILE_PAKET          "paket.dat"
#define FILE_TRANSAKSI      "transaksi.dat"
#define FILE_LOG            "log.dat"

/* ===================== STRUCT (1 struct = 1 record) ===================== */
typedef struct {
    int  idAkun;
    char username[30];
    char password[30];
    int  peran;                    /* PERAN_USER / PERAN_ADMIN */
} Akun;

typedef struct {
    char  kode[12];
    char  nama[64];
    char  alamat[128];
    float tarifPerKg;              /* tarif tiap cabang (Rp per kg) */
} Cabang;

typedef struct {
    int    idMesin;                /* unik di seluruh cabang */
    char   kodeCabang[12];
    int    status;                 /* STATUS_KOSONG / DIPAKAI / RUSAK */
    time_t kunciSampai;            /* batas penahanan mesin, 0 = tidak dikunci */
} Mesin;

typedef struct {
    int   idAkun;
    float sisaKuota;               /* sisa kuota kiloan (kg) */
} Paket;

typedef struct {
    int    idTransaksi;
    int    idAkun;
    char   namaPelanggan[30];
    char   kodeCabang[12];
    float  beratKg;
    float  tarifPerKg;
    float  totalBayar;
    int    metode;                 /* METODE_DOMPET_1 / METODE_DOMPET_2 */
    int    statusBayar;            /* LUNAS / BELUM_LUNAS */
    time_t waktu;
} Transaksi;

typedef struct {
    time_t waktu;
    char   pengguna[30];
    char   aktivitas[100];
} Log;

/* ================= VARIABEL GLOBAL (sesi program) =================
   Flowchart hal. 1: "Deklarasi: pilihan, idAkun, peran dan kodeCabang" */
int  idAkunAktif    = 0;           /* idAkun akun yang sedang login      */
int  peranAktif     = 0;           /* peran: PERAN_USER / PERAN_ADMIN    */
char kodeCabangAktif[12] = "";     /* kodeCabang hasil fitur Pilih Cabang */
char usernameAktif[30]   = "";     /* nama pengguna aktif (untuk log/nota) */
int  keluarProgram  = 0;           /* 1 setelah memilih "0 Keluar"       */

const char *namaBulan[12] = {"Januari", "Februari", "Maret", "April", "Mei", "Juni",
                             "Juli", "Agustus", "September", "Oktober", "November", "Desember"};

/* ======================== PROTOTIPE FUNGSI ======================== */
/* --- fungsi pada flowchart (1 halaman = 1 fungsi) --- */
void gerbangUtama(void);        /* hal. 1  */
int  registrasiUser(void);      /* hal. 2  (return 1 = berhasil, 0 = gagal) */
void loginUser(void);           /* hal. 3  */
void loginAdmin(void);          /* hal. 4  */
void menuUser(void);            /* hal. 5  */
void pilihCabang(void);         /* hal. 6  */
void cekMesin(void);            /* hal. 7  */
void pembayaran(void);          /* hal. 8  */
void paket(void);               /* hal. 9  */
void booking(void);             /* hal. 10 */
void nota(void);                /* hal. 11 */
void menuAdmin(void);           /* hal. 12 */
void resetMesin(void);          /* hal. 13 */
void searchCustomer(void);      /* hal. 14 */
void peakHarian(void);          /* hal. 15 */
void peakBulanan(void);         /* hal. 16 */
void logAktivitas(void);        /* hal. 17 */
void tambahCabang(void);        /* hal. 18 */

/* --- fungsi pembantu (rincian langkah "baca/cari/perbarui file" pada flowchart) --- */
void  catatLog(const char *pengguna, const char *aktivitas);
void  tampilStatusMesin(void);
int   tampilMesinKosong(void);
int   cariCabang(const char *kode, Cabang *hasil);
int   cariMesin(int idMesin, Mesin *hasil);
int   ubahStatusMesin(int idMesin, int statusBaru, time_t kunciSampai);
float bacaSisaKuota(int idAkun);
int   simpanKuota(int idAkun, float sisaKuota);
int   usernameDipakai(const char *username, int kecualiIdAkun);
int   simpanAkun(const Akun *akunBaru);
int   idBerikutnya(const char *namaFile, size_t ukuranRecord);

/* --- utilitas input / format --- */
void  bacaTeks(char *tujuan, int ukuran);
int   bacaInt(void);
float bacaFloat(void);
void  keHurufBesar(char *teks);
const char *teksStatus(int status);
const char *teksMetode(int metode);
void  formatWaktu(time_t waktu, char *hasil, int ukuran);
void  formatRupiah(float nilai, char *hasil, int ukuran);
int   tanggalValid(int hari, int bulan, int tahun);

/* ===================================================================
   UTILITAS INPUT / FORMAT
   =================================================================== */

/* Membaca 1 baris teks dengan aman. Bila input habis (EOF) program ditutup. */
void bacaTeks(char *tujuan, int ukuran)
{
    int panjang, ch;

    if (fgets(tujuan, ukuran, stdin) == NULL) {
        printf("\n[Input berakhir. Program ditutup.]\n");
        exit(0);
    }
    panjang = (int)strlen(tujuan);
    while (panjang > 0 && (tujuan[panjang - 1] == '\n' || tujuan[panjang - 1] == '\r')) {
        tujuan[panjang - 1] = '\0';
        panjang--;
    }
    if (panjang == ukuran - 1) {            /* baris lebih panjang dari buffer: buang sisanya */
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
}

/* Membaca bilangan bulat; INPUT_SALAH bila bukan angka */
int bacaInt(void)
{
    char buf[64], *akhir;
    long nilai;

    bacaTeks(buf, sizeof(buf));
    nilai = strtol(buf, &akhir, 10);
    if (akhir == buf) return INPUT_SALAH;
    while (*akhir == ' ') akhir++;
    if (*akhir != '\0') return INPUT_SALAH;
    return (int)nilai;
}

/* Membaca bilangan desimal; -1 bila bukan angka */
float bacaFloat(void)
{
    char buf[64], *akhir;
    double nilai;

    bacaTeks(buf, sizeof(buf));
    nilai = strtod(buf, &akhir);
    if (akhir == buf) return -1;
    while (*akhir == ' ') akhir++;
    if (*akhir != '\0') return -1;
    return (float)nilai;
}

void keHurufBesar(char *teks)
{
    int i;
    for (i = 0; teks[i] != '\0'; i++) {
        teks[i] = (char)toupper((unsigned char)teks[i]);
    }
}

const char *teksStatus(int status)
{
    if (status == STATUS_KOSONG)  return "KOSONG";
    if (status == STATUS_DIPAKAI) return "DIPAKAI";
    if (status == STATUS_RUSAK)   return "RUSAK";
    return "?";
}

const char *teksMetode(int metode)
{
    if (metode == METODE_DOMPET_1) return "Dompet Digital Sintetis 1";
    if (metode == METODE_DOMPET_2) return "Dompet Digital Sintetis 2";
    return "?";
}

/* "dd-mm-yyyy hh:mm" */
void formatWaktu(time_t waktu, char *hasil, int ukuran)
{
    strftime(hasil, ukuran, "%d-%m-%Y %H:%M", localtime(&waktu));
}

/* 1234567 -> "Rp 1.234.567" */
void formatRupiah(float nilai, char *hasil, int ukuran)
{
    char angka[32], tmp[48];
    long bulat = (long)(nilai + 0.5f);
    int panjang, i, j = 0;

    sprintf(angka, "%ld", bulat);
    panjang = (int)strlen(angka);
    for (i = 0; i < panjang; i++) {
        if (i > 0 && (panjang - i) % 3 == 0) tmp[j++] = '.';
        tmp[j++] = angka[i];
    }
    tmp[j] = '\0';
    snprintf(hasil, ukuran, "Rp %s", tmp);
}

/* Apakah tanggal kalender valid? (memperhitungkan tahun kabisat) */
int tanggalValid(int hari, int bulan, int tahun)
{
    int hariPerBulan[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (tahun < 2000 || tahun > 2100 || bulan < 1 || bulan > 12 || hari < 1) return 0;
    if (bulan == 2 && ((tahun % 4 == 0 && tahun % 100 != 0) || tahun % 400 == 0)) {
        return hari <= 29;
    }
    return hari <= hariPerBulan[bulan - 1];
}

/* ===================================================================
   FUNGSI PEMBANTU (file .dat)
   =================================================================== */

/* ID berikutnya = jumlah record di file + 1 (file hanya bertambah) */
int idBerikutnya(const char *namaFile, size_t ukuranRecord)
{
    FILE *fp = fopen(namaFile, "rb");
    long ukuran = 0;

    if (fp != NULL) {
        fseek(fp, 0, SEEK_END);
        ukuran = ftell(fp);
        fclose(fp);
    }
    return (int)(ukuran / (long)ukuranRecord) + 1;
}

/* Menambah 1 record ke log.dat (waktu, pengguna, aktivitas) */
void catatLog(const char *pengguna, const char *aktivitas)
{
    FILE *fp;
    Log entri;

    memset(&entri, 0, sizeof(Log));
    entri.waktu = time(NULL);
    strncpy(entri.pengguna, pengguna, sizeof(entri.pengguna) - 1);
    strncpy(entri.aktivitas, aktivitas, sizeof(entri.aktivitas) - 1);

    fp = fopen(FILE_LOG, "ab");
    if (fp == NULL) return;
    fwrite(&entri, sizeof(Log), 1, fp);
    fclose(fp);
}

/* Mencari cabang berdasarkan kode. Return 1 = ditemukan */
int cariCabang(const char *kode, Cabang *hasil)
{
    FILE *fp = fopen(FILE_CABANG, "rb");
    Cabang c;
    int ditemukan = 0;

    if (fp == NULL) return 0;
    while (!ditemukan && fread(&c, sizeof(Cabang), 1, fp) == 1) {
        if (strcmp(c.kode, kode) == 0) {
            ditemukan = 1;
            if (hasil != NULL) *hasil = c;
        }
    }
    fclose(fp);
    return ditemukan;
}

/* Mencari mesin berdasarkan ID. Return 1 = ditemukan */
int cariMesin(int idMesin, Mesin *hasil)
{
    FILE *fp = fopen(FILE_MESIN, "rb");
    Mesin m;
    int ditemukan = 0;

    if (fp == NULL) return 0;
    while (!ditemukan && fread(&m, sizeof(Mesin), 1, fp) == 1) {
        if (m.idMesin == idMesin) {
            ditemukan = 1;
            if (hasil != NULL) *hasil = m;
        }
    }
    fclose(fp);
    return ditemukan;
}

/* Memperbarui status 1 mesin langsung di mesin.dat. Return 1 = berhasil */
int ubahStatusMesin(int idMesin, int statusBaru, time_t kunciSampai)
{
    FILE *fp = fopen(FILE_MESIN, "r+b");
    Mesin m;
    int selesai = 0;

    if (fp == NULL) return 0;
    while (!selesai && fread(&m, sizeof(Mesin), 1, fp) == 1) {
        if (m.idMesin == idMesin) {
            m.status = statusBaru;
            m.kunciSampai = kunciSampai;
            fseek(fp, -(long)sizeof(Mesin), SEEK_CUR);
            fwrite(&m, sizeof(Mesin), 1, fp);
            selesai = 1;
        }
    }
    fclose(fp);
    return selesai;
}

/* Membuka paket.dat mode baca & membaca sisa kuota pelanggan (0 bila belum punya paket) */
float bacaSisaKuota(int idAkun)
{
    FILE *fp = fopen(FILE_PAKET, "rb");
    Paket p;
    float hasil = 0;
    int ditemukan = 0;

    if (fp == NULL) return 0;
    while (!ditemukan && fread(&p, sizeof(Paket), 1, fp) == 1) {
        if (p.idAkun == idAkun) {
            hasil = p.sisaKuota;
            ditemukan = 1;
        }
    }
    fclose(fp);
    return hasil;
}

/* Membuka paket.dat mode tulis & menyimpan sisa kuota pelanggan
   (record lama ditimpa; bila belum ada, record baru ditambahkan). Return 1 = berhasil */
int simpanKuota(int idAkun, float sisaKuota)
{
    FILE *fp = fopen(FILE_PAKET, "r+b");
    Paket p;
    int selesai = 0;

    if (fp == NULL) fp = fopen(FILE_PAKET, "w+b");     /* file belum ada -> buat */
    if (fp == NULL) return 0;

    while (!selesai && fread(&p, sizeof(Paket), 1, fp) == 1) {
        if (p.idAkun == idAkun) {
            p.sisaKuota = sisaKuota;
            fseek(fp, -(long)sizeof(Paket), SEEK_CUR);
            fwrite(&p, sizeof(Paket), 1, fp);
            selesai = 1;
        }
    }
    if (!selesai) {
        p.idAkun = idAkun;
        p.sisaKuota = sisaKuota;
        fseek(fp, 0, SEEK_END);
        fwrite(&p, sizeof(Paket), 1, fp);
    }
    fclose(fp);
    return 1;
}

/* Apakah username sudah digunakan akun lain? (kecualiIdAkun = 0 -> periksa semua) */
int usernameDipakai(const char *username, int kecualiIdAkun)
{
    FILE *fp;
    Akun a;
    int dipakai = 0;

    if (strcmp(username, ADMIN_USERNAME) == 0) return 1;     /* nama admin dicadangkan */
    fp = fopen(FILE_AKUN, "rb");
    if (fp == NULL) return 0;
    while (!dipakai && fread(&a, sizeof(Akun), 1, fp) == 1) {
        if (strcmp(a.username, username) == 0 && a.idAkun != kecualiIdAkun) {
            dipakai = 1;
        }
    }
    fclose(fp);
    return dipakai;
}

/* Menimpa record akun (berdasarkan idAkun) di akun.dat. Return 1 = berhasil */
int simpanAkun(const Akun *akunBaru)
{
    FILE *fp = fopen(FILE_AKUN, "r+b");
    Akun a;
    int selesai = 0;

    if (fp == NULL) return 0;
    while (!selesai && fread(&a, sizeof(Akun), 1, fp) == 1) {
        if (a.idAkun == akunBaru->idAkun) {
            fseek(fp, -(long)sizeof(Akun), SEEK_CUR);
            fwrite(akunBaru, sizeof(Akun), 1, fp);
            selesai = 1;
        }
    }
    fclose(fp);
    return selesai;
}

/* Menampilkan mesin cabang aktif beserta statusnya + jumlah mesin kosong
   (langkah "lihat status mesin" pada hal. 7, juga dipakai kotak CEK MESIN pada hal. 10) */
void tampilStatusMesin(void)
{
    FILE *fp;
    Mesin m;
    int jumlahKosong = 0, adaMesin = 0;
    char waktuKunci[30];

    fp = fopen(FILE_MESIN, "rb");                       /* Membuka file mesin mode baca */
    if (fp == NULL) {
        printf("Data mesin belum tersedia.\n");
        return;
    }
    printf("\n=== STATUS MESIN CABANG %s ===\n", kodeCabangAktif);
    while (fread(&m, sizeof(Mesin), 1, fp) == 1) {      /* Membaca data semua mesin */
        if (strcmp(m.kodeCabang, kodeCabangAktif) != 0) continue;   /* hanya cabang terpilih */
        adaMesin = 1;
        printf("Mesin %d : %s", m.idMesin, teksStatus(m.status));
        if (m.status == STATUS_DIPAKAI && m.kunciSampai > 0) {
            formatWaktu(m.kunciSampai, waktuKunci, sizeof(waktuKunci));
            printf(" (ditahan s.d. %s)", waktuKunci);
        }
        printf("\n");
        if (m.status == STATUS_KOSONG) jumlahKosong++;  /* Menghitung jumlah mesin kosong */
    }
    fclose(fp);                                         /* Menutup file mesin */
    if (adaMesin == 0) printf("Belum ada mesin di cabang ini.\n");
    printf("Jumlah mesin kosong yang tersedia: %d\n", jumlahKosong);
}

/* Menampilkan mesin KOSONG di cabang aktif; mengembalikan jumlahnya (hal. 10) */
int tampilMesinKosong(void)
{
    FILE *fp = fopen(FILE_MESIN, "rb");
    Mesin m;
    int jumlah = 0;

    if (fp == NULL) return 0;
    printf("Mesin kosong di cabang %s:\n", kodeCabangAktif);
    while (fread(&m, sizeof(Mesin), 1, fp) == 1) {
        if (strcmp(m.kodeCabang, kodeCabangAktif) == 0 && m.status == STATUS_KOSONG) {
            printf("  - Mesin ID %d\n", m.idMesin);
            jumlah++;
        }
    }
    fclose(fp);
    return jumlah;
}

/* ===================================================================
   GERBANG UTAMA, REGISTRASI, LOGIN  (hal. 1 - 4)
   =================================================================== */

/* Flowchart hal. 2 - Registrasi User.
   Return 1 = registrasi berhasil, 0 = gagal / dibatalkan */
int registrasiUser(void)
{
    char username[30], password[30];
    int statusSimpan = 0;
    Akun akun;
    FILE *fp;

    printf("\n=== REGISTRASI USER ===\n");
    while (1) {                                         /* "minta input ulang" */
        printf("Username (ketik 0 untuk batal): ");
        bacaTeks(username, sizeof(username));
        if (strcmp(username, "0") == 0) {
            printf("Registrasi dibatalkan.\n");
            return 0;
        }
        printf("Password (minimal %d karakter): ", MIN_PASSWORD);
        bacaTeks(password, sizeof(password));

        if (strlen(username) == 0) {
            printf("Username tidak boleh kosong; minta input ulang\n");
            continue;
        }
        if (usernameDipakai(username, 0)) {             /* Apakah username sudah digunakan? */
            printf("Username sudah dipakai; minta input ulang\n");
            continue;
        }
        if (strlen(password) < MIN_PASSWORD) {          /* Apakah password tidak memenuhi aturan? */
            printf("Password terlalu lemah; minta input ulang\n");
            continue;
        }
        break;
    }

    memset(&akun, 0, sizeof(Akun));
    akun.idAkun = idBerikutnya(FILE_AKUN, sizeof(Akun));
    strcpy(akun.username, username);
    strcpy(akun.password, password);
    akun.peran = PERAN_USER;

    fp = fopen(FILE_AKUN, "ab");                        /* Buka akun.dat mode append */
    if (fp != NULL && fwrite(&akun, sizeof(Akun), 1, fp) == 1) {
        statusSimpan = 1;                               /* Apakah data akun berhasil ditulis? */
    }

    if (statusSimpan == 1) {
        printf("Registrasi Berhasil (ID akun Anda: %d)\n", akun.idAkun);
        catatLog(username, "Registrasi akun baru");
    } else {
        printf("Gagal Menyimpan\n");
    }
    if (fp != NULL) fclose(fp);                         /* Tutup File */
    return statusSimpan;                                /* return 1 / return 0 */
}

/* Flowchart hal. 3 - Login User */
void loginUser(void)
{
    char username[30], password[30];
    int ditemukan = 0;
    Akun akun;
    FILE *fpUser;

    printf("\n=== LOGIN USER ===\n");
    fpUser = fopen(FILE_AKUN, "rb");                    /* Membuka File User mode baca */
    printf("Username: ");
    bacaTeks(username, sizeof(username));
    printf("Password: ");
    bacaTeks(password, sizeof(password));

    if (fpUser != NULL) {
        while (!ditemukan && fread(&akun, sizeof(Akun), 1, fpUser) == 1) {
            if (akun.peran == PERAN_USER && strcmp(akun.username, username) == 0 &&
                strcmp(akun.password, password) == 0) {
                ditemukan = 1;                          /* Username dan Password benar? */
            }
        }
    }

    if (ditemukan) {
        printf("Login Berhasil\n");
        if (fpUser != NULL) fclose(fpUser);             /* Menutup File User */
        idAkunAktif = akun.idAkun;
        peranAktif = PERAN_USER;
        strcpy(usernameAktif, akun.username);
        strcpy(kodeCabangAktif, "");
        catatLog(usernameAktif, "Login user");
        menuUser();                                     /* MENU USER */
    } else {
        printf("Login gagal\n");
        if (fpUser != NULL) fclose(fpUser);             /* Menutup File User */
        /* GERBANG UTAMA: fungsi selesai, main() menampilkan gerbangUtama() lagi */
    }
}

/* Flowchart hal. 4 - Login Admin (maks. MAKS_KESEMPATAN kali) */
void loginAdmin(void)
{
    char username[30], password[30];
    int kesempatan = MAKS_KESEMPATAN;

    printf("\n=== LOGIN ADMIN ===\n");
    printf("Username admin: ");
    bacaTeks(username, sizeof(username));
    printf("Password: ");
    bacaTeks(password, sizeof(password));

    /* Apakah Username dan password benar? (NO -> kesempatan berkurang -> ulangi) */
    while (strcmp(username, ADMIN_USERNAME) != 0 || strcmp(password, ADMIN_PASSWORD) != 0) {
        kesempatan--;                                   /* Kesempatan berkurang */
        if (kesempatan <= 0) {                          /* Apakah kesempatan habis? */
            printf("Kesempatan habis\n");
            return;                                     /* GERBANG UTAMA */
        }
        printf("Login gagal. Sisa kesempatan: %d\n", kesempatan);
        printf("Username admin: ");
        bacaTeks(username, sizeof(username));
        printf("Password: ");
        bacaTeks(password, sizeof(password));
    }

    printf("Login berhasil\n");
    idAkunAktif = 0;
    peranAktif = PERAN_ADMIN;
    strcpy(usernameAktif, ADMIN_USERNAME);
    strcpy(kodeCabangAktif, "");
    catatLog(usernameAktif, "Login admin");
    menuAdmin();                                        /* MENU ADMIN */
}

/* Flowchart hal. 1 - Gerbang Utama (selesai setelah 1 aksi; main() memanggilnya berulang) */
void gerbangUtama(void)
{
    int pilihan;

    do {
        printf("\n==============================\n");
        printf("      GERBANG UTAMA DLAUNDRY\n");
        printf("==============================\n");
        printf("1 Registrasi User\n");
        printf("2 Login User\n");
        printf("3 Login Admin\n");
        printf("0 Keluar\n");
        printf("Pilih: ");
        pilihan = bacaInt();

        if (pilihan == 1) {
            registrasiUser();
        } else if (pilihan == 2) {
            loginUser();
        } else if (pilihan == 3) {
            loginAdmin();
        } else if (pilihan == 0) {
            printf("Terimakasih sudah berkunjung!\n");
            keluarProgram = 1;
        } else {
            printf("Masukkan hanya angka 1-3 dan 0\n");
        }
    } while (pilihan != 1 && pilihan != 2 && pilihan != 3 && pilihan != 0);
}

/* ===================================================================
   MENU USER & FITUR USER  (hal. 5 - 11)
   =================================================================== */

/* Flowchart hal. 5 - Menu User */
void menuUser(void)
{
    int pilihan;

    do {
        printf("\n==============================\n");
        printf("        MENU USER DLAUNDRY\n");
        printf("==============================\n");
        printf("Pengguna: %s | Cabang: %s\n", usernameAktif,
               strlen(kodeCabangAktif) > 0 ? kodeCabangAktif : "(belum dipilih)");
        printf("1 Pilih Cabang\n");
        printf("2 Cek Mesin\n");
        printf("3 Pembayaran\n");
        printf("4 Paket\n");
        printf("5 Booking\n");
        printf("6 Nota\n");
        printf("0 Logout\n");
        printf("Pilih: ");
        pilihan = bacaInt();

        if (pilihan == 1) {
            pilihCabang();
        } else if (pilihan == 2) {
            cekMesin();
        } else if (pilihan == 3) {
            pembayaran();
        } else if (pilihan == 4) {
            paket();
        } else if (pilihan == 5) {
            booking();
        } else if (pilihan == 6) {
            nota();
        } else if (pilihan == 0) {
            catatLog(usernameAktif, "Logout user");
            printf("Program telah selesai (logout berhasil).\n");
            idAkunAktif = 0;
            peranAktif = 0;
            strcpy(usernameAktif, "");
            strcpy(kodeCabangAktif, "");
        } else {
            printf("Masukkan hanya angka 1-6 dan 0\n");
        }
    } while (pilihan != 0);
}

/* Flowchart hal. 6 - Pilih Cabang Gerai Laundry */
void pilihCabang(void)
{
    Cabang cabang;
    char kodePilihan[12];
    int jumlah = 0, ditemukan = 0;
    FILE *fp;

    fp = fopen(FILE_CABANG, "rb");                      /* Buka file cabang mode baca biner */
    if (fp == NULL) {                                   /* Apakah file cabang berhasil dibuka? */
        printf("File cabang tidak tersedia\n");
        return;                                         /* (Tutup File: tidak ada yang perlu ditutup) */
    }

    printf("\n=== PILIH CABANG GERAI LAUNDRY ===\n");
    printf("%-8s %-22s %-32s %s\n", "KODE", "NAMA", "ALAMAT", "TARIF/KG");
    while (fread(&cabang, sizeof(Cabang), 1, fp) == 1) {    /* kode, nama, alamat, tarif tiap cabang */
        printf("%-8s %-22s %-32s Rp %.0f\n", cabang.kode, cabang.nama, cabang.alamat, cabang.tarifPerKg);
        jumlah++;
    }
    if (jumlah == 0) {
        printf("File cabang tidak tersedia (belum ada cabang)\n");
        fclose(fp);
        return;
    }

    printf("Pilih kode cabang terdekat berdasarkan alamat: ");
    bacaTeks(kodePilihan, sizeof(kodePilihan));
    keHurufBesar(kodePilihan);

    rewind(fp);                                         /* Apakah kode cabang ditemukan? */
    while (!ditemukan && fread(&cabang, sizeof(Cabang), 1, fp) == 1) {
        if (strcmp(cabang.kode, kodePilihan) == 0) ditemukan = 1;
    }

    if (ditemukan) {
        strcpy(kodeCabangAktif, cabang.kode);           /* Simpan kode cabang sebagai pilihan aktif */
        printf("Cabang aktif: %s - %s\n", cabang.kode, cabang.nama);
        catatLog(usernameAktif, "Memilih cabang");
    } else {
        printf("Kode cabang tidak ditemukan\n");
    }
    fclose(fp);                                         /* Tutup File */
}

/* Flowchart hal. 7 - Cek Ketersediaan Mesin Cuci */
void cekMesin(void)
{
    int pilihan;

    if (strlen(kodeCabangAktif) == 0) {                 /* Apakah cabang sudah dipilih? */
        printf("Pilih cabang terlebih dahulu\n");
        return;                                         /* MENU USER */
    }

    printf("\n=== CEK MESIN ===\n");
    printf("1 Lihat status mesin\n");
    printf("0 Kembali\n");
    printf("Pilih: ");
    pilihan = bacaInt();

    if (pilihan == 1) {                                 /* Apakah memilih lihat status mesin? */
        tampilStatusMesin();
    }
    /* MENU USER */
}

/* Flowchart hal. 8 - Simulasi Pembayaran Langsung (Dompet Digital Sintetis) */
void pembayaran(void)
{
    float beratKg, tarifPerKg, totalBayar;
    int metode;
    char rupiah[32];
    Cabang cabang;
    Transaksi t;
    FILE *fp;

    if (strlen(kodeCabangAktif) == 0 || !cariCabang(kodeCabangAktif, &cabang)) {
        printf("Pilih cabang terlebih dahulu (tarif per kg mengikuti cabang)\n");
        return;
    }
    tarifPerKg = cabang.tarifPerKg;

    printf("\n=== SIMULASI PEMBAYARAN LANGSUNG ===\n");
    printf("Cabang %s | Tarif: Rp %.0f / kg\n", cabang.kode, tarifPerKg);
    printf("Masukkan berat cucian eceran (kg): ");
    beratKg = bacaFloat();
    if (beratKg <= 0) {
        printf("Berat cucian tidak valid\n");
        return;
    }

    totalBayar = beratKg * tarifPerKg;                  /* total bayar = berat (kg) x tarif / kg */
    formatRupiah(totalBayar, rupiah, sizeof(rupiah));

    do {                                                /* Apakah metode bernilai 1 atau 2? */
        printf("Total bayar: %s\n", rupiah);
        printf("Metode pembayaran (simulasi, tidak ada uang sungguhan):\n");
        printf("1 %s\n", teksMetode(METODE_DOMPET_1));
        printf("2 %s\n", teksMetode(METODE_DOMPET_2));
        printf("0 Batal\n");
        printf("Pilih metode: ");
        metode = bacaInt();
        if (metode == 0) {
            printf("Pembayaran dibatalkan\n");
            return;
        }
        if (metode != METODE_DOMPET_1 && metode != METODE_DOMPET_2) {
            printf("Metode tidak valid\n");
        }
    } while (metode != METODE_DOMPET_1 && metode != METODE_DOMPET_2);

    /* Memproses simulasi pembayaran instan: buka file transaksi (mode tambah), simpan data */
    memset(&t, 0, sizeof(Transaksi));
    t.idTransaksi = idBerikutnya(FILE_TRANSAKSI, sizeof(Transaksi));
    t.idAkun = idAkunAktif;
    strcpy(t.namaPelanggan, usernameAktif);
    strcpy(t.kodeCabang, kodeCabangAktif);
    t.beratKg = beratKg;
    t.tarifPerKg = tarifPerKg;
    t.totalBayar = totalBayar;
    t.metode = metode;
    t.statusBayar = LUNAS;
    t.waktu = time(NULL);

    fp = fopen(FILE_TRANSAKSI, "ab");
    if (fp == NULL || fwrite(&t, sizeof(Transaksi), 1, fp) != 1) {
        printf("Gagal menyimpan transaksi\n");
        if (fp != NULL) fclose(fp);
        return;
    }
    printf("Pembayaran berhasil, status LUNAS (ID Transaksi: %d)\n", t.idTransaksi);
    fclose(fp);                                         /* Menutup file transaksi */
    catatLog(usernameAktif, "Pembayaran eceran");
    /* MENU USER */
}

/* Flowchart hal. 9 - Beli & Cek Kuota Paket Bulanan */
void paket(void)
{
    int pilihan;
    float kuotaPaket = KUOTA_PAKET, sisaKuota;

    printf("\n=== PAKET BULANAN ===\n");
    printf("1 Beli paket (%.0f kg / bulan)\n", kuotaPaket);
    printf("2 Cek sisa kuota\n");
    printf("Pilih: ");
    pilihan = bacaInt();

    if (pilihan == 1) {                                 /* Apakah memilih Beli paket? */
        if (simpanKuota(idAkunAktif, kuotaPaket)) {     /* Membuka file paket mode tulis */
            printf("Paket berhasil dibeli (kuota %.0f kg)\n", kuotaPaket);
            catatLog(usernameAktif, "Beli paket bulanan");
        } else {
            printf("Gagal menyimpan paket\n");
        }
    } else if (pilihan == 2) {                          /* Membuka file paket mode baca */
        sisaKuota = bacaSisaKuota(idAkunAktif);         /* Membaca sisa kuota pelanggan */
        printf("Sisa kuota: %.1f kg\n", sisaKuota);
    } else {
        printf("Pilihan tidak valid\n");
    }
    /* Menutup file paket -> MENU USER */
}

/* Flowchart hal. 10 - Booking Paket Mesin Jarak Jauh */
void booking(void)
{
    int idMesin, valid;
    float kgCucian, sisaKuota;
    Mesin m;
    char waktuKunci[30];

    if (strlen(kodeCabangAktif) == 0) {
        printf("Pilih cabang terlebih dahulu\n");
        return;
    }

    sisaKuota = bacaSisaKuota(idAkunAktif);
    if (sisaKuota <= 0) {                               /* Apakah sisa kuota lebih dari 0? */
        printf("Kuota habis atau belum memiliki paket\n");
        return;
    }

    printf("\n=== BOOKING PAKET MESIN JARAK JAUH ===\n");
    printf("Sisa kuota Anda: %.1f kg\n", sisaKuota);
    do {
        /* Menampilkan mesin kosong dan menerima input id mesin dan kg cucian */
        if (tampilMesinKosong() == 0) {
            printf("Tidak ada mesin kosong di cabang ini saat ini\n");
            return;
        }
        printf("Input ID mesin (0 untuk batal): ");
        idMesin = bacaInt();
        if (idMesin == 0) {
            printf("Booking dibatalkan\n");
            return;
        }
        printf("Input berat cucian (kg): ");
        kgCucian = bacaFloat();

        /* Apakah mesin kosong dan kg cucian tidak melebihi sisa kuota? */
        valid = (cariMesin(idMesin, &m) && strcmp(m.kodeCabang, kodeCabangAktif) == 0 &&
                 m.status == STATUS_KOSONG && kgCucian > 0 && kgCucian <= sisaKuota);
        if (!valid) {
            printf("Booking gagal (mesin tidak kosong / ID salah / berat melebihi sisa kuota)\n");
        }
    } while (!valid);

    /* Mengunci mesin selama 30 menit sampai 1 jam */
    m.kunciSampai = time(NULL) + LAMA_KUNCI_DETIK;
    ubahStatusMesin(idMesin, STATUS_DIPAKAI, m.kunciSampai);

    sisaKuota = sisaKuota - kgCucian;                   /* sisa kuota = sisa kuota - kg cucian */
    simpanKuota(idAkunAktif, sisaKuota);

    tampilStatusMesin();                                /* CEK MESIN */

    formatWaktu(m.kunciSampai, waktuKunci, sizeof(waktuKunci));
    printf("Booking berhasil! Mesin %d ditahan sampai %s\n", idMesin, waktuKunci);
    printf("Sisa kuota: %.1f kg\n", sisaKuota);
    catatLog(usernameAktif, "Booking mesin jarak jauh");
    /* MENU USER */
}

/* Flowchart hal. 11 - Cetak Nota Pembayaran (satu-satunya file .txt) */
void nota(void)
{
    int idTransaksi, ditemukan = 0;
    Transaksi t;
    char namaFile[40], rupiah[32], waktuTransaksi[30];
    FILE *fp, *fNota;

    printf("\n=== CETAK NOTA PEMBAYARAN ===\n");
    printf("Masukkan ID transaksi: ");
    idTransaksi = bacaInt();

    /* Mencari data transaksi pada file transaksi lalu menutup file */
    fp = fopen(FILE_TRANSAKSI, "rb");
    if (fp != NULL) {
        while (!ditemukan && fread(&t, sizeof(Transaksi), 1, fp) == 1) {
            if (t.idTransaksi == idTransaksi && t.idAkun == idAkunAktif) ditemukan = 1;
        }
        fclose(fp);
    }

    if (ditemukan && t.statusBayar == LUNAS) {          /* ditemukan dan berstatus lunas? */
        sprintf(namaFile, "nota_%d.txt", t.idTransaksi);
        fNota = fopen(namaFile, "w");                   /* Membuat file nota digital mode tulis */
        if (fNota == NULL) {
            printf("Gagal membuat file nota\n");
            return;
        }
        formatRupiah(t.totalBayar, rupiah, sizeof(rupiah));
        strftime(waktuTransaksi, sizeof(waktuTransaksi), "%d-%m-%Y %H:%M", localtime(&t.waktu));

        fprintf(fNota, "==========================================\n");
        fprintf(fNota, "                DLAUNDRY\n");
        fprintf(fNota, "           NOTA PEMBAYARAN DIGITAL\n");
        fprintf(fNota, "==========================================\n");
        fprintf(fNota, "ID Transaksi : %d\n", t.idTransaksi);
        fprintf(fNota, "Waktu        : %s\n", waktuTransaksi);
        fprintf(fNota, "Pelanggan    : %s (ID akun %d)\n", t.namaPelanggan, t.idAkun);
        fprintf(fNota, "Cabang       : %s\n", t.kodeCabang);
        fprintf(fNota, "------------------------------------------\n");
        fprintf(fNota, "Berat cucian : %.1f kg\n", t.beratKg);
        fprintf(fNota, "Tarif        : Rp %.0f / kg\n", t.tarifPerKg);
        fprintf(fNota, "Total        : %s\n", rupiah);
        fprintf(fNota, "Metode       : %s (simulasi)\n", teksMetode(t.metode));
        fprintf(fNota, "Status       : LUNAS\n");
        fprintf(fNota, "==========================================\n");
        fprintf(fNota, "Pembayaran bersifat simulasi, tidak ada\n");
        fprintf(fNota, "uang sungguhan yang berpindah.\n");
        fclose(fNota);                                  /* Menutup file nota */

        printf("Nota digital berhasil dibuat: %s\n", namaFile);
        catatLog(usernameAktif, "Cetak nota");
    } else {
        printf("Transaksi tidak ditemukan atau belum lunas\n");
    }
    /* MENU USER */
}

/* ===================================================================
   MENU ADMIN & FITUR ADMIN  (hal. 12 - 18)
   =================================================================== */

/* Flowchart hal. 12 - Menu Admin */
void menuAdmin(void)
{
    int pilihan;

    do {
        printf("\n==============================\n");
        printf("       MENU ADMIN DLAUNDRY\n");
        printf("==============================\n");
        printf("1 Reset Mesin\n");
        printf("2 Search Customer\n");
        printf("3 Peak Harian\n");
        printf("4 Peak Bulanan\n");
        printf("5 Log\n");
        printf("6 Tambah Cabang\n");
        printf("0 Logout\n");
        printf("Pilih: ");
        pilihan = bacaInt();

        if (pilihan == 1) {
            resetMesin();
        } else if (pilihan == 2) {
            searchCustomer();
        } else if (pilihan == 3) {
            peakHarian();
        } else if (pilihan == 4) {
            peakBulanan();
        } else if (pilihan == 5) {
            logAktivitas();
        } else if (pilihan == 6) {
            tambahCabang();
        } else if (pilihan == 0) {
            catatLog(usernameAktif, "Logout admin");
            printf("Logout admin berhasil.\n");
            peranAktif = 0;
            strcpy(usernameAktif, "");
        } else {
            printf("Masukkan hanya angka 1-6 dan 0\n");
        }
    } while (pilihan != 0);
}

/* Flowchart hal. 13 - Reset Status Mesin */
void resetMesin(void)
{
    int idMesin, statusBaru, ditemukan;
    Mesin m;
    FILE *fp;
    char pesan[100];

    fp = fopen(FILE_MESIN, "rb");                       /* Buka mesin.dat & tampilkan daftar mesin */
    if (fp == NULL) {
        printf("Data mesin belum tersedia\n");
        return;
    }
    printf("\n=== RESET STATUS MESIN ===\n");
    printf("%-8s %-10s %s\n", "ID", "CABANG", "STATUS");
    while (fread(&m, sizeof(Mesin), 1, fp) == 1) {
        printf("%-8d %-10s %s\n", m.idMesin, m.kodeCabang, teksStatus(m.status));
    }
    fclose(fp);

    do {                                                /* ID mesin ditemukan? NO -> input ulang */
        printf("Masukkan ID mesin (0 untuk batal): ");
        idMesin = bacaInt();
        if (idMesin == 0) {
            printf("Reset mesin dibatalkan\n");
            return;
        }
        ditemukan = cariMesin(idMesin, &m);
        if (!ditemukan) {
            printf("Mesin tidak ditemukan; kembali\n");
        }
    } while (!ditemukan);

    do {
        printf("Masukkan status baru (0 = KOSONG, 1 = DIPAKAI, 2 = RUSAK): ");
        statusBaru = bacaInt();
        if (statusBaru != STATUS_KOSONG && statusBaru != STATUS_DIPAKAI && statusBaru != STATUS_RUSAK) {
            printf("Status tidak valid\n");
        }
    } while (statusBaru != STATUS_KOSONG && statusBaru != STATUS_DIPAKAI && statusBaru != STATUS_RUSAK);

    /* Perbarui mesin.dat; simpan perubahan; catat aktivitas admin ke log */
    ubahStatusMesin(idMesin, statusBaru, 0);
    sprintf(pesan, "Reset status mesin ID %d (%s) menjadi %s", idMesin, m.kodeCabang, teksStatus(statusBaru));
    catatLog(usernameAktif, pesan);
    printf("Status mesin berhasil diperbarui menjadi %s\n", teksStatus(statusBaru));
}

/* Flowchart hal. 14 - Search & Customer Data Override */
void searchCustomer(void)
{
    char kataKunci[30], konfirmasi[10], teksKuota[32], *akhir;
    Akun akun, dataBaru;
    float tambahanKuota, sisaKuota;
    int ditemukan = 0, idCari = 0, angka = 1, i, valid;
    FILE *fp;
    char pesan[100];

    printf("\n=== SEARCH & CUSTOMER DATA OVERRIDE ===\n");
    printf("Input ID akun atau username pelanggan: ");
    bacaTeks(kataKunci, sizeof(kataKunci));

    for (i = 0; kataKunci[i] != '\0'; i++) {            /* kata kunci angka semua = ID akun */
        if (!isdigit((unsigned char)kataKunci[i])) angka = 0;
    }
    if (angka && strlen(kataKunci) > 0) idCari = atoi(kataKunci);

    fp = fopen(FILE_AKUN, "rb");                        /* Cari akun (akun.dat) */
    if (fp != NULL) {
        while (!ditemukan && fread(&akun, sizeof(Akun), 1, fp) == 1) {
            if (akun.peran == PERAN_USER &&
                ((idCari > 0 && akun.idAkun == idCari) || strcmp(akun.username, kataKunci) == 0)) {
                ditemukan = 1;
            }
        }
        fclose(fp);
    }

    if (!ditemukan) {                                   /* Data pelanggan ditemukan? */
        printf("Pelanggan tidak ditemukan; kembali ke menu admin\n");
        return;
    }

    sisaKuota = bacaSisaKuota(akun.idAkun);             /* sisa kuota dari paket.dat */
    printf("\n--- Profil pelanggan ---\n");
    printf("ID akun    : %d\n", akun.idAkun);
    printf("Username   : %s\n", akun.username);
    printf("Password   : ********\n");
    printf("Sisa kuota : %.1f kg\n", sisaKuota);

    printf("Apakah admin mau membuat perubahan? (y/n): ");
    bacaTeks(konfirmasi, sizeof(konfirmasi));
    if (konfirmasi[0] != 'y' && konfirmasi[0] != 'Y') {
        printf("Perubahan dibatalkan; kembali ke menu admin\n");
        return;
    }

    /* Input perubahan profil dan/atau tambahan kuota kg (kosongkan bila tidak diubah) */
    dataBaru = akun;
    printf("Username baru (kosong = tidak diubah): ");
    bacaTeks(dataBaru.username, sizeof(dataBaru.username));
    if (strlen(dataBaru.username) == 0) strcpy(dataBaru.username, akun.username);
    printf("Password baru (kosong = tidak diubah): ");
    bacaTeks(dataBaru.password, sizeof(dataBaru.password));
    if (strlen(dataBaru.password) == 0) strcpy(dataBaru.password, akun.password);
    printf("Tambahan kuota (kg, kosong = 0): ");
    bacaTeks(teksKuota, sizeof(teksKuota));
    if (strlen(teksKuota) == 0) {
        tambahanKuota = 0;
    } else {
        tambahanKuota = (float)strtod(teksKuota, &akhir);
        if (*akhir != '\0') tambahanKuota = -1;
    }

    /* Data baru valid? */
    valid = 1;
    if (usernameDipakai(dataBaru.username, akun.idAkun)) valid = 0;
    if (strlen(dataBaru.password) < MIN_PASSWORD) valid = 0;
    if (tambahanKuota < 0) valid = 0;
    if (!valid) {
        printf("Data tidak valid; kembali ke menu admin\n");
        return;
    }

    /* Perbarui file akun / paket; catat log; tampilkan berhasil */
    simpanAkun(&dataBaru);
    if (tambahanKuota > 0) {
        simpanKuota(akun.idAkun, sisaKuota + tambahanKuota);
    }
    sprintf(pesan, "Override data customer ID %d (%s), tambahan kuota %.1f kg",
            akun.idAkun, dataBaru.username, tambahanKuota);
    catatLog(usernameAktif, pesan);
    printf("Data pelanggan berhasil diperbarui\n");
    if (tambahanKuota > 0) {
        printf("Kuota sekarang: %.1f kg\n", sisaKuota + tambahanKuota);
    }
    /* MENU ADMIN */
}

/* Flowchart hal. 15 - Analisis Peak Income Harian (per jam pada 1 tanggal) */
void peakHarian(void)
{
    char tanggal[32];
    int hari, bulan, tahun, jamPuncak = 0, jam, adaTransaksi;
    float totalPerJam[24], pendapatanPuncak;
    char rupiah[32];
    Transaksi transaksi;
    struct tm *tmWaktu;
    FILE *fp;

    printf("\n=== ANALISIS PEAK INCOME HARIAN ===\n");
    while (1) {
        printf("Input tanggal analisis (format DD-MM-YYYY, 0 untuk batal): ");
        bacaTeks(tanggal, sizeof(tanggal));
        if (strcmp(tanggal, "0") == 0) {
            printf("Analisis dibatalkan\n");
            return;
        }

        /* Apakah tanggal kalender valid? */
        if (sscanf(tanggal, "%d-%d-%d", &hari, &bulan, &tahun) != 3 || !tanggalValid(hari, bulan, tahun)) {
            printf("Format/tanggal tidak valid\n");
            continue;
        }

        /* Baca Transaksi: pilih transaksi LUNAS pada tanggal itu; jumlahkan total per jam */
        for (jam = 0; jam < 24; jam++) totalPerJam[jam] = 0;
        adaTransaksi = 0;
        fp = fopen(FILE_TRANSAKSI, "rb");
        if (fp != NULL) {
            while (fread(&transaksi, sizeof(Transaksi), 1, fp) == 1) {
                tmWaktu = localtime(&transaksi.waktu);
                if (transaksi.statusBayar == LUNAS && tmWaktu->tm_mday == hari &&
                    tmWaktu->tm_mon + 1 == bulan && tmWaktu->tm_year + 1900 == tahun) {
                    totalPerJam[tmWaktu->tm_hour] += transaksi.totalBayar;
                    adaTransaksi = 1;
                }
            }
            fclose(fp);
        }

        if (!adaTransaksi) {                            /* Ada transaksi LUNAS? */
            printf("Tidak ada transaksi pada tanggal tersebut\n");
            continue;
        }
        break;
    }

    /* Cari nilai terbesar pada totalPerJam, tentukan jam puncak */
    pendapatanPuncak = totalPerJam[0];
    for (jam = 1; jam < 24; jam++) {
        if (totalPerJam[jam] > pendapatanPuncak) {
            pendapatanPuncak = totalPerJam[jam];
            jamPuncak = jam;
        }
    }

    printf("\nPendapatan per jam pada %02d-%02d-%04d:\n", hari, bulan, tahun);
    for (jam = 0; jam < 24; jam++) {
        if (totalPerJam[jam] > 0) {
            formatRupiah(totalPerJam[jam], rupiah, sizeof(rupiah));
            printf("  Jam %02d.00 - %02d.59 : %s\n", jam, jam, rupiah);
        }
    }
    formatRupiah(pendapatanPuncak, rupiah, sizeof(rupiah));
    printf("Jam puncak: %02d.00 - %02d.59 dengan pendapatan tertinggi %s\n", jamPuncak, jamPuncak, rupiah);
}

/* Flowchart hal. 16 - Analisis Peak Income Bulanan (per bulan pada 1 tahun) */
void peakBulanan(void)
{
    int tahun, bulan, bulanPuncak = 0, adaTransaksi = 0;
    float totalPerBulan[12], pendapatanPuncak;
    char rupiah[32];
    Transaksi transaksi;
    struct tm *tmWaktu;
    FILE *fp;

    printf("\n=== ANALISIS PEAK INCOME BULANAN ===\n");
    do {                                                /* Tahun valid? NO -> input ulang */
        printf("Input tahun analisis (YYYY, 0 untuk batal): ");
        tahun = bacaInt();
        if (tahun == 0) {
            printf("Analisis dibatalkan\n");
            return;
        }
        if (tahun < 2000 || tahun > 2100) {
            printf("Tahun tidak valid\n");
        }
    } while (tahun < 2000 || tahun > 2100);

    /* Baca Transaksi LUNAS pada tahun itu; kelompokkan & jumlahkan untuk bulan 1 sampai 12 */
    for (bulan = 0; bulan < 12; bulan++) totalPerBulan[bulan] = 0;
    fp = fopen(FILE_TRANSAKSI, "rb");
    if (fp != NULL) {
        while (fread(&transaksi, sizeof(Transaksi), 1, fp) == 1) {
            tmWaktu = localtime(&transaksi.waktu);
            if (transaksi.statusBayar == LUNAS && tmWaktu->tm_year + 1900 == tahun) {
                totalPerBulan[tmWaktu->tm_mon] += transaksi.totalBayar;
                adaTransaksi = 1;
            }
        }
        fclose(fp);
    }

    if (!adaTransaksi) {                                /* Ada transaksi pada tahun tersebut? */
        printf("Tidak ada transaksi pada tahun tersebut\n");
        return;
    }

    /* Pencarian total bulanan terbesar; tentukan bulan dengan peak income */
    pendapatanPuncak = totalPerBulan[0];
    for (bulan = 1; bulan < 12; bulan++) {
        if (totalPerBulan[bulan] > pendapatanPuncak) {
            pendapatanPuncak = totalPerBulan[bulan];
            bulanPuncak = bulan;
        }
    }

    printf("\nPendapatan per bulan tahun %d:\n", tahun);
    for (bulan = 0; bulan < 12; bulan++) {
        formatRupiah(totalPerBulan[bulan], rupiah, sizeof(rupiah));
        printf("  %-10s : %s\n", namaBulan[bulan], rupiah);
    }
    formatRupiah(pendapatanPuncak, rupiah, sizeof(rupiah));
    printf("Bulan puncak: %s dengan total pendapatan %s\n", namaBulan[bulanPuncak], rupiah);
}

/* Flowchart hal. 17 - Lihat Log Seluruh Riwayat Aktivitas */
void logAktivitas(void)
{
    Log *dataLog, tmpLog;
    int jumlahLog = 0, i, j;
    long ukuran = 0;
    char waktuLog[30];
    FILE *fp;

    fp = fopen(FILE_LOG, "rb");                         /* Buka log.dat mode baca */
    if (fp != NULL) {
        fseek(fp, 0, SEEK_END);
        ukuran = ftell(fp);
        jumlahLog = (int)(ukuran / (long)sizeof(Log));
        rewind(fp);
    }

    if (jumlahLog <= 0) {                               /* Apakah ada data log? */
        printf("Belum ada riwayat aktivitas\n");
        if (fp != NULL) fclose(fp);                     /* Tutup file log */
        return;                                         /* MENU ADMIN */
    }

    dataLog = (Log *)malloc((size_t)jumlahLog * sizeof(Log));
    if (dataLog == NULL) {
        printf("Memori tidak cukup\n");
        fclose(fp);
        return;
    }
    jumlahLog = (int)fread(dataLog, sizeof(Log), (size_t)jumlahLog, fp);   /* ambil seluruh catatan */
    fclose(fp);

    /* Urutkan catatan dari waktu terbaru ke terlama:
       balik urutan file (file bertambah dari lama ke baru), lalu insertion sort
       menurun menurut waktu (stabil: catatan dengan detik sama tetap terbaru dulu) */
    for (i = 0; i < jumlahLog / 2; i++) {
        tmpLog = dataLog[i];
        dataLog[i] = dataLog[jumlahLog - 1 - i];
        dataLog[jumlahLog - 1 - i] = tmpLog;
    }
    for (i = 1; i < jumlahLog; i++) {
        tmpLog = dataLog[i];
        j = i - 1;
        while (j >= 0 && dataLog[j].waktu < tmpLog.waktu) {
            dataLog[j + 1] = dataLog[j];
            j--;
        }
        dataLog[j + 1] = tmpLog;
    }

    printf("\n=== LOG SELURUH RIWAYAT AKTIVITAS (terbaru dulu) ===\n");
    printf("%-17s | %-12s | %s\n", "WAKTU", "PENGGUNA", "AKTIVITAS");
    for (i = 0; i < jumlahLog; i++) {                   /* Tampilkan waktu, pengguna, aktivitas */
        formatWaktu(dataLog[i].waktu, waktuLog, sizeof(waktuLog));
        printf("%-17s | %-12s | %s\n", waktuLog, dataLog[i].pengguna, dataLog[i].aktivitas);
    }
    free(dataLog);
    /* MENU ADMIN */
}

/* Flowchart hal. 18 - Penambahan Cabang Gerai */
void tambahCabang(void)
{
    char kode[12], nama[64], alamat[128];
    float tarifPerKg;
    int berhasil = 0, i, idAwal;
    Cabang cabang;
    Mesin m;
    FILE *fp;
    char pesan[100];

    printf("\n=== PENAMBAHAN CABANG GERAI ===\n");
    while (1) {
        printf("Kode cabang (0 untuk batal): ");
        bacaTeks(kode, sizeof(kode));
        if (strcmp(kode, "0") == 0) {
            printf("Penambahan cabang dibatalkan\n");
            return;
        }
        keHurufBesar(kode);
        printf("Nama cabang: ");
        bacaTeks(nama, sizeof(nama));
        printf("Alamat cabang: ");
        bacaTeks(alamat, sizeof(alamat));
        printf("Tarif per kg (Rp): ");
        tarifPerKg = bacaFloat();

        /* Apakah semua data terisi dan tarif lebih dari 0? */
        if (strlen(kode) == 0 || strlen(nama) == 0 || strlen(alamat) == 0 || tarifPerKg <= 0) {
            printf("Data belum lengkap; input ulang\n");
            continue;
        }
        /* Periksa keunikan kode cabang: Apakah kode cabang belum digunakan? */
        if (cariCabang(kode, NULL)) {
            printf("Kode cabang duplikat; input ulang\n");
            continue;
        }
        break;
    }

    memset(&cabang, 0, sizeof(Cabang));
    strcpy(cabang.kode, kode);
    strcpy(cabang.nama, nama);
    strcpy(cabang.alamat, alamat);
    cabang.tarifPerKg = tarifPerKg;

    fp = fopen(FILE_CABANG, "ab");                      /* Tambahkan record ke cabang.dat */
    if (fp != NULL && fwrite(&cabang, sizeof(Cabang), 1, fp) == 1) {
        berhasil = 1;
    }
    if (fp != NULL) fclose(fp);                         /* TUTUP FILE */

    if (berhasil) {                                     /* Data cabang berhasil disimpan? */
        /* Mesin awal agar fitur Cek Mesin / Booking / Reset Mesin dapat dipakai */
        idAwal = idBerikutnya(FILE_MESIN, sizeof(Mesin));
        fp = fopen(FILE_MESIN, "ab");
        if (fp != NULL) {
            for (i = 0; i < MESIN_AWAL_CABANG; i++) {
                memset(&m, 0, sizeof(Mesin));
                m.idMesin = idAwal + i;
                strcpy(m.kodeCabang, kode);
                m.status = STATUS_KOSONG;
                m.kunciSampai = 0;
                fwrite(&m, sizeof(Mesin), 1, fp);
            }
            fclose(fp);
        }
        sprintf(pesan, "Tambah cabang %s (tarif Rp %.0f/kg, %d mesin awal)", kode, tarifPerKg, MESIN_AWAL_CABANG);
        catatLog(usernameAktif, pesan);
        printf("Cabang berhasil ditambahkan (%d mesin awal dibuat)\n", MESIN_AWAL_CABANG);
    } else {
        printf("Gagal menyimpan cabang\n");
    }
}

/* ===================================================================
   MAIN
   =================================================================== */
int main(void)
{
    /* Flowchart hal. 1 adalah fungsi Gerbang Utama yang selesai (END) setelah satu aksi;
       main() memanggilnya berulang sampai pengguna memilih "0 Keluar". */
    while (keluarProgram == 0) {
        gerbangUtama();
    }
    return 0;
}
