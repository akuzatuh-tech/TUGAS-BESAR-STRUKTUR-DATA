# Sistem Pemantau Suhu Ruangan

Tugas Besar Struktur Data. Menggunakan **Queue (Circular Queue)**, **Struct**, dan **Array**.

## Komponen
- Arduino Uno
- Sensor suhu TMP36 (A0)
- Push button (pin 2)
- LED hijau (6), biru (7), merah (8)
- Buzzer (9)

## Cara kerja
- Suhu dibaca tiap 5 detik, 6 sampel disimpan di circular queue.
- Setelah antrian penuh, rata-rata dihitung:
  - Di bawah 22 °C: LED biru menyala (dingin)
  - 22 - 28 °C: LED hijau menyala (normal)
  - Di atas 28 °C: LED merah, AC, dan buzzer aktif (panas)
- Tombol untuk menyalakan/mematikan sistem.
- Riwayat disimpan maksimal 10 entri menggunakan array of struct.

## Pembuat
Ilham Musliham
Fathan Farras Nugraha
Randy Mayysa
