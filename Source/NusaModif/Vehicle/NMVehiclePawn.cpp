#include "Vehicle/NMVehiclePawn.h"

#include "Vehicle/NMVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "NusaModif.h"
#include "GameFramework/PlayerController.h"

namespace NMVehicleDefaults
{
	// Base stats roughly matching avz_g2 in Vehicles.csv. DT_Vehicles overrides these in a later session.
	constexpr float MassKg = 1065.f;
	constexpr float MaxTorqueNm = 141.f;
	constexpr float MaxRPM = 6000.f;
	constexpr float IdleRPM = 800.f;
	constexpr float FinalRatio = 4.3f;
	constexpr float KmhPerCms = 0.036f;
}

ANMVehiclePawn::ANMVehiclePawn()
{
	PrimaryActorTick.bCanEverTick = true;

	USkeletalMeshComponent* Body = GetMesh();
	Body->SetSimulatePhysics(true);
	Body->SetCollisionProfileName(FName("Vehicle"));

	// Chase camera
	ChaseSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseSpringArm"));
	ChaseSpringArm->SetupAttachment(Body);
	ChaseSpringArm->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	ChaseSpringArm->SetRelativeRotation(FRotator(-10.f, 0.f, 0.f));
	ChaseSpringArm->TargetArmLength = 650.f;
	ChaseSpringArm->SocketOffset = FVector(0.f, 0.f, 60.f);
	ChaseSpringArm->bInheritPitch = false;
	ChaseSpringArm->bInheritRoll = false;
	ChaseSpringArm->bEnableCameraRotationLag = true;
	ChaseSpringArm->CameraRotationLagSpeed = 4.f;
	ChaseSpringArm->CameraLagMaxDistance = 50.f;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(ChaseSpringArm, USpringArmComponent::SocketName);
	ChaseCamera->bAutoActivate = true;

	// Hood camera
	FrontCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FrontCamera"));
	FrontCamera->SetupAttachment(Body);
	FrontCamera->SetRelativeLocation(FVector(30.f, 0.f, 130.f));
	FrontCamera->bAutoActivate = false;

	// Chaos vehicle setup (defaults; Blueprint child can override everything here)
	ChaosMovement = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovement());

	ChaosMovement->Mass = NMVehicleDefaults::MassKg;
	ChaosMovement->ChassisHeight = 150.f;
	ChaosMovement->DragCoefficient = 0.36f;

	ChaosMovement->WheelSetups.SetNum(4);
	// Bone names match the UE Vehicle template (SKM_SportsCar). Change in Blueprint for other meshes.
	ChaosMovement->WheelSetups[0].WheelClass = UNMVehicleWheelFront::StaticClass();
	ChaosMovement->WheelSetups[0].BoneName = FName("Phys_Wheel_FL");
	ChaosMovement->WheelSetups[1].WheelClass = UNMVehicleWheelFront::StaticClass();
	ChaosMovement->WheelSetups[1].BoneName = FName("Phys_Wheel_FR");
	ChaosMovement->WheelSetups[2].WheelClass = UNMVehicleWheelRear::StaticClass();
	ChaosMovement->WheelSetups[2].BoneName = FName("Phys_Wheel_BL");
	ChaosMovement->WheelSetups[3].WheelClass = UNMVehicleWheelRear::StaticClass();
	ChaosMovement->WheelSetups[3].BoneName = FName("Phys_Wheel_BR");

	ChaosMovement->EngineSetup.MaxTorque = NMVehicleDefaults::MaxTorqueNm;
	ChaosMovement->EngineSetup.MaxRPM = NMVehicleDefaults::MaxRPM;
	ChaosMovement->EngineSetup.EngineIdleRPM = NMVehicleDefaults::IdleRPM;
	ChaosMovement->EngineSetup.EngineBrakeEffect = 0.2f;
	ChaosMovement->EngineSetup.EngineRevUpMOI = 5.f;
	ChaosMovement->EngineSetup.EngineRevDownRate = 600.f;

	// Normalised torque (0..1) over RPM: weak at idle, peak around 4000 rpm.
	FRichCurve* TorqueCurve = ChaosMovement->EngineSetup.TorqueCurve.GetRichCurve();
	TorqueCurve->Reset();
	TorqueCurve->AddKey(0.f, 0.5f);
	TorqueCurve->AddKey(NMVehicleDefaults::IdleRPM, 0.6f);
	TorqueCurve->AddKey(4000.f, 1.f);
	TorqueCurve->AddKey(NMVehicleDefaults::MaxRPM, 0.85f);

	ChaosMovement->TransmissionSetup.bUseAutomaticGears = true;
	ChaosMovement->TransmissionSetup.bUseAutoReverse = true;
	ChaosMovement->TransmissionSetup.FinalRatio = NMVehicleDefaults::FinalRatio;
	ChaosMovement->TransmissionSetup.ForwardGearRatios = { 3.769f, 2.045f, 1.376f, 1.f, 0.838f };
	ChaosMovement->TransmissionSetup.ReverseGearRatios = { 4.1f };
	ChaosMovement->TransmissionSetup.ChangeUpRPM = 5200.f;
	ChaosMovement->TransmissionSetup.ChangeDownRPM = 2200.f;
	ChaosMovement->TransmissionSetup.GearChangeTime = 0.35f;

	ChaosMovement->DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;
	ChaosMovement->SteeringSetup.SteeringType = ESteeringType::Ackermann;
}

