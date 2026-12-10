# ARCHITECTURE.md — Sistem Modif NusaModif

## Gambaran besar

```
DataTable (CSV)            Pawn mobil                         Garasi
┌──────────────┐   baca   ┌─────────────────────────────┐   ┌──────────────┐
│ DT_Parts     │ ───────▶ │ ANMVehiclePawn              │◀──│ ANMGarage    │
│ DT_Vehicles  │          │  ├ Chaos movement component │   │  kamera, UI, │
│ DT_Paints    │          │  └ UNMCustomizationComponent│   │  beli/pasang │
└──────────────┘          │      ├ slot → mesh part     │   └──────────────┘
                          │      ├ cat (MID body)       │
                          │      └ stat tuning → Chaos  │
                          └──────────────┬──────────────┘
                                         │ FNMCarBuild (struct, bisa di-save)
                                         ▼
                                   UNMSaveGame
```

Inti desainnya: **satu struct `FNMCarBuild` = seluruh kondisi modif sebuah mobil.**
Garasi mengubah build, komponen menerapkan build ke visual dan fisika, SaveGame menyimpan build.

---

## 1. Data (Customization/NMPartTypes.h)

```cpp
UENUM(BlueprintType)
enum class ENMPartSlot : uint8
{
    Wheels, FrontBumper, RearBumper, SideSkirt, Spoiler, Hood,
    Exhaust, Grille, Headlight, Taillight, WindowTint, Suspension,
    Engine, Turbo, Tires, Brakes
};

UENUM(BlueprintType)
enum class ENMPaintFinish : uint8 { Gloss, Metallic, Matte, Pearl, Candy, Chrome };

// Satu baris di DT_Parts (diimpor dari Content/Data/Source/Parts.csv)
USTRUCT(BlueprintType)
struct FNMPartRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) ENMPartSlot Slot;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FName> CompatibleVehicles; // kosong = universal
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Price = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UStaticMesh> Mesh;   // kosong untuk part non-visual
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName AttachSocket;                 // socket di body mesh

    // Efek performa (delta / multiplier)
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float TorqueMultiplier = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float MassDeltaKg = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float GripMultiplier = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float DragDelta = 0.f;

    // Khusus velg
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float WheelRadiusCm = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float WheelWidthCm = 0.f;
};

USTRUCT(BlueprintType)
struct FNMPaint
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor BaseColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) ENMPaintFinish Finish = ENMPaintFinish::Metallic;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FlakeAmount = 0.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName WrapId;   // NAME_None = tanpa wrap/stiker
};

// Seluruh kondisi modif satu mobil — inilah yang disimpan
USTRUCT(BlueprintType)
struct FNMCarBuild
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName VehicleId;                 // "avz_g2", "kjg_kapsul"
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<ENMPartSlot, FName> Parts;  // slot → PartId
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FNMPaint BodyPaint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FNMPaint RimPaint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RideHeightOffsetCm = 0.f;  // negatif = ceper
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CamberDeg = 0.f;           // visual saja
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float WindowTint = 0.f;          // 0..1
};
```

Contoh `Content/Data/Source/Parts.csv`:
```
---,DisplayName,Slot,CompatibleVehicles,Price,Mesh,AttachSocket,TorqueMultiplier,MassDeltaKg,GripMultiplier,DragDelta,WheelRadiusCm,WheelWidthCm
wheel_rpf1_15,"Velg RPF-ish 15""",Wheels,"()",4500000,"/Game/Parts/Wheels/SM_Wheel_RPF_15.SM_Wheel_RPF_15",,1.0,-6,1.0,0,19.05,17.8
bumper_avz_sport,"Bumper Depan Sport",FrontBumper,"(avz_g2)",2500000,"/Game/Parts/Avz/SM_Bumper_Sport.SM_Bumper_Sport",socket_front_bumper,1.0,1.5,1.0,-0.01,0,0
exhaust_free_flow,"Knalpot Free Flow",Exhaust,"()",1800000,"/Game/Parts/Exhaust/SM_Exhaust_FF.SM_Exhaust_FF",socket_exhaust,1.05,-3,1.0,0,0,0
```

DataTable lain: `DT_Vehicles` (stat dasar per mobil: massa, torsi, gear, body mesh, harga) dan `DT_Wraps` (tekstur decal).

---

## 2. Pawn mobil (Vehicle/NMVehiclePawn.h)

- `ANMVehiclePawn : public AWheeledVehiclePawn` (Chaos).
- Body = skeletal mesh dengan bone roda (standar template Vehicle) + **socket** untuk tiap part bodykit.
- Punya `UNMCustomizationComponent* Customization`.
- Input lewat Enhanced Input (throttle, brake, steer, handbrake, ganti kamera).
- `FNMVehicleStats GetCurrentStats()` → HP, torsi, massa, 0-100 estimasi, untuk UI garasi.

## 3. Komponen modif (Customization/NMCustomizationComponent.h)

