# SERDA Method: Dynamic Mean-Opportunity Vogel's Approximation Method

> SERDA Method - Kelompok 5 - Riset Operasi (T)

  | Nama     | NRP      |
  |----------|----------|
  | Erica Triana Widyastuti | 5025241069 |
  | Dilbina Windi Azahra | 5025241180 |
  | Isabella Sienna Sulisthio | 5025241199 |
  | Nasyita Larasati Ertyananda | 5025241201 |
  | Rahma Sakinah | 5025241222 |

Repository ini berisi implementasi berbagai metode penyelesaian **Transportation Problem (TP)** untuk menentukan **Initial Basic Feasible Solution (IBFS)**, lengkap dengan tahap penyempurnaan optimalitas menggunakan **Stepping Stone** (`src/stepping_stone.c`) serta sistem *automated benchmarking*.

Fokus utama repository ini adalah membandingkan metode **VAM Standar (Vogel's Approximation Method)** dengan pengembangannya, yaitu **SERDA Method (Dynamic Mean-Opportunity Vogel's Approximation Method / DMO-VAM)**. Selain kedua metode tersebut, pengujian turut melibatkan **13 metode IBFS pembanding lainnya** (total **15 metode IBFS**). Seluruh metode dievaluasi menggunakan **96 testcase standar (`dataset/dataset96`)** terhadap solusi optimal eksak (`dataset/dataset96/exact_optimal.json`) yang telah diverifikasi secara independen.

---

