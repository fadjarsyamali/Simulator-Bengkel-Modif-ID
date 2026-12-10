#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "NMVehiclePawn.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class UInputMappingContext;
class UChaosWheeledVehicleMovementComponent;
struct FInputActionValue;

/** Summary stats for UI (garage, HUD). */
USTRUCT(BlueprintType)
struct NUSAMODIF_API FNMVehicleStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float HorsePower = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float PeakTorqueNm = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float MassKg = 0.f;

	/** Rough estimate from power-to-weight, not a simulation. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ZeroToHundredSec = 0.f;
};

/**
 * Drivable car. Body = skeletal mesh with wheel bones (+ part sockets later).
 * Blueprint child sets: mesh, anim class, wheel bone names, input assets.
 */
UCLASS(Abstract)
class NUSAMODIF_API ANMVehiclePawn : public AWheeledVehiclePawn
{
	GENERATED_BODY()

public:
	ANMVehiclePawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	FNMVehicleStats GetCurrentStats() const;

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	float GetSpeedKmh() const;

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	int32 GetCurrentGear() const;

	/** Put the car back on its wheels, keeping location and heading. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle")
	void ResetVehicle();

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Camera")
	void ToggleCamera();

	UChaosWheeledVehicleMovementComponent* GetChaosMovement() const { return ChaosMovement; }

protected:
	// --- Cameras ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> ChaseSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

	/** Hood / driver view. Position it per car in the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FrontCamera;

	/** Degrees per second the chase camera re-centres after looking around. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float LookRecenterSpeed = 3.f;

	// --- Input ---
	// Any of these left empty is created at runtime with default keys (see EnsureDefaultInput).
	// Assign assets only when you need editor-tuned mappings (e.g. rebinding menu).

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> BrakeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SteeringAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HandbrakeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAroundAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleCameraAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ResetVehicleAction;

private:
	/** Creates missing input actions and, if no mapping context is assigned, a default keyboard/gamepad context. */
	void EnsureDefaultInput();

	/** Logs and shows an on-screen warning for wheel bones missing from the body mesh. */
	void ValidateWheelBones() const;

	void OnThrottle(const FInputActionValue& Value);
	void OnThrottleReleased(const FInputActionValue& Value);
	void OnBrake(const FInputActionValue& Value);
	void OnBrakeReleased(const FInputActionValue& Value);
	void OnSteering(const FInputActionValue& Value);
	void OnSteeringReleased(const FInputActionValue& Value);
	void OnHandbrakePressed(const FInputActionValue& Value);
	void OnHandbrakeReleased(const FInputActionValue& Value);
	void OnLookAround(const FInputActionValue& Value);
	void OnToggleCamera(const FInputActionValue& Value);
	void OnResetVehicle(const FInputActionValue& Value);

	UPROPERTY(Transient)
	TObjectPtr<UChaosWheeledVehicleMovementComponent> ChaosMovement;

	bool bDefaultInputCreated = false;
	bool bFrontCameraActive = false;
	bool bLookedThisFrame = false;
};