```cpp
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UNMCustomizationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable) void ApplyBuild(const FNMCarBuild& NewBuild);   // terapkan semua
    UFUNCTION(BlueprintCallable) bool InstallPart(FName PartId);                 // validasi + pasang 1 part
    UFUNCTION(BlueprintCallable) void RemovePart(ENMPartSlot Slot);              // kembali ke stock
    UFUNCTION(BlueprintCallable) void SetBodyPaint(const FNMPaint& Paint);
    UFUNCTION(BlueprintCallable) void SetRideHeight(float OffsetCm);
    UFUNCTION(BlueprintPure)     const FNMCarBuild& GetBuild() const { return Build; }

    UPROPERTY(BlueprintAssignable) FOnNMBuildChanged OnBuildChanged;

protected:
    UPROPERTY(EditDefaultsOnly) TObjectPtr<UDataTable> PartsTable;
    UPROPERTY(EditDefaultsOnly) TObjectPtr<UDataTable> WrapsTable;
    UPROPERTY(EditDefaultsOnly) FName BodyPaintMaterialSlot = "Paint";

private:
    FNMCarBuild Build;
    UPROPERTY() TMap<ENMPartSlot, TObjectPtr<UStaticMeshComponent>> SpawnedParts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> WheelMeshes;   // 4 velg, di-attach ke bone roda
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyMID;

    void ApplyVisualPart(ENMPartSlot Slot, const FNMPartRow* Row);  // async load mesh (TSoftObjectPtr)
    void ApplyWheels(const FNMPartRow* Row);                        // ganti mesh + skala sesuai radius/lebar
    void ApplyPaint();                                              // set parameter MID
    void ApplyPerformance();                                        // hitung stat → set ke Chaos movement
    void ApplyRideHeight();                                         // offset visual body + suspensi
};
```

Catatan implementasi:
- **Velg:** sembunyikan mesh roda bawaan, spawn `UStaticMeshComponent` per roda, attach ke bone roda. Radius/lebar dari DataTable juga diteruskan ke setup roda Chaos supaya fisika ikut berubah.
- **Ride height & camber:** visual dulu (offset/rotasi mesh), fisika suspensi menyusul. Cek API suspensi Chaos di header engine sebelum implementasi.
- **Cat:** satu master material mobil (`M_CarPaint_Master`) dengan parameter `BaseColor, Metallic, Roughness, ClearCoat, ClearCoatRoughness, FlakeAmount, FlakeScale, WrapTexture, WrapOpacity`. `ENMPaintFinish` → preset nilai parameter di C++.
- **Performa:** stat akhir = stat dasar DT_Vehicles × semua multiplier part + delta massa. Diterapkan ke torque curve, massa, dan friction ban di movement component.
- Mesh part dimuat async (`UAssetManager::GetStreamableManager().RequestAsyncLoad`) supaya garasi tidak nge-lag.

## 4. Garasi (Garage/NMGarage.h)

- `ANMGarage : public AActor`: titik spawn mobil, beberapa `UCameraComponent` preset (depan, samping, velg, belakang, interior) + orbit kamera bebas.
- Mode **preview:** part dipasang sementara tanpa bayar; `ConfirmPurchase()` memotong uang & menyimpan build, `CancelPreview()` mengembalikan build sebelumnya.
- Mode **Foto:** aktifkan Path Tracing / high quality screenshot untuk hasil showroom mentok.
- UI widget C++ base: `UNMGarageWidget` (daftar kategori, daftar part, slider ride height, color picker). Layout & styling dikerjakan di UMG Editor.

## 5. Save (Core/NMSaveGame.h)

```cpp
UCLASS() class UNMSaveGame : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY() int32 Money = 0;
    UPROPERTY() TArray<FNMCarBuild> OwnedCars;
    UPROPERTY() TSet<FName> OwnedParts;
    UPROPERTY() int32 ActiveCarIndex = 0;
};
```

## Roadmap sesi Claude Code

| Sesi | Target | Selesai kalau… |
|---|---|---|
| 1 | Struktur folder, Build.cs, `NMPartTypes.h`, compile bersih | Proyek compile tanpa error |
| 2 | `ANMVehiclePawn` + input, mobil template bisa dikendarai | Bisa nyetir di map kosong |
| 3 | `UNMCustomizationComponent`: bodykit via socket + DataTable | Ganti bumper dari tombol debug |
| 4 | Velg + ride height + camber | Ceper & ganti velg terlihat benar |
| 5 | Master material cat + wrap | Ganti warna/finish real-time |
| 6 | Performa → Chaos (torsi, massa, grip) | Knalpot/turbo terasa di handling |
| 7 | `ANMGarage` + kamera + mode preview/beli | Alur garasi lengkap |
| 8 | SaveGame + UI | Build tersimpan setelah restart |

Pekerjaan manusia di Editor (paralel): import model mobil & part, pasang socket, bikin `M_CarPaint_Master`, Blueprint turunan pawn, layout UMG, lighting garasi.