void ANMVehiclePawn::BeginPlay()
{
	Super::BeginPlay();
	ValidateWheelBones();
}

void ANMVehiclePawn::ValidateWheelBones() const
{
	const USkeletalMeshComponent* Body = GetMesh();
	if (!Body->GetSkeletalMeshAsset())
	{
		UE_LOG(LogNusaModif, Warning, TEXT("%s has no body mesh assigned."), *GetName());
		return;
	}

	for (const FChaosWheelSetup& Setup : ChaosMovement->WheelSetups)
	{
		if (Body->GetBoneIndex(Setup.BoneName) == INDEX_NONE)
		{
			const FString Msg = FString::Printf(TEXT("%s: wheel bone '%s' not found on mesh %s. Fix Wheel Setups in the Blueprint."),
				*GetName(), *Setup.BoneName.ToString(), *Body->GetSkeletalMeshAsset()->GetName());
			UE_LOG(LogNusaModif, Error, TEXT("%s"), *Msg);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Red, Msg);
			}
		}
	}
}

void ANMVehiclePawn::EnsureDefaultInput()
{
	if (bDefaultInputCreated)
	{
		return;
	}
	bDefaultInputCreated = true;

	auto MakeAction = [this](TObjectPtr<UInputAction>& Slot, const TCHAR* Name, EInputActionValueType Type)
	{
		if (!Slot)
		{
			Slot = NewObject<UInputAction>(this, FName(Name));
			Slot->ValueType = Type;
		}
	};

	MakeAction(ThrottleAction, TEXT("IA_Throttle"), EInputActionValueType::Axis1D);
	MakeAction(BrakeAction, TEXT("IA_Brake"), EInputActionValueType::Axis1D);
	MakeAction(SteeringAction, TEXT("IA_Steering"), EInputActionValueType::Axis1D);
	MakeAction(LookAroundAction, TEXT("IA_LookAround"), EInputActionValueType::Axis1D);
	MakeAction(HandbrakeAction, TEXT("IA_Handbrake"), EInputActionValueType::Boolean);
	MakeAction(ToggleCameraAction, TEXT("IA_ToggleCamera"), EInputActionValueType::Boolean);
	MakeAction(ResetVehicleAction, TEXT("IA_Reset"), EInputActionValueType::Boolean);

	if (DefaultMappingContext)
	{
		return; // Editor-authored mappings win.
	}

	UInputMappingContext* Imc = NewObject<UInputMappingContext>(this, TEXT("IMC_VehicleDefault"));

	Imc->MapKey(ThrottleAction, EKeys::W);
	Imc->MapKey(ThrottleAction, EKeys::Up);
	Imc->MapKey(ThrottleAction, EKeys::Gamepad_RightTriggerAxis);

	Imc->MapKey(BrakeAction, EKeys::S);
	Imc->MapKey(BrakeAction, EKeys::Down);
	Imc->MapKey(BrakeAction, EKeys::Gamepad_LeftTriggerAxis);

	Imc->MapKey(SteeringAction, EKeys::D);
	Imc->MapKey(SteeringAction, EKeys::Right);
	Imc->MapKey(SteeringAction, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Imc));
	Imc->MapKey(SteeringAction, EKeys::Left).Modifiers.Add(NewObject<UInputModifierNegate>(Imc));
	Imc->MapKey(SteeringAction, EKeys::Gamepad_LeftX);

	Imc->MapKey(LookAroundAction, EKeys::MouseX);
	UInputModifierScalar* StickLookSpeed = NewObject<UInputModifierScalar>(Imc);
	StickLookSpeed->Scalar = FVector(3.f);
	Imc->MapKey(LookAroundAction, EKeys::Gamepad_RightX).Modifiers.Add(StickLookSpeed);

	Imc->MapKey(HandbrakeAction, EKeys::SpaceBar);
	Imc->MapKey(HandbrakeAction, EKeys::Gamepad_FaceButton_Right);

	Imc->MapKey(ToggleCameraAction, EKeys::C);
	Imc->MapKey(ToggleCameraAction, EKeys::Gamepad_FaceButton_Top);

	Imc->MapKey(ResetVehicleAction, EKeys::R);
	Imc->MapKey(ResetVehicleAction, EKeys::Gamepad_Special_Left);

	DefaultMappingContext = Imc;
}

void ANMVehiclePawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	EnsureDefaultInput();

	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ANMVehiclePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		return;
	}

	EnsureDefaultInput();

	auto Bind = [Input, this](UInputAction* Action, ETriggerEvent Event, void (ANMVehiclePawn::*Handler)(const FInputActionValue&))
	{
		if (Action)
		{
			Input->BindAction(Action, Event, this, Handler);
		}
	};

	Bind(ThrottleAction, ETriggerEvent::Triggered, &ANMVehiclePawn::OnThrottle);
	Bind(ThrottleAction, ETriggerEvent::Completed, &ANMVehiclePawn::OnThrottleReleased);
	Bind(BrakeAction, ETriggerEvent::Triggered, &ANMVehiclePawn::OnBrake);
	Bind(BrakeAction, ETriggerEvent::Completed, &ANMVehiclePawn::OnBrakeReleased);
	Bind(SteeringAction, ETriggerEvent::Triggered, &ANMVehiclePawn::OnSteering);
	Bind(SteeringAction, ETriggerEvent::Completed, &ANMVehiclePawn::OnSteeringReleased);
	Bind(HandbrakeAction, ETriggerEvent::Started, &ANMVehiclePawn::OnHandbrakePressed);
	Bind(HandbrakeAction, ETriggerEvent::Completed, &ANMVehiclePawn::OnHandbrakeReleased);
	Bind(LookAroundAction, ETriggerEvent::Triggered, &ANMVehiclePawn::OnLookAround);
	Bind(ToggleCameraAction, ETriggerEvent::Started, &ANMVehiclePawn::OnToggleCamera);
	Bind(ResetVehicleAction, ETriggerEvent::Started, &ANMVehiclePawn::OnResetVehicle);
}

void ANMVehiclePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Ease the chase camera back behind the car when the player stops looking around.
	if (!bLookedThisFrame)
	{
		FRotator Rot = ChaseSpringArm->GetRelativeRotation();
		Rot.Yaw = FMath::FInterpTo(Rot.Yaw, 0.f, DeltaSeconds, LookRecenterSpeed);
		ChaseSpringArm->SetRelativeRotation(Rot);
	}
	bLookedThisFrame = false;
}

void ANMVehiclePawn::OnThrottle(const FInputActionValue& Value)
{
	ChaosMovement->SetThrottleInput(Value.Get<float>());
}

