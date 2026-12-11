# VehFlowPlus 1.5 (ditulis ulang dalam C++) - Tahap 1

Bahasa: [English](../README.md) | [Português](README.pt-BR.md) | [Русский](README.ru.md) | **Bahasa Indonesia**

Penulisan ulang mod VehFlow+ (kode asli hilang). Tahap 1 = mendorong motor (animasi, IK tangan, INI, `VehFlowPlus.log`). Mobil, membalik, berlari, sepeda, dan kompatibilitas hadir di tahap berikutnya.

## Instalasi
1. Hapus `libVehFlow+64.so` lama dari folder `mods/` (jangan jalankan keduanya).
2. Taruh `libVehFlowPlus64.so` di `mods/` dan `configs/VehFlow+.ini` di folder `configs/` game.
3. Jongkok di samping motor yang diparkir (sisi kiri) untuk memegang / melepas. Analog kiri: maju / mundur / belok. Tombol masuk kendaraan membatalkan animasi dan masuk ke motor.

## Kompilasi
GitHub Actions (`.github/workflows/build.yml`) dengan ndk-build, arm64-v8a. Butuh libGTASA 2.10 64-bit (mod menonaktifkan diri di versi lain dan mencatat alasannya di log).

Lisensi MIT.