## Daftar Isi
- [Perbandingan Algoritma VAM Standar vs SERDA Method](#perbandingan-algoritma-vam-standar-vs-serda-method)
  - [1. Langkah Algoritma VAM Standar](#1-langkah-algoritma-vam-standar)
  - [2. Langkah Algoritma SERDA Method](#2-langkah-algoritma-serda-method)
  - [3. Perbandingan Pseudocode VAM Standar dan SERDA Method](#3-perbandingan-pseudocode-vam-standar-dan-serda-method)
  - [4. Implementasi Kode Inti `(src/SERDA.c)`](#4-implementasi-kode-inti-srcserdac)
  - [5. Tracing Eksekusi Program Step-by-Step](#5-tracing-eksekusi-program-step-by-step)
    - [5.1 Tracing Kasus Standar: `N01.txt`](#51-tracing-kasus-standar-n01txt)
    - [5.2 Tracing Kasus Perangkap Biaya VAM: `N35.txt`](#52-tracing-kasus-perangkap-biaya-vam-n35txt)
    - [5.3 Tracing Kasus Penalti Kolom Dini: `N14.txt`](#53-tracing-kasus-penalti-kolom-dini-n14txt)
- [Panduan Teknis Penggunaan Repositori](#panduan-teknis-penggunaan-repositori)
  - [6. Ringkasan 15 Metode yang Dibandingkan](#6-ringkasan-15-metode-yang-dibandingkan)
  - [7. Struktur Direktori](#7-struktur-direktori)
  - [8. Prasyarat Sistem & Kompilasi (`make all`, `make clean`)](#8-prasyarat-sistem--kompilasi)
  - [9. Menjalankan Automated Benchmark](#9-menjalankan-automated-benchmark)
  - [10. Menjalankan Program Secara Mandiri](#10-menjalankan-program-secara-mandiri)
  - [11. Format Input & Output](#11-format-input--output)
  - [12. Formula dan Metrik Evaluasi](#12-formula-dan-metrik-evaluasi)
- [Hasil Pengujian & Analisis Komparasi](#hasil-pengujian--analisis-komparasi)
  - [13. Ringkasan Hasil Benchmark (96 Testcase)](#13-ringkasan-hasil-benchmark-96-testcase)
  - [14. Tabel Perbandingan Hasil Lengkap: VAM vs SERDA vs Optimal (96 TC)](#14-tabel-perbandingan-hasil-lengkap-vam-vs-serda-vs-optimal-96-tc)
  - [15. Kesimpulan Komparasi VAM vs SERDA](#15-kesimpulan-komparasi-vam-vs-serda)
---

# Perbandingan Algoritma VAM Standar vs SERDA Method

## 1. Langkah Algoritma VAM Standar

Algoritma *Vogel's Approximation Method* (VAM) klasik bekerja berdasarkan prinsip penalti (*opportunity cost*) yang dihitung dari selisih dua elemen biaya terkecil pada setiap baris dan kolom:

1. **Inisialisasi & Penyeimbangan Masalah (Balancing)**:
   - Hitung total suplai $\sum S_i$ dan total permintaan $\sum D_j$.
   - Jika $\sum S_i > \sum D_j$, tambahkan kolom *dummy* dengan biaya 0 dan permintaan sebesar $\sum S_i - \sum D_j$.
   - Jika $\sum D_j > \sum S_i$, tambahkan baris *dummy* dengan biaya 0 dan suplai sebesar $\sum D_j - \sum S_i$.
2. **Hitung Penalti Tiap Baris dan Kolom Aktif**:
   - Untuk setiap baris aktif $i$, cari biaya terendah pertama ($c^{(1)}_i$) dan kedua ($c^{(2)}_i$):
     $$\text{Penalti Baris } P_i = c^{(2)}_i - c^{(1)}_i$$
   - Untuk setiap kolom aktif $j$, cari biaya terendah pertama ($c^{(1)}_j$) dan kedua ($c^{(2)}_j$):
     $$\text{Penalti Kolom } Q_j = c^{(2)}_j - c^{(1)}_j$$
3. **Pilih Garis dengan Penalti Terbesar**:
   - Tentukan baris atau kolom dengan nilai penalti maksimum: $\max(P_i, Q_j)$.
   - Aturan *tie-breaking*: Jika terdapat penalti bernilai sama, implementasi standar memilih kandidat baris/kolom pertama yang ditemukan.
4. **Pilih Sel Biaya Minimum pada Garis Terpilih**:
   - Pada baris/kolom terpilih tersebut, pilih sel $(i, j)$ dengan biaya transportasi asli terkecil:
     $$\min C_{ij}$$
5. **Alokasikan Kuantitas Transportasi**:
   - Hitung nilai alokasi:
     $$q = \min(S_i, D_j)$$
   - Kurangi suplai dan permintaan: $S_i \leftarrow S_i - q$, $D_j \leftarrow D_j - q$.
   - Jika $S_i = 0$, baris $i$ dieliminasi dari iterasi berikutnya.
   - Jika $D_j = 0$, kolom $j$ dieliminasi dari iterasi berikutnya.
6. **Iterasi**:
   - Ulangi langkah 2 sampai 5 hingga seluruh kapasitas suplai dan permintaan habis teralokasi.

### Flowchart Algoritma VAM Standar
Berikut adalah diagram alir eksekusi VAM standar:

![Flowchart Algoritma VAM Standar](img/flowchart-vam.png)

---

## 2. Langkah Algoritma SERDA Method

*Dynamic Mean-Opportunity Vogel's Approximation Method* (SERDA) memodifikasi perhitungan penalti dan seleksi sel menggunakan deviasi terhadap rata-rata baris dan kolom aktif (*Dynamic Mean Opportunity*) serta menerapkan hierarki *tie-breaking* deterministik:

1. **Inisialisasi & Penyeimbangan Masalah**:
   - Periksa total suplai dan permintaan. Tambahkan baris/kolom *dummy* berbiaya 0 bila masalah tidak seimbang.
2. **Hitung Rata-rata Biaya Baris & Kolom Aktif Tiap Iterasi**:
   - Rata-rata baris aktif ($i \in N'$):
     $$AVG_i = \frac{1}{|M'|} \sum_{j \in M'} C_{ij}$$
   - Rata-rata kolom aktif ($j \in M'$):
     $$AVG_j = \frac{1}{|N'|} \sum_{i \in N'} C_{ij}$$
     *(di mana $N'$ dan $M'$ adalah himpunan baris dan kolom yang masih memiliki sisa alokasi).*
3. **Transformasi Matriks Biaya Relatif ($CR_{ij}$)**:
   - Hitung nilai penyesuaian biaya relatif untuk setiap sel aktif $(i, j)$:
     $$CR_{ij} = C_{ij} - AVG_i - AVG_j$$
4. **Hitung Penalti Baris & Kolom berbasis $CR$**:
   - Cari dua nilai $CR$ terkecil pada setiap baris aktif dan kolom aktif.
   - Penalti baris: $P_i = CR^{(2)}_i - CR^{(1)}_i$.
   - Penalti kolom: $Q_j = CR^{(2)}_j - CR^{(1)}_j$.
5. **Seleksi Garis Terpilih (Tie-Breaking 4 Tingkat)**:
   - Evaluasi seluruh baris dan kolom aktif menggunakan kriteria terurut berikut:
     1. Prioritas 1: **Penalti Terbesar** ($\max \text{Penalty}$).
     2. Prioritas 2 (*Tie*): **Nilai Min $CR$ Terkecil** ($\min CR$, ascending).
     3. Prioritas 3 (*Tie*): **Baris diprioritaskan dibanding Kolom** (`is_row == 1` mendahului `is_row == 0`).
     4. Prioritas 4 (*Tie*): **Indeks terkecil** (ascending index).
6. **Seleksi Sel pada Garis Terpilih (Tie-Breaking 3 Tingkat)**:
   - Pada baris atau kolom yang terpilih, tentukan sel $(i, j)$ berdasarkan kriteria:
     1. Prioritas 1: **Nilai $CR_{ij}$ terkecil**.
     2. Prioritas 2 (*Tie*): **Biaya Transportasi Asli $C_{ij}$ terkecil**.
     3. Prioritas 3 (*Tie*): **Indeks terkecil**.
7. **Alokasi & Pembaruan Sisa Kapasitas**:
   - Alokasikan $q = \min(S_i, D_j)$ pada sel terpilih.
   - Perbarui sisa stok $S_i \leftarrow S_i - q$ dan sisa permintaan $D_j \leftarrow D_j - q$.
   - Eliminasi baris jika $S_i = 0$ dan eliminasi kolom jika $D_j = 0$.
   - Ulangi langkah 2–7 hingga seluruh permintaan terpenuhi.

### Flowchart Algoritma SERDA Method
Berikut adalah diagram alir eksekusi SERDA Method (DMO-VAM):

![Flowchart Algoritma SERDA Method](img/flowchart-serda.png)

---

## 3. Perbandingan Pseudocode VAM Standar dan SERDA Method

Tabel berikut merangkum perbedaan prinsip komputasi antara VAM standar dan SERDA Method:

| Aspek Algoritma | VAM Standar | SERDA Method (DMO-VAM) |
| :--- | :--- | :--- |
| **Metrik Biaya Penalti** | Biaya Transportasi Asli ($c_{(2)} - c_{(1)}$) | Biaya Relatif Dinamis ($CR^{(2)} - CR^{(1)}$) |
| **Perhitungan Deviasi Rata-rata** | Tidak ada | $AVG_i$ (baris aktif) dan $AVG_j$ (kolom aktif) dihitung tiap iterasi |
| **Matriks Biaya yang Digunakan** | Matriks biaya asli $C_{ij}$ | Matriks peluang biaya relatif $CR_{ij} = C_{ij} - AVG_i - AVG_j$ |
| **Aturan Tie-Breaking Garis** | Arbitrary / Garis pertama ditemukan | 4 Tingkat: Penalti $\to$ Min $CR$ $\to$ Baris $\to$ Indeks terkecil |
| **Aturan Tie-Breaking Sel** | Minimum biaya asli $C_{ij}$ | 3 Tingkat: Min $CR$ $\to$ Min biaya asli $C_{ij}$ $\to$ Indeks terkecil |

### 3.1 Pseudocode VAM Standar
```text
function solve_VAM(C, supply, demand):
  balance_problem(C, supply, demand)
  
  while supply_left > 0:
    // 1. Hitung Penalti Biaya Asli
    for each active row i:
      P[i] = second_min(C[i]) - min(C[i])
    for each active col j:
      Q[j] = second_min(C[:][j]) - min(C[:][j])
    
    // 2. Pilih Penalti Terbesar
    line = max(P, Q)
    
    // 3. Pilih Sel Biaya Minimum
    if line is row:
      j = argmin_{j in active_cols}(C[line][j])
      sel = (line, j)
    else:
      i = argmin_{i in active_rows}(C[i][line])
      sel = (i, line)
    
    // 4. Alokasikan Unit
    q = min(supply[sel.i], demand[sel.j])
    alloc[sel.i][sel.j] += q
    supply[sel.i] -= q
    demand[sel.j] -= q
    eliminate_zero_lines()

  return alloc, total_cost
```

### 3.2 Pseudocode SERDA Method (DMO-VAM)
```text
function solve_SERDA(C, supply, demand):
  balance_problem(C, supply, demand)
  
  while supply_left > 0:
    // 1. Hitung Rata-rata Baris & Kolom Aktif
    for each active row i:
      row_mean[i] = mean(C[i][active_cols])
    for each active col j:
      col_mean[j] = mean(C[active_rows][j])
      
    // 2. Transformasi CR & Penalti CR
    for each active row i:
      CR[i][*] = C[i][*] - row_mean[i] - col_mean[*]
      P[i] = second_min(CR[i]) - min(CR[i])
      min_cr_row[i] = min(CR[i])
    for each active col j:
      CR[*][j] = C[*][j] - row_mean[*] - col_mean[j]
      Q[j] = second_min(CR[:][j]) - min(CR[:][j])
      min_cr_col[j] = min(CR[:][j])
      
    // 3. Seleksi Garis Terbaik (Tie-break 4 Tingkat)
    line = select_best_line(
             P, Q, min_cr, priority:
             1. Max Penalty
             2. Min CR terkecil
             3. Baris sebelum kolom
             4. Indeks terkecil
           )
           
    // 4. Seleksi Sel Terbaik (Tie-break 3 Tingkat)
    sel = select_best_cell(
            line, priority:
            1. Min CR
            2. Min Original Cost C[i][j]
            3. Indeks terkecil
          )
          
    // 5. Alokasikan Unit
    q = min(supply[sel.i], demand[sel.j])
    alloc[sel.i][sel.j] += q
    supply[sel.i] -= q
    demand[sel.j] -= q
    eliminate_zero_lines()

  return alloc, total_cost
```

---

## 4. Implementasi Kode Inti `(src/SERDA.c)`

Logika algoritma SERDA diimplementasikan dalam berkas [`src/SERDA.c`](src/SERDA.c). Berikut adalah komponen fungsi utamanya:

### A. Struktur Data Kandidat Garis & Comparator Tie-Breaking
```c
typedef struct {
    int is_row;     /* 1 jika baris, 0 jika kolom */
    int idx;        /* indeks baris atau kolom */
    double penalty; /* selisih elemen CR terkecil kedua - terkecil pertama */
    double min_cr;  /* nilai CR terkecil pada garis */
} LineCandidate;

/* Comparator pembanding garis kandidat pada SERDA:
 * 1. Penalti terbesar (descending)
 * 2. Min CR terkecil (ascending)
 * 3. Baris sebelum kolom (is_row = 1 sebelum 0)
 * 4. Indeks terkecil (ascending)
 */
static int cmp_line_candidates(const void *a, const void *b) {
    const LineCandidate *la = (const LineCandidate *)a;
    const LineCandidate *lb = (const LineCandidate *)b;

    if (fabs(la->penalty - lb->penalty) > EPSILON) {
        return (la->penalty > lb->penalty) ? -1 : 1;
    }
    if (fabs(la->min_cr - lb->min_cr) > EPSILON) {
        return (la->min_cr < lb->min_cr) ? -1 : 1;
    }
    if (la->is_row != lb->is_row) {
        return la->is_row ? -1 : 1;
    }
    return (la->idx < lb->idx) ? -1 : (la->idx > lb->idx ? 1 : 0);
}
```

### B. Perhitungan Rata-rata Aktif dan Nilai $CR_{ij}$
```c
/* 1. Menghitung rata-rata baris dan kolom aktif */
for (int ri = 0; ri < n_active_r; ri++) {
    int i = active_r[ri];
    double sum = 0.0;
    for (int cj = 0; cj < n_active_c; cj++) {
        sum += prob->cost[i][active_c[cj]];
    }
    row_mean[i] = sum / (double)n_active_c;
}

for (int cj = 0; cj < n_active_c; cj++) {
    int j = active_c[cj];
    double sum = 0.0;
    for (int ri = 0; ri < n_active_r; ri++) {
        sum += prob->cost[active_r[ri]][j];
    }
    col_mean[j] = sum / (double)n_active_r;
}

/* 2. Menghitung matriks CR dan menentukan penalti baris */
for (int ri = 0; ri < n_active_r; ri++) {
    int i = active_r[ri];
    for (int cj = 0; cj < n_active_c; cj++) {
        int j = active_c[cj];
        cr_vals[cj] = prob->cost[i][j] - row_mean[i] - col_mean[j];
    }
    qsort(cr_vals, n_active_c, sizeof(double), cmp_double);
    lines[n_lines].is_row = 1;
    lines[n_lines].idx = i;
    lines[n_lines].penalty = (n_active_c >= 2) ? (cr_vals[1] - cr_vals[0]) : 0.0;
    lines[n_lines].min_cr = cr_vals[0];
    n_lines++;
}
```

### C. Pemilihan Sel pada Garis Terpilih
```c
/* Memilih sel pada baris terpilih berdasarkan Min CR -> Min Cost Asli -> Min Indeks */
if (chosen_line.is_row) {
    sel_i = chosen_line.idx;
    double best_cr = DBL_MAX;
    double best_cost = DBL_MAX;
    for (int cj = 0; cj < n_active_c; cj++) {
        int j = active_c[cj];
        double cr = prob->cost[sel_i][j] - row_mean[sel_i] - col_mean[j];
        double c = prob->cost[sel_i][j];
        int is_better = 0;
        if (cr < best_cr - EPSILON) {
            is_better = 1;
        } else if (fabs(cr - best_cr) <= EPSILON) {
            if (c < best_cost - EPSILON) {
                is_better = 1;
            } else if (fabs(c - best_cost) <= EPSILON) {
                if (sel_j == -1 || j < sel_j) is_better = 1;
            }
        }
        if (is_better) {
            best_cr = cr;
            best_cost = c;
            sel_j = j;
        }
    }
}
```

---

## 5. Tracing Eksekusi Program Step-by-Step

Bagian ini menyajikan perbandingan eksekusi langkah demi langkah pada tiga kasus uji, memperlihatkan mekanisme alokasi SERDA dan perbandingannya terhadap VAM standar.

### 5.1 Tracing Kasus Standar: `N01.txt`
- **Dimensi**: $3 \text{ sumber} \times 3 \text{ tujuan}$
- **Biaya Optimal Eksak**: **5600**
- **Hasil**: VAM = 5600, SERDA = 5600 (Keduanya mencapai solusi optimal).

```text
Iterasi 1:
  Garis terpilih: Kolom 3 (Penalti = 80.0000, Min CR = -148.0000)
  Sel terpilih  : [3, 3] dengan Biaya Asli: 60.00
  Alokasi       : 30.00 unit
  Sisa Supply 3: 15.00, Sisa Demand 3: 0.00 (Kolom 3 Selesai)

Iterasi 2:
  Garis terpilih: Baris 3 (Penalti = 85.3333, Min CR = -122.6667)
  Sel terpilih  : [3, 2] dengan Biaya Asli: 80.00
  Alokasi       : 15.00 unit
  Sisa Supply 3: 0.00, Sisa Demand 2: 20.00 (Baris 3 Selesai)

Iterasi 3:
  Garis terpilih: Baris 1 (Penalti = 0.0000, Min CR = -50.0000)
  Sel terpilih  : [1, 1] dengan Biaya Asli: 32.00
  Alokasi       : 20.00 unit
  Sisa Supply 1: 0.00, Sisa Demand 1: 10.00 (Baris 1 Selesai)

Iterasi 4:
  Garis terpilih: Baris 2 (Penalti = 0.0000, Min CR = -64.0000)
  Sel terpilih  : [2, 1] dengan Biaya Asli: 60.00
  Alokasi       : 10.00 unit
  Sisa Supply 2: 20.00, Sisa Demand 1: 0.00 (Kolom 1 Selesai)

Iterasi 5:
  Garis terpilih: Baris 2 (Penalti = 0.0000, Min CR = -68.0000)
  Sel terpilih  : [2, 2] dengan Biaya Asli: 68.00
  Alokasi       : 20.00 unit
  Sisa Supply 2: 0.00, Sisa Demand 2: 0.00 (Semua Terpenuhi)

Total Transportation Cost SERDA = 5600.00 (Optimal)
```

---

### 5.2 Tracing Kasus Perangkap Biaya VAM: `N35.txt`
Kasus ini menunjukkan situasi di mana VAM standar menghasilkan solusi suboptimal akibat alokasi pada sel berbiaya mahal di iterasi akhir.

**Tabel Matriks Biaya dan Kapasitas ($C_{ij}$):**

| Sumber \ Tujuan | D1 | D2 | D3 | D4 | Suplai ($S_i$) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **S1** | 1 | 6 | 5 | 9 | **20** |
| **S2** | 3 | 2 | 4 | 15 | **25** |
| **S3** | 8 | 9 | 3 | 10 | **15** |
| **Permintaan ($D_j$)** | **15** | **15** | **10** | **20** | **60** |

- **Solusi Optimal Eksak**: **280**

#### Eksekusi SERDA Method (Hasil: 280 — Optimal):
```text
Iterasi 1: Garis Kolom 2 terpilih | Alokasi sel [2, 2] = 15 unit (Biaya = 2) | Demand 2 habis
Iterasi 2: Garis Baris 2 terpilih | Alokasi sel [2, 1] = 10 unit (Biaya = 3) | Supply 2 habis
Iterasi 3: Garis Kolom 1 terpilih | Alokasi sel [1, 1] = 5 unit  (Biaya = 1) | Demand 1 habis
Iterasi 4: Garis Baris 1 terpilih | Alokasi sel [1, 4] = 15 unit (Biaya = 9) | Supply 1 habis
Iterasi 5: Garis Baris 3 terpilih | Alokasi sel [3, 3] = 10 unit (Biaya = 3) | Demand 3 habis
Iterasi 6: Garis Baris 3 terpilih | Alokasi sel [3, 4] = 5 unit  (Biaya = 10)| Selesai
```

**Matriks Alokasi SERDA (Total Biaya = 280):**

| Sumber \ Tujuan | D1 | D2 | D3 | D4 |
| :---: | :---: | :---: | :---: | :---: |
| **S1** | 5 | 0 | 0 | 15 |
| **S2** | 10 | 15 | 0 | 0 |
| **S3** | 0 | 0 | 10 | 5 |

#### Perbandingan dengan VAM Standar (Hasil: 320 — Suboptimal +14.29%):
Pada VAM standar, iterasi ke-2 menghabiskan seluruh sisa permintaan Kolom 1 pada sel $[1, 1]$ (15 unit). Akibatnya, pada iterasi ke-4, sisa suplai Baris 2 (10 unit) **terpaksa dialokasikan ke sel $[2, 4]$ dengan biaya 15**.

**Matriks Alokasi VAM Standar (Total Biaya = 320):**

| Sumber \ Tujuan | D1 | D2 | D3 | D4 |
| :---: | :---: | :---: | :---: | :---: |
| **S1** | 15 | 0 | 0 | 5 |
| **S2** | 0 | 15 | 0 | **10** |
| **S3** | 0 | 0 | 10 | 5 |

- **Penyebab**: Nilai $CR_{ij}$ pada SERDA memperhitungkan bahwa sel $[2, 4]$ memiliki deviasi biaya yang tinggi terhadap rata-rata baris dan kolomnya ($AVG_i$ dan $AVG_j$), sehingga SERDA terlebih dahulu mengalokasikan Baris 2 ke sel $[2, 1]$ yang berbiaya 3.

---

### 5.3 Tracing Kasus Penalti Kolom Dini: `N14.txt`
Kasus ini menunjukkan efektivitas penalti relatif SERDA dalam mengamankan alokasi kolom sebelum kapasitas suplai terpakai habis pada baris lain.

**Tabel Matriks Biaya dan Kapasitas ($C_{ij}$):**

| Sumber \ Tujuan | D1 | D2 | D3 | D4 | Suplai ($S_i$) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **S1** | 4 | 6 | 8 | 8 | **40** |
| **S2** | 6 | 8 | 6 | 7 | **60** |
| **S3** | 5 | 7 | 6 | 8 | **50** |
| **Permintaan ($D_j$)** | **20** | **30** | **50** | **50** | **150** |

- **Solusi Optimal Eksak**: **920**

#### Eksekusi SERDA Method (Hasil: 920 — Optimal):
```text
Iterasi 1: Garis Kolom 4 terpilih | Alokasi sel [2, 4] = 50 unit (Biaya = 7) | Demand 4 habis
Iterasi 2: Garis Baris 2 terpilih | Alokasi sel [2, 3] = 10 unit (Biaya = 6) | Supply 2 habis
Iterasi 3: Garis Kolom 3 terpilih | Alokasi sel [3, 3] = 40 unit (Biaya = 6) | Demand 3 habis
Iterasi 4: Garis Baris 1 terpilih | Alokasi sel [1, 1] = 20 unit (Biaya = 4) | Demand 1 habis
Iterasi 5: Garis Baris 1 terpilih | Alokasi sel [1, 2] = 20 unit (Biaya = 6) | Supply 1 habis
Iterasi 6: Garis Baris 3 terpilih | Alokasi sel [3, 2] = 10 unit (Biaya = 7) | Selesai
```

**Matriks Alokasi SERDA (Total Biaya = 920):**

| Sumber \ Tujuan | D1 | D2 | D3 | D4 |
| :---: | :---: | :---: | :---: | :---: |
| **S1** | 20 | 20 | 0 | 0 |
| **S2** | 0 | 0 | 10 | 50 |
| **S3** | 0 | 10 | 40 | 0 |

#### Perbandingan dengan VAM Standar (Hasil: 960 — Suboptimal +4.35%):
Pada VAM standar, algoritma mengalokasikan suplai Baris 2 sebanyak 50 unit langsung ke Kolom 3 di sel $[2, 3]$ (biaya 6). Hal ini menyebabkan Kolom 4 kekurangan suplai dari Baris 2, sehingga 40 unit pada Kolom 4 **terdorong ke sel $[3, 4]$ dengan biaya 8**.

**Matriks Alokasi VAM Standar (Total Biaya = 960):**

| Sumber \ Tujuan | D1 | D2 | D3 | D4 |
| :---: | :---: | :---: | :---: | :---: |
| **S1** | 20 | 20 | 0 | 0 |
| **S2** | 0 | 0 | 50 | 10 |
| **S3** | 0 | 10 | 0 | **40** |

- **Penyebab**: SERDA pada iterasi pertama mendeteksi disparitas penalti kolom yang lebih kritis pada Kolom 4 melalui perhitungan $CR$, sehingga langsung mengamankan alokasi 50 unit pada sel $[2, 4]$ dengan biaya 7.

---
# Panduan Teknis Penggunaan Repositori

## 6. Ringkasan 15 Metode yang Dibandingkan

Repositori ini mengintegrasikan 15 algoritma pembentuk IBFS:

1. **SERDA (`src/SERDA.c`)**: *Dynamic Mean-Opportunity Vogel's Approximation Method*. Menggunakan matriks deviasi rata-rata dinamis $CR_{ij} = C_{ij} - AVG_i - AVG_j$ dengan *tie-breaking* deterministik 4 tingkat.
2. **SAM (`src/SAM.c`)**: *Supply Average Method*. Pendekatan dua tahap dengan pembobotan suplai $\times$ rata-rata baris pada alokasi awal kolom, dilanjutkan redistribusi sel donatur pada baris surplus (*Excess Rows*).
3. **CSM (`src/CSM.cpp`)**: *Cost-Supply Method v2*. Metode alokasi substitusi sel donatur berbiaya kedua terkecil (SLC) dengan pembobotan $CS = \text{Total Cost Baris} \times \text{Suplai Baris}$.
4. **RBSM (`src/RBSM.cpp`)**: *Row-Based Substitution Method*. Pendekatan substitusi baris berdasarkan perbandingan penalti dan rasio kapasitas suplai donatur terhadap penerima.
5. **IHW (`src/IHW.c`)**: *Inverse Harmonic Weight Method* (RCWMCAM-TOCM). Menggunakan *Inverse Contra-Harmonic Mean* (ICHM) sebagai bobot penalti seleksi sel.
6. **VAM (`src/VAM.c`)**: *Vogel's Approximation Method* standar dengan penalti selisih dua biaya terendah ($c_{(2)} - c_{(1)}$).
7. **THP (`src/THP.c`)**: *Two Highest Penalties Method*. Menggunakan rentang $(\max - \min)$ dan mengevaluasi kandidat dari dua level penalti tertinggi berdasarkan nilai $CA = \text{cost} \times \text{alokasi}$.
8. **FVAM (`src/FVAM.c`)**: *Fractional Vogel's Approximation Method*. Menggunakan rasio pembagian biaya $m(2)/m(1)$ dengan penanganan khusus pada biaya nol.
9. **BCE (`src/baru/BCE.c`)**: *Balanced Cost Elimination Method*.
10. **JHM (`src/baru/JHM.c`)**: *Juman & Hoque Method*.
11. **LCM (`src/baru/LCM.cpp`)**: *Least Cost Method*.
12. **NWCM (`src/baru/NWCM.cpp`)**: *North-West Corner Method*.
13. **RCWMCAM (`src/baru/RCWMCAM.c`)**: *Row-Column Weighted Min-Cost Allocation Method*.
14. **SSM (`src/baru/SSM.c`)**: *Supply Satisfaction Method*.
15. **TOCM-TDM1 (`src/baru/TOCM-TDM1.c`)**: *Total Opportunity Cost Matrix – TDM1*.

Selain ke-15 metode IBFS di atas, repositori ini juga menyediakan implementasi **Stepping Stone (`src/stepping_stone.c`)** untuk menguji jumlah iterasi penyempurnaan pasca-IBFS yang dibutuhkan **SERDA** agar mencapai solusi optimal LP eksak di seluruh kasus uji.

---

## 7. Struktur Direktori

```text
.
├── dataset/
│   ├── dataset96/                  # Dataset uji utama (96 file .txt + exact_optimal.json)
│   └── dataset69/                  # Arsip dataset sebelumnya (69 file .txt + exact_optimal.json)
├── Docs/                           # Naskah LaTeX paper, tabel, dan grafik hasil TC96
├── img/                            # Aset gambar dokumentasi
│   ├── flowchart-serda.png         # Diagram alir logika algoritma SERDA
│   └── flowchart-vam.png           # Diagram alir logika algoritma VAM
├── src/                            # Berkas kode sumber algoritma & runner
│   ├── SERDA.c                     # Implementasi C metode SERDA (DMO-VAM)
│   ├── FVAM.c                      # Implementasi C metode FVAM
│   ├── THP.c                       # Implementasi C metode THP
│   ├── VAM.c                       # Implementasi C metode VAM standar
│   ├── SAM.c                       # Implementasi C metode SAM
│   ├── RBSM.cpp                    # Implementasi C++ metode RBSM
│   ├── CSM.cpp                     # Implementasi C++ metode CSM
│   ├── IHW.c                       # Implementasi C metode IHW
│   ├── stepping_stone.c            # Penyempurnaan optimalitas Stepping Stone untuk SERDA
│   ├── benchmark.cpp               # Program runner automated benchmarking (15 metode)
│   └── baru/                       # 7 metode pembanding tambahan
│       ├── BCE.c                   # Implementasi C metode BCE
│       ├── JHM.c                   # Implementasi C metode JHM
│       ├── LCM.cpp                 # Implementasi C++ metode LCM
│       ├── NWCM.cpp                # Implementasi C++ metode NWCM
│       ├── RCWMCAM.c               # Implementasi C metode RCWMCAM
│       ├── SSM.c                   # Implementasi C metode SSM
│       └── TOCM-TDM1.c             # Implementasi C metode TOCM-TDM1
├── results/
│   ├── dataset96/                  # Luaran benchmark utama (96 TC, 15 metode)
│   │   ├── benchmark_summary.csv   # Ringkasan statistik performa 15 metode
│   │   ├── benchmark_details.csv   # Rincian biaya dan gap per testcase (96 TC)
│   │   └── benchmark_report.txt    # Laporan komparasi tekstual lengkap
│   └── dataset69/                  # Arsip luaran benchmark 69 TC
├── Makefile                        # Otomasi kompilasi, benchmark, dan pembersihan berkas
├── .gitattributes                  # Konfigurasi atribut dan normalisasi Git
├── .gitignore                      # Daftar pengecualian berkas biner dan sementara
└── README.md                       # Dokumentasi teknis proyek
```

---

## 8. Prasyarat Sistem & Kompilasi

### Prasyarat
- Kompiler C/C++: **GCC** dan **G++** (MinGW-w64 pada Windows atau GCC bawaan Linux).
- Alat otomasi build: **GNU Make**.

### Kompilasi Seluruh Program (`make all`)
```bash
make all
```
Perintah ini mengompilasi ke-15 program metode IBFS, `stepping_stone.exe`, dan `benchmark.exe`.

### Membersihkan Hasil Kompilasi (`make clean`)
```bash
make clean
```
Perintah `make clean` mendeteksi sistem operasi secara otomatis (menggunakan `del` pada Windows atau `rm` pada Linux/macOS) untuk menghapus berkas `.exe` dan `.o` sementara.

---

## 9. Menjalankan Automated Benchmark

Untuk menjalankan pengujian otomatis terhadap **96 testcase (`dataset/dataset96`)** untuk ke-15 metode sekaligus ($96 \times 15 = 1.440$ eksekusi):

```bash
make benchmark96
```
Atau jalankan binernya secara langsung dengan menunjuk folder dataset dan folder luaran:
```bash
./benchmark.exe dataset/dataset96 results/dataset96
```
Jika ingin menjalankan benchmark pada kedua kumpulan dataset (`dataset69` dan `dataset96`) sekaligus:
```bash
make benchmark
```

Hasil pengujian utama (`dataset96`) tersimpan pada direktori `results/dataset96/`:
- `results/dataset96/benchmark_summary.csv`: Ringkasan metrik akurasi, gap deviasi, dan rata-rata waktu untuk 15 metode.
- `results/dataset96/benchmark_details.csv`: Rincian biaya, gap, dan status optimal per kasus uji.
- `results/dataset96/benchmark_report.txt`: Laporan perbandingan lengkap terformat.

---

## 10. Menjalankan Program Secara Mandiri

### Mode Human-Readable (Trace Iterasi)
```bash
./SERDA.exe     dataset/dataset96/N01.txt
./VAM.exe       dataset/dataset96/N01.txt
./SAM.exe       dataset/dataset96/N01.txt
./CSM.exe       dataset/dataset96/N01.txt
./RBSM.exe      dataset/dataset96/N01.txt
./IHW.exe       dataset/dataset96/N01.txt
./THP.exe       dataset/dataset96/N01.txt
./FVAM.exe      dataset/dataset96/N01.txt
./BCE.exe       dataset/dataset96/N01.txt
./JHM.exe       dataset/dataset96/N01.txt
./LCM.exe       dataset/dataset96/N01.txt
./NWCM.exe      dataset/dataset96/N01.txt
./RCWMCAM.exe   dataset/dataset96/N01.txt
./SSM.exe       dataset/dataset96/N01.txt
./TOCM-TDM1.exe dataset/dataset96/N01.txt
```

Untuk melihat langkah penyempurnaan **Stepping Stone** dari hasil IBFS SERDA (misalnya pada kasus suboptimal `N07.txt`):
```bash
./stepping_stone.exe dataset/dataset96/N07.txt
```

### Mode Machine-Readable (`--benchmark`)
```bash
./SERDA.exe dataset/dataset96/N01.txt --benchmark
```
*Format Output:*
```text
METHOD:SERDA,STATUS:SUCCESS,COST:5600.00,FEASIBLE:1,TIME_MS:0.0000,ITER:5
```

Untuk mode `--benchmark` pada `stepping_stone.exe`:
```bash
./stepping_stone.exe dataset/dataset96/N07.txt --benchmark
```
*Format Output:*
```text
METHOD:SERDA_SS,STATUS:SUCCESS,IBFS_COST:1165.00,OPT_COST:1160.00,FEASIBLE:1,SS_ITER:1,SS_IMPROVE_ITER:1,TIME_MS:0.0000
```

---

## 11. Format Input & Output

### Format Berkas Testcase (`.txt`)
```text
m n

cost[0][0] cost[0][1] ... cost[0][n-1]
cost[1][0] cost[1][1] ... cost[1][n-1]
...
cost[m-1][0] ... cost[m-1][n-1]

supply[0] supply[1] ... supply[m-1]
demand[0] demand[1] ... demand[n-1]
```

### Penanganan Kasus Tidak Seimbang (Unbalanced)
Fungsi balancing otomatis diterapkan pada setiap program:
- Jika $\sum \text{Suplai} > \sum \text{Permintaan}$: Ditambahkan 1 kolom *dummy* berbiaya 0 dengan permintaan sebesar selisihnya.
- Jika $\sum \text{Permintaan} > \sum \text{Suplai}$: Ditambahkan 1 baris *dummy* berbiaya 0 dengan suplai sebesar selisihnya.

---

## 12. Formula dan Metrik Evaluasi

1. **Akurasi Solusi Optimal (%)**:
   $$\text{Accuracy (\%)} = \left( \frac{\text{Jumlah Testcase Optimal}}{\text{Total Testcase}} \right) \times 100\%$$
   Kriteria optimal terpenuhi jika selisih nilai terhadap solusi optimal eksak $\le 10^{-4}$:
   $$|Z_{\text{method}} - Z_{\text{optimal}}| \le 10^{-4}$$

2. **Optimality Gap (%)**:
   $$\text{Gap (\%)} = \left( \frac{Z_{\text{method}} - Z_{\text{optimal}}}{Z_{\text{optimal}}} \right) \times 100\%$$

3. **Statistik Gap**:
   - **Mean Gap**: Rata-rata persentase deviasi biaya.
   - **Median Gap**: Nilai median dari sebaran gap.
   - **Max Gap**: Deviasi biaya terbesar yang ditemukan pada pengujian.
   - **Std Dev Gap**: Standar deviasi yang menunjukkan konsistensi metode.

---
# Hasil Pengujian & Analisis Komparasi

## 13. Ringkasan Hasil Benchmark (96 Testcase)

Tabel berikut menyajikan rekapitulasi performa seluruh **15 metode** yang diuji terhadap **96 testcase standar (`dataset/dataset96`)**:

| Peringkat | Metode | Optimal Hits | Akurasi (%) | Mean Gap (%) | Median Gap (%) | Max Gap (%) | Std Dev (%) | Avg Time (ms) |
|:---:|:---|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| 1 | **SERDA** | **87 / 96** | **90.62%** | **0.15%** | **0.00%** | **4.62%** | **0.65%** | **0.0521 ms** |
| 2 | **CSM** | 67 / 96 | 69.79% | 2.17% | 0.00% | 45.71% | 6.82% | 0.2604 ms |
| 3 | **SAM** | 66 / 96 | 68.75% | 1.61% | 0.00% | 27.50% | 4.25% | 0.1875 ms |
| 4 | **RBSM** | 65 / 96 | 67.71% | 2.30% | 0.00% | 45.71% | 6.92% | 0.2188 ms |
| 5 | **SSM** | 64 / 96 | 66.67% | 1.43% | 0.00% | 20.00% | 3.13% | 0.8854 ms |
| 6 | **TOCM-TDM1** | 62 / 96 | 64.58% | 1.70% | 0.00% | 20.31% | 3.81% | 0.4583 ms |
| 7 | **BCE** | 62 / 96 | 64.58% | 2.23% | 0.00% | 36.84% | 5.08% | 0.7604 ms |
| 8 | **JHM** | 52 / 96 | 54.17% | 5.39% | 0.00% | 167.94% | 18.62% | 0.4271 ms |
| 9 | **VAM** | 49 / 96 | 51.04% | 4.66% | 0.00% | 98.25% | 11.40% | 0.4792 ms |
| 10 | **FVAM** | 44 / 96 | 45.83% | 6.64% | 0.24% | 167.94% | 19.59% | 0.0729 ms |
| 11 | **IHW** | 43 / 96 | 44.79% | 6.75% | 0.82% | 66.99% | 12.16% | 0.7188 ms |
| 12 | **THP** | 42 / 96 | 43.75% | 5.56% | 1.70% | 81.67% | 12.19% | 0.0417 ms |
| 13 | **RCWMCAM** | 40 / 96 | 41.67% | 4.39% | 0.98% | 36.84% | 7.00% | 0.2708 ms |
| 14 | **LCM** | 29 / 96 | 30.21% | 7.57% | 2.25% | 75.47% | 12.45% | 0.8125 ms |
| 15 | **NWCM** | 13 / 96 | 13.54% | 32.51% | 23.66% | 403.33% | 49.78% | 0.8438 ms |

### Perbandingan Runtime Setiap Metode

Tabel berikut menyajikan peringkat efisiensi waktu eksekusi (*runtime*) dari masing-masing metode pada seluruh 96 testcase:

| Peringkat | Metode | Rata-rata Waktu (ms) | Total Waktu Eksekusi (96 TC) |
|:---:|:---|---:|---:|
| 1 | **THP** | 0.0417 ms | 4.00 ms |
| 2 | **SERDA** | 0.0521 ms | 5.00 ms |
| 3 | **FVAM** | 0.0729 ms | 7.00 ms |
| 4 | **SAM** | 0.1875 ms | 18.00 ms |
| 5 | **RBSM** | 0.2188 ms | 21.00 ms |
| 6 | **CSM** | 0.2604 ms | 25.00 ms |
| 7 | **RCWMCAM** | 0.2708 ms | 26.00 ms |
| 8 | **JHM** | 0.4271 ms | 41.00 ms |
| 9 | **TOCM-TDM1** | 0.4583 ms | 44.00 ms |
| 10 | **VAM** | 0.4792 ms | 46.00 ms |
| 11 | **IHW** | 0.7188 ms | 69.00 ms |
| 12 | **BCE** | 0.7604 ms | 73.00 ms |
| 13 | **LCM** | 0.8125 ms | 78.00 ms |
| 14 | **NWCM** | 0.8438 ms | 81.00 ms |
| 15 | **SSM** | 0.8854 ms | 85.00 ms |

### Penyempurnaan Optimalitas dengan Stepping Stone (SERDA)

Untuk melihat berapa langkah penyempurnaan yang dibutuhkan hingga seluruh 96 kasus uji mencapai solusi optimal LP eksak, hasil IBFS **SERDA** dijalankan melalui algoritma **Stepping Stone** (`src/stepping_stone.c`):
- **68 kasus uji** sudah optimal langsung pada IBFS SERDA dengan **0 iterasi** Stepping Stone.
- **19 kasus uji** sudah bernilai optimal pada IBFS SERDA dan memerlukan **42 pivot degenerasi** ($\theta = 0$) untuk memverifikasi kondisi optimalitas basis (`0` pivot peningkat biaya).
- **9 kasus uji** suboptimal (`FV13`, `FV21`, `MRM_HDTP2`, `MRM_HDTP3`, `N03`, `N05`, `N07`, `N26`, `N32`) seluruhnya mencapai solusi optimal eksak hanya dalam **16 pivot peningkat biaya** (**19 total pivot**).
- Secara keseluruhan, gabungan **SERDA + Stepping Stone** mencapai **96/96 solusi optimal (100%)** dengan total **61 pivot Stepping Stone** (**16 improving pivots**).

---

## 14. Tabel Perbandingan Hasil Lengkap: VAM vs SERDA vs Optimal (96 TC)

Berikut adalah data komparasi biaya antara VAM standar, SERDA Method, dan Solusi Optimal Eksak pada **96 berkas testcase (`dataset96`)**:

> **Catatan**: Tanda bintang (`*`) menandakan bahwa metode menghasilkan biaya yang identik dengan nilai solusi optimal eksak.

| No | Test Case | VAM Cost | SERDA Cost | Solusi Optimal | Keterangan Perbandingan |
|:---:|:---|---:|---:|---:|:---|
| 1 | `CIDI01.txt` | 520 | 380* | 380 | SERDA Optimal, VAM Suboptimal (+36.84%) |
| 2 | `CIDI02.txt` | 460 | 390* | 390 | SERDA Optimal, VAM Suboptimal (+17.95%) |
| 3 | `CIDI03.txt` | 305 | 295* | 295 | SERDA Optimal, VAM Suboptimal (+3.39%) |
| 4 | `CIDI04.txt` | 276* | 276* | 276 | Keduanya Optimal |
| 5 | `CIDI05.txt` | 334 | 298* | 298 | SERDA Optimal, VAM Suboptimal (+12.08%) |
| 6 | `CIDI06.txt` | 555 | 525* | 525 | SERDA Optimal, VAM Suboptimal (+5.71%) |
| 7 | `CIDI07.txt` | 520 | 480* | 480 | SERDA Optimal, VAM Suboptimal (+8.33%) |
| 8 | `CIDI08.txt` | 308* | 308* | 308 | Keduanya Optimal |
| 9 | `CIDI09.txt` | 260 | 240* | 240 | SERDA Optimal, VAM Suboptimal (+8.33%) |
| 10 | `CIDI10.txt` | 35* | 35* | 35 | Keduanya Optimal |
| 11 | `CIDI12.txt` | 150 | 139* | 139 | SERDA Optimal, VAM Suboptimal (+7.91%) |
| 12 | `CIDI13.txt` | 29* | 29* | 29 | Keduanya Optimal |
| 13 | `CIDI14.txt` | 243* | 243* | 243 | Keduanya Optimal |
| 14 | `CIDI15.txt` | 796* | 796* | 796 | Keduanya Optimal |
| 15 | `CIDI17.txt` | 105* | 105* | 105 | Keduanya Optimal |
| 16 | `CIDI19.txt` | 2170 | 2040* | 2040 | SERDA Optimal, VAM Suboptimal (+6.37%) |
| 17 | `FV03.txt` | 7100 | 6400* | 6400 | SERDA Optimal, VAM Suboptimal (+10.94%) |
| 18 | `FV04.txt` | 3210* | 3210* | 3210 | Keduanya Optimal |
| 19 | `FV07.txt` | 112* | 112* | 112 | Keduanya Optimal |
| 20 | `FV08.txt` | 420* | 420* | 420 | Keduanya Optimal |
| 21 | `FV11.txt` | 1200* | 1200* | 1200 | Keduanya Optimal |
| 22 | `FV12.txt` | 2600 | 2500* | 2500 | SERDA Optimal, VAM Suboptimal (+4.00%) |
| 23 | `FV13.txt` | 571 | 571 | 568 | Keduanya Suboptimal Seimbang (+0.53%) |
| 24 | `FV14.txt` | 9200* | 9200* | 9200 | Keduanya Optimal |
| 25 | `FV15.txt` | 2850* | 2850* | 2850 | Keduanya Optimal |
| 26 | `FV16.txt` | 273* | 273* | 273 | Keduanya Optimal |
| 27 | `FV17.txt` | 3245900 | 1637300* | 1637300 | SERDA Optimal, VAM Suboptimal (+98.25%) |
| 28 | `FV18.txt` | 224 | 180* | 180 | SERDA Optimal, VAM Suboptimal (+24.44%) |
| 29 | `FV21.txt` | 2130 | 2130 | 2070 | Keduanya Suboptimal Seimbang (+2.90%) |
| 30 | `FV22.txt` | 109* | 109* | 109 | Keduanya Optimal |
| 31 | `FV23.txt` | 880 | 840* | 840 | SERDA Optimal, VAM Suboptimal (+4.76%) |
| 32 | `FV24.txt` | 2164000 | 2146750* | 2146750 | SERDA Optimal, VAM Suboptimal (+0.80%) |
| 33 | `FV25.txt` | 305 | 290* | 290 | SERDA Optimal, VAM Suboptimal (+5.17%) |
| 34 | `FV28.txt` | 2850 | 2755* | 2755 | SERDA Optimal, VAM Suboptimal (+3.45%) |
| 35 | `FV29.txt` | 1020* | 1020* | 1020 | Keduanya Optimal |
| 36 | `FV30.txt` | 730* | 730* | 730 | Keduanya Optimal |
| 37 | `FV32.txt` | 1315 | 1285* | 1285 | SERDA Optimal, VAM Suboptimal (+2.33%) |
| 38 | `FV33.txt` | 1819 | 1763* | 1763 | SERDA Optimal, VAM Suboptimal (+3.18%) |
| 39 | `MRM_BTP1.txt` | 490 | 475* | 475 | SERDA Optimal, VAM Suboptimal (+3.16%) |
| 40 | `MRM_BTP10.txt` | 68* | 68* | 68 | Keduanya Optimal |
| 41 | `MRM_BTP3.txt` | 248 | 240* | 240 | SERDA Optimal, VAM Suboptimal (+3.33%) |
| 42 | `MRM_BTP6.txt` | 3320* | 3320* | 3320 | Keduanya Optimal |
| 43 | `MRM_BTP7.txt` | 1500 | 1390* | 1390 | SERDA Optimal, VAM Suboptimal (+7.91%) |
| 44 | `MRM_HDTP2.txt` | 2740 | 2670 | 2660 | SERDA lebih baik (Gap 0.38% vs 3.01%) |
| 45 | `MRM_HDTP3.txt` | 2740 | 2720 | 2600 | SERDA lebih baik (Gap 4.62% vs 5.38%) |
| 46 | `MRM_UTP2.txt` | 13225 | 12475* | 12475 | SERDA Optimal, VAM Suboptimal (+6.01%) |
| 47 | `N01.txt` | 5600* | 5600* | 5600 | Keduanya Optimal |
| 48 | `N02.txt` | 28* | 28* | 28 | Keduanya Optimal |
| 49 | `N03.txt` | 1104 | 1103 | 1102 | SERDA lebih baik (Gap 0.09% vs 0.18%) |
| 50 | `N04.txt` | 555* | 555* | 555 | Keduanya Optimal |
| 51 | `N05.txt` | 470 | 415 | 410 | SERDA lebih baik (Gap 1.22% vs 14.63%) |
| 52 | `N06.txt` | 8350 | 7750* | 7750 | SERDA Optimal, VAM Suboptimal (+7.74%) |
| 53 | `N07.txt` | 1220 | 1165 | 1160 | SERDA lebih baik (Gap 0.43% vs 5.17%) |
| 54 | `N09.txt` | 114 | 111* | 111 | SERDA Optimal, VAM Suboptimal (+2.70%) |
| 55 | `N10.txt` | 990 | 910* | 910 | SERDA Optimal, VAM Suboptimal (+8.79%) |
| 56 | `N11.txt` | 2980 | 2460* | 2460 | SERDA Optimal, VAM Suboptimal (+21.14%) |
| 57 | `N12.txt` | 425* | 425* | 425 | Keduanya Optimal |
| 58 | `N13.txt` | 5125 | 4525* | 4525 | SERDA Optimal, VAM Suboptimal (+13.26%) |
| 59 | `N14.txt` | 960 | 920* | 920 | SERDA Optimal, VAM Suboptimal (+4.35%) |
| 60 | `N15.txt` | 156* | 156* | 156 | Keduanya Optimal |
| 61 | `N16.txt` | 1590 | 1510* | 1510 | SERDA Optimal, VAM Suboptimal (+5.30%) |
| 62 | `N17.txt` | 779 | 743* | 743 | SERDA Optimal, VAM Suboptimal (+4.85%) |
| 63 | `N18.txt` | 1745 | 1650* | 1650 | SERDA Optimal, VAM Suboptimal (+5.76%) |
| 64 | `N21.txt` | 4205* | 4205* | 4205 | Keduanya Optimal |
| 65 | `N22.txt` | 12075* | 12075* | 12075 | Keduanya Optimal |
| 66 | `N23.txt` | 23* | 23* | 23 | Keduanya Optimal |
| 67 | `N24.txt` | 3520 | 3460* | 3460 | SERDA Optimal, VAM Suboptimal (+1.73%) |
| 68 | `N25.txt` | 849 | 809* | 809 | SERDA Optimal, VAM Suboptimal (+4.94%) |
| 69 | `N26.txt` | 490* | 502 | 490 | VAM Optimal, SERDA Suboptimal (+2.45%) |
| 70 | `N27.txt` | 68804 | 59356* | 59356 | SERDA Optimal, VAM Suboptimal (+15.92%) |
| 71 | `N28.txt` | 2090* | 2090* | 2090 | Keduanya Optimal |
| 72 | `N29.txt` | 3857* | 3857* | 3857 | Keduanya Optimal |
| 73 | `N30.txt` | 473 | 465* | 465 | SERDA Optimal, VAM Suboptimal (+1.72%) |
| 74 | `N31.txt` | 1480* | 1480* | 1480 | Keduanya Optimal |
| 75 | `N32.txt` | 1820 | 1820 | 1780 | Keduanya Suboptimal Seimbang (+2.25%) |
| 76 | `N33.txt` | 1430 | 1250* | 1250 | SERDA Optimal, VAM Suboptimal (+14.40%) |
| 77 | `N34.txt` | 510* | 510* | 510 | Keduanya Optimal |
| 78 | `N35.txt` | 320 | 280* | 280 | SERDA Optimal, VAM Suboptimal (+14.29%) |
| 79 | `R1.txt` | 12928429* | 12928429* | 12928429 | Keduanya Optimal |
| 80 | `R2.txt` | 13657053* | 13657053* | 13657053 | Keduanya Optimal |
| 81 | `R3.txt` | 12296587* | 12296587* | 12296587 | Keduanya Optimal |
| 82 | `R4.txt` | 14117586* | 14117586* | 14117586 | Keduanya Optimal |
| 83 | `R5.txt` | 14017419* | 14017419* | 14017419 | Keduanya Optimal |
| 84 | `S1.txt` | 18855* | 18855* | 18855 | Keduanya Optimal |
| 85 | `S2.txt` | 153500* | 153500* | 153500 | Keduanya Optimal |
| 86 | `S3.txt` | 116020* | 116020* | 116020 | Keduanya Optimal |
| 87 | `TIED1.txt` | 95* | 95* | 95 | Keduanya Optimal |
| 88 | `TIED10.txt` | 590* | 590* | 590 | Keduanya Optimal |
| 89 | `TIED2.txt` | 170* | 170* | 170 | Keduanya Optimal |
| 90 | `TIED3.txt` | 320* | 320* | 320 | Keduanya Optimal |
| 91 | `TIED4.txt` | 250* | 250* | 250 | Keduanya Optimal |
| 92 | `TIED5.txt` | 1140* | 1140* | 1140 | Keduanya Optimal |
| 93 | `TIED6.txt` | 860* | 860* | 860 | Keduanya Optimal |
| 94 | `TIED7.txt` | 880* | 880* | 880 | Keduanya Optimal |
| 95 | `TIED8.txt` | 610 | 600* | 600 | SERDA Optimal, VAM Suboptimal (+1.67%) |
| 96 | `TIED9.txt` | 250* | 250* | 250 | Keduanya Optimal |

---

## 15. Kesimpulan Komparasi VAM vs SERDA

Berdasarkan hasil pengujian empiris terhadap **96 testcase standar (`dataset/dataset96`)** bersama 13 metode pembanding lainnya:

1. **Akurasi Solusi Optimal**:
   SERDA mencapai solusi optimal pada **87 dari 96 testcase (90.62%)**, sedangkan VAM standar mencapai **49 dari 96 testcase (51.04%)**. Dari keseluruhan pengujian, SERDA memperoleh biaya yang lebih rendah daripada VAM pada **44 kasus uji** (39 kasus SERDA optimal saat VAM suboptimal, ditambah 5 kasus sama-sama suboptimal dengan biaya SERDA lebih kecil), sedangkan VAM hanya unggul pada **1 kasus** (`N26.txt`), dan sisanya **51 kasus** imbang (48 sama-sama optimal dan 3 sama-sama suboptimal dengan biaya setara).
2. **Tingkat Deviasi (Optimality Gap)**:
   Rata-rata deviasi biaya (*Mean Gap*) pada SERDA tercatat sebesar **0.15%**, jauh di bawah VAM standar sebesar **4.66%** maupun peringkat kedua akurasi **CSM** (**2.17%**).
3. **Stabilitas Deviasi Terburuk (*Max Gap*)**:
   Deviasi terbesar (*Max Gap*) pada VAM mencapai **98.25%** (terjadi pada kasus `FV17.txt`), sedangkan deviasi terbesar pada SERDA tidak melampaui **4.62%** (`MRM_HDTP3.txt`).
4. **Waktu Komputasi**:
   Rata-rata waktu eksekusi SERDA adalah **0.0521 ms** per testcase (total **5.00 ms** untuk 96 TC, tercepat kedua setelah THP), jauh lebih cepat dibandingkan VAM standar (**0.4792 ms**, total **46.00 ms**), dan tetap berada dalam kelas kompleksitas polinomial $O(N^2 M + NM^2)$.
5. **Konvergensi ke Optimal Penuh (Stepping Stone)**:
   Pada tahap pasca-IBFS menggunakan `src/stepping_stone.c`, sisa 9 kasus uji suboptimal dari SERDA disempurnakan hingga **96/96 optimal (100%)** hanya dalam **16 pivot peningkat biaya** (**61 total pivot** termasuk verifikasi basis degenerasi).