void ANMVehiclePawn::OnThrottleReleased(const FInputActionValue& Value)
{
	ChaosMovement->SetThrottleInput(0.f);
}

void ANMVehiclePawn::OnBrake(const FInputActionValue& Value)
{
	ChaosMovement->SetBrakeInput(Value.Get<float>());
}

void ANMVehiclePawn::OnBrakeReleased(const FInputActionValue& Value)
{
	ChaosMovement->SetBrakeInput(0.f);
}

void ANMVehiclePawn::OnSteering(const FInputActionValue& Value)
{
	ChaosMovement->SetSteeringInput(Value.Get<float>());
}

void ANMVehiclePawn::OnSteeringReleased(const FInputActionValue& Value)
{
	ChaosMovement->SetSteeringInput(0.f);
}

void ANMVehiclePawn::OnHandbrakePressed(const FInputActionValue& Value)
{
	ChaosMovement->SetHandbrakeInput(true);
}

void ANMVehiclePawn::OnHandbrakeReleased(const FInputActionValue& Value)
{
	ChaosMovement->SetHandbrakeInput(false);
}

void ANMVehiclePawn::OnLookAround(const FInputActionValue& Value)
{
	ChaseSpringArm->AddLocalRotation(FRotator(0.f, Value.Get<float>(), 0.f));
	bLookedThisFrame = true;
}

void ANMVehiclePawn::OnToggleCamera(const FInputActionValue& Value)
{
	ToggleCamera();
}

void ANMVehiclePawn::OnResetVehicle(const FInputActionValue& Value)
{
	ResetVehicle();
}

void ANMVehiclePawn::ToggleCamera()
{
	bFrontCameraActive = !bFrontCameraActive;
	FrontCamera->SetActive(bFrontCameraActive);
	ChaseCamera->SetActive(!bFrontCameraActive);
}

void ANMVehiclePawn::ResetVehicle()
{
	const FVector Location = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FRotator Rotation(0.f, GetActorRotation().Yaw, 0.f);

	SetActorTransform(FTransform(Rotation, Location, FVector::OneVector), false, nullptr, ETeleportType::TeleportPhysics);
	GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
}

float ANMVehiclePawn::GetSpeedKmh() const
{
	return FMath::Abs(ChaosMovement->GetForwardSpeed()) * NMVehicleDefaults::KmhPerCms;
}

int32 ANMVehiclePawn::GetCurrentGear() const
{
	return ChaosMovement->GetCurrentGear();
}

FNMVehicleStats ANMVehiclePawn::GetCurrentStats() const
{
	FNMVehicleStats Stats;
	const FVehicleEngineConfig& Engine = ChaosMovement->EngineSetup;
	const FRichCurve* Curve = Engine.TorqueCurve.GetRichCurveConst();
	const bool bHasCurve = Curve && Curve->GetNumKeys() > 0;

	// Sample the torque curve to find peak torque and peak power.
	constexpr int32 NumSamples = 60;
	float PeakPowerKw = 0.f;
	for (int32 i = 1; i <= NumSamples; ++i)
	{
		const float Rpm = Engine.MaxRPM * i / NumSamples;
		const float TorqueNm = Engine.MaxTorque * (bHasCurve ? Curve->Eval(Rpm) : 1.f);
		Stats.PeakTorqueNm = FMath::Max(Stats.PeakTorqueNm, TorqueNm);
		PeakPowerKw = FMath::Max(PeakPowerKw, TorqueNm * Rpm / 9549.f);
	}

	Stats.HorsePower = PeakPowerKw * 1.341f;
	Stats.MassKg = ChaosMovement->Mass;

	// Kinetic energy at 100 km/h divided by average usable power (~40% of peak after traction/shift losses).
	constexpr float SpeedMs = 100.f / 3.6f;
	constexpr float UsablePowerFraction = 0.4f;
	if (PeakPowerKw > KINDA_SMALL_NUMBER)
	{
		Stats.ZeroToHundredSec = (0.5f * Stats.MassKg * SpeedMs * SpeedMs) / (PeakPowerKw * 1000.f * UsablePowerFraction);
	}
	return Stats;
}
