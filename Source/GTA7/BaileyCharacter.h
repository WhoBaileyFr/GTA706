#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BaileyCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class AGTA7Vehicle;
class UAnimMontage;
class AGTA7GameMode;
class UMaterialInstanceDynamic;

UCLASS()
class GTA7_API ABaileyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABaileyCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere)
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* BeanieMesh;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* GlockSlide;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* GlockGrip;

	UPROPERTY(VisibleAnywhere)
	UPointLightComponent* MuzzleLight;

	// Realism pack: sculpted human head + black knit beanie, detailed Glock 19, black low-top sneakers
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* RealHead;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* RealGlock;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* SneakerL;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* SneakerR;

	UPROPERTY()
	UAnimMontage* PistolFireMontage = nullptr;

	UPROPERTY()
	AGTA7Vehicle* NearbyVehicle = nullptr;

	UPROPERTY()
	AGTA7Vehicle* ActiveVehicle = nullptr;

	bool bIsAiming = false;
	int32 MagAmmo = 15;
	int32 ReserveAmmo = 90;
	float FireCooldown = 0.f;
	float MuzzleTimer = 0.f;

	// Weapons / outfits / vitals (shops)
	int32 CurrentWeapon = 0;      // 0 Glock 19, 1 Micro SMG, 2 Carbine Rifle, 3 Tactical Shotgun
	int32 OutfitIndex = 0;
	UPROPERTY() class UAnimSequence* AnimIdle = nullptr;
	UPROPERTY() class UAnimSequence* AnimWalk = nullptr;
	UPROPERTY() class UAnimSequence* AnimRun = nullptr;
	UPROPERTY() class UAnimSequence* AnimJump = nullptr;
	int32 CurrentAnimState = -1;        // 0 Jet-Black 706, 1 Crimson Street, 2 Midnight Leather, 3 Cream & Gold
	bool bWeaponOwned[4] = { true, false, false, false };
	int32 WeaponMag[4] = { 15, 30, 30, 8 };
	int32 WeaponReserve[4] = { 90, 180, 150, 40 };
	float Health = 100.f;
	float Armor = 100.f;

	UPROPERTY()
	UMaterialInstanceDynamic* OutfitMID = nullptr;

	void CycleGunStore(AGTA7GameMode* GM);
	void CycleOutfit(AGTA7GameMode* GM);
	void RestoreVitals();
	void ApplyOutfit();
	FString GetWeaponName() const;
	FString GetOutfitName() const;
	int32 GetWeaponMagSize() const;

private:
	void FireGlock();
	void ReloadGlock();
	void UpdateNearbyVehicle();
	// Lightly smoothed mouse/trackpad look in degrees (see Tick)
	float SmoothedLookYaw = 0.f;
	float SmoothedLookPitch = 0.f;
	// macOS fallback: cursor position tracking when the OS refuses to lock/capture the mouse
	bool bHasLastMousePos = false;
	float LastMouseX = 0.f;
	float LastMouseY = 0.f;
};
