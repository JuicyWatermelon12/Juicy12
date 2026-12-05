// BanditBaller

#include "GSMovementSettings.h"

#include "Materials/MaterialInterface.h"

namespace
{
	FGSCameraPreset MakeMovementCameraPreset(const TCHAR* Name, float Arm, float Pivot, float AimArm, float AimFOV, float AimPivot)
	{
		FGSCameraPreset Preset;
		Preset.DisplayName = FText::FromString(Name);
		Preset.ArmLength = Arm;
		Preset.ShoulderOffset = FVector(0.f, 60.f, 60.f);
		Preset.PivotHeight = Pivot;
		Preset.DefaultFOV = 90.f;
		Preset.AimArmLength = AimArm;
		Preset.AimFOV = AimFOV;
		Preset.AimPivotHeight = AimPivot;
		return Preset;
	}
}

UGSMovementSettings::UGSMovementSettings()
{
	// 0 is the camera from before Prompt 61b, aiming included. 1-3: about 1.5x / 2x / 2.5x the distance and 50 / 100 /
	// 150 cm higher; they share one aim view (arm 300, FOV 80) at half their height.
	CameraPresets.Add(MakeMovementCameraPreset(TEXT("Close (before 61b)"), 350.f, 0.f, 180.f, 65.f, 0.f));
	CameraPresets.Add(MakeMovementCameraPreset(TEXT("Medium"), 525.f, 50.f, 300.f, 80.f, 25.f));
	CameraPresets.Add(MakeMovementCameraPreset(TEXT("Far"), 700.f, 100.f, 300.f, 80.f, 50.f));
	CameraPresets.Add(MakeMovementCameraPreset(TEXT("Farthest"), 875.f, 150.f, 300.f, 80.f, 75.f));

	TiltShiftMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/BanditBaller/Materials/M_TiltShift.M_TiltShift")));
}

const FGSCameraPreset& UGSMovementSettings::GetCameraPreset(int32 Index) const
{
	static const FGSCameraPreset Fallback;
	if (CameraPresets.Num() == 0)
	{
		return Fallback;
	}
	return CameraPresets[FMath::Clamp(Index, 0, CameraPresets.Num() - 1)];
}
