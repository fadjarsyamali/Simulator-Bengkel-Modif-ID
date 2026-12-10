#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "NMPartTypes.generated.h"

class UStaticMesh;
class USkeletalMesh;
class UTexture2D;

/** Slot a part occupies on the car. One part per slot. */
UENUM(BlueprintType)
enum class ENMPartSlot : uint8
{
	Wheels,
	FrontBumper,
	RearBumper,
	SideSkirt,
	Spoiler,
	Hood,
	Exhaust,
	Grille,
	Headlight,
	Taillight,
	WindowTint,
	Suspension,
	Engine,
	Turbo,
	Tires,
	Brakes
};

/** Paint finish; mapped to M_CarPaint_Master parameter presets in C++. */
UENUM(BlueprintType)
enum class ENMPaintFinish : uint8
{
	Gloss,
	Metallic,
	Matte,
	Pearl,
	Candy,
	Chrome
};

/** One row of DT_Parts (imported from Content/Data/Source/Parts.csv). */
USTRUCT(BlueprintType)
struct NUSAMODIF_API FNMPartRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	ENMPartSlot Slot = ENMPartSlot::Wheels;

	/** VehicleIds this part fits. Empty = universal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TArray<FName> CompatibleVehicles;

	/** Price in Rupiah. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	int32 Price = 0;

	/** Empty for non-visual parts (engine, turbo, ...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Visual")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Socket on the body mesh this part attaches to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Visual")
	FName AttachSocket;

	// --- Performance effects (multiplier / delta) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Performance")
	float TorqueMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Performance")
	float MassDeltaKg = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Performance")
	float GripMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Performance")
	float DragDelta = 0.f;

	// --- Wheels only ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Wheel")
	float WheelRadiusCm = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part|Wheel")
	float WheelWidthCm = 0.f;

	bool IsUniversal() const { return CompatibleVehicles.Num() == 0; }
	bool IsCompatibleWith(FName VehicleId) const { return IsUniversal() || CompatibleVehicles.Contains(VehicleId); }
};

/** One row of DT_Vehicles: base stats per car, before any parts. */
USTRUCT(BlueprintType)
struct NUSAMODIF_API FNMVehicleRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle")
	FText DisplayName;

	/** Price in Rupiah. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TSoftObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Stats")
	float MassKg = 1100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Stats")
	float MaxTorqueNm = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Stats")
	float MaxRPM = 6500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Stats")
	TArray<float> ForwardGearRatios;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Stats")
	float FinalDriveRatio = 4.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Stats")
	float DragCoefficient = 0.35f;
};

/** One row of DT_Wraps: decal/wrap texture. */
USTRUCT(BlueprintType)
struct NUSAMODIF_API FNMWrapRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wrap")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wrap")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wrap")
	TSoftObjectPtr<UTexture2D> Texture;
};

USTRUCT(BlueprintType)
struct NUSAMODIF_API FNMPaint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Paint")
	FLinearColor BaseColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Paint")
	ENMPaintFinish Finish = ENMPaintFinish::Metallic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Paint", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FlakeAmount = 0.3f;

	/** Row name in DT_Wraps. NAME_None = no wrap/sticker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Paint")
	FName WrapId;
};

/** The full modification state of one car. This is what gets saved. */
USTRUCT(BlueprintType)
struct NUSAMODIF_API FNMCarBuild
{
	GENERATED_BODY()

	/** Row name in DT_Vehicles, e.g. "avz_g2", "kjg_kapsul". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	FName VehicleId;

	/** Slot -> PartId (row name in DT_Parts). Missing slot = stock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	TMap<ENMPartSlot, FName> Parts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	FNMPaint BodyPaint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	FNMPaint RimPaint;

	/** Negative = lowered ("ceper"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	float RideHeightOffsetCm = 0.f;

	/** Visual only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	float CamberDeg = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WindowTint = 0.f;
};
