# CLAUDE.md — NusaModif (game modif mobil Indonesia, Unreal Engine 5.8)

> Ganti `NusaModif` dengan nama proyek Anda (nama file .uproject & module).

## Tentang proyek
Game modifikasi mobil Indonesia (Avanza, Xenia, Kijang, Civic, L300, dll — di game pakai nama plesetan).
Fokus: garasi modif (velg, bodykit, ride height, cat/wrap, knalpot, tuning mesin), lalu nyetir di peta bernuansa Indonesia.
Target grafis: realistis maksimal (Lumen, Nanite, Path Tracing untuk foto/showroom).

## Aturan kerja (WAJIB)
1. **Semua logika ditulis di C++.** Blueprint hanya turunan tipis class C++ untuk set mesh/material/suara.
2. **Jangan pernah membuat, mengedit, atau menghapus file `.uasset` / `.umap`.** Itu biner; dikerjakan manusia di Editor.
   Kalau butuh aset/Blueprint baru, tulis instruksi langkah demi langkah untuk saya di bagian akhir jawaban.
   **Pengecualian:** boleh menulis script Python Editor di `Scripts/Editor/` yang membuat/mengubah aset,
   asalkan script itu dijalankan manual oleh manusia (Tools → Execute Python Script) dan aman dijalankan ulang.
3. **Data part modif = DataTable dari CSV/JSON** di `Content/Data/Source/`. Tambah part baru dengan mengedit CSV, bukan hardcode.
4. Setiap selesai mengubah C++: **compile** (perintah di bawah). Kalau error, baca log, perbaiki, compile ulang sampai bersih.
5. Expose ke Editor seperlunya: `UPROPERTY(EditDefaultsOnly/EditAnywhere, BlueprintReadOnly, Category="...")`, `UFUNCTION(BlueprintCallable)`.
6. Kalau ragu soal API Unreal (nama fungsi/parameter Chaos Vehicle, dsb), cek header di folder engine dulu, jangan menebak.
7. Commit kecil-kecil dengan pesan jelas. Jangan commit folder `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`.

## Perintah build (Windows)
Editor harus TERTUTUP, atau pakai Live Coding (Ctrl+Alt+F11) kalau Editor terbuka dan perubahan hanya di .cpp.

```bat
"C:\Epic Games\UE_5.8\UE_5.8\Engine\Build\BatchFiles\Build.bat" NusaModifEditor Win64 Development -Project="%CD%\NusaModif.uproject" -WaitMutex -NoHotReloadFromIDE
```

Generate project files (setelah menambah/menghapus file .h/.cpp):
```bat
"C:\Epic Games\UE_5.8\UE_5.8\Engine\Build\BatchFiles\Build.bat" -projectfiles -project="%CD%\NusaModif.uproject" -game -engine
```

## Struktur folder
```
Source/NusaModif/
  Core/            GameMode, GameInstance, SaveGame
  Vehicle/         ANMVehiclePawn, setup Chaos Vehicle, statistik performa
  Customization/   UNMCustomizationComponent, part, cat, data struct
  Garage/          ANMGarage, kamera showroom, logika belanja part
  UI/              base class widget (UUserWidget) — layout dikerjakan di Editor
Scripts/Editor/    script Python Editor (dijalankan manual oleh manusia)
Content/
  Data/Source/     CSV/JSON sumber DataTable (BOLEH diedit Claude)
  Data/            DataTable .uasset hasil import (JANGAN diedit Claude)
  Vehicles/<Mobil>/  mesh, material, Blueprint per mobil
  Parts/<Kategori>/  mesh velg, bodykit, spoiler, knalpot
```

## Konvensi
- Prefix class: `NM` (contoh `ANMVehiclePawn`, `UNMCustomizationComponent`, `FNMPartRow`).
- Nama part ID: `kategori_merek_nama` huruf kecil, contoh `wheel_enkei_rpf1_15`, `bumper_avz_racing_v1`.
- Satuan: Unreal pakai cm; di UI tampilkan mm / km/jam / HP.
- Bahasa: kode & komentar bahasa Inggris; teks UI lewat String Table (Indonesia + Inggris).

## Module & plugin yang dipakai
- `NusaModif.Build.cs`: `Core, CoreUObject, Engine, InputCore, EnhancedInput, ChaosVehicles, PhysicsCore, UMG, Slate, SlateCore`
- Plugin aktif: ChaosVehiclesPlugin, EnhancedInput, PythonScriptPlugin, EditorScriptingUtilities.

## Dokumen terkait
- `ARCHITECTURE.md` — rancangan class & alur sistem modif. Baca sebelum menambah fitur baru.
