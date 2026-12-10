#pragma once

#include "CoreMinimal.h"
#include "ChaosVehicleWheel.h"
#include "NMVehicleWheel.generated.h"

/**
 * Default wheel setups. Values approximate a 185/65 R15 tyre on a small MPV.
 * Subclass in Blueprint or edit the properties to tune per car.
 */
UCLASS()
class NUSAMODIF_API UNMVehicleWheelFront : public UChaosVehicleWheel
{
	GENERATED_BODY()
public:
	UNMVehicleWheelFront();
};

UCLASS()
class NUSAMODIF_API UNMVehicleWheelRear : public UChaosVehicleWheel
{
	GENERATED_BODY()
public:
	UNMVehicleWheelRear();
};
