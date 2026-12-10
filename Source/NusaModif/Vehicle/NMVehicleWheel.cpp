#include "Vehicle/NMVehicleWheel.h"

namespace NMWheelDefaults
{
	constexpr float RadiusCm = 31.f;
	constexpr float WidthCm = 18.5f;
}

UNMVehicleWheelFront::UNMVehicleWheelFront()
{
	AxleType = EAxleType::Front;
	WheelRadius = NMWheelDefaults::RadiusCm;
	WheelWidth = NMWheelDefaults::WidthCm;
	bAffectedBySteering = true;
	MaxSteerAngle = 38.f;
	bAffectedByHandbrake = false;
	bAffectedByEngine = false; // rear-wheel drive by default (MPV ala Avz/Kjg)
}

UNMVehicleWheelRear::UNMVehicleWheelRear()
{
	AxleType = EAxleType::Rear;
	WheelRadius = NMWheelDefaults::RadiusCm;
	WheelWidth = NMWheelDefaults::WidthCm;
	bAffectedBySteering = false;
	bAffectedByHandbrake = true;
	bAffectedByEngine = true;
}
