#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GTA7Vehicle.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class ABaileyCharacter;

UENUM(BlueprintType)
enum class EGTA7CarStyle : uint8
{
	RidgebackSports,
	BlackCharger,
	StreetSedan,
	PickupTruck,
	CitySUV
};

UCLASS()
class GTA7_API AGTA7Vehicle : public APawn
{
	GENERATED_BODY()

public:
	AGTA7Vehicle();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureStyle(EGTA7CarStyle InStyle, const FLinearColor& PaintColor, const FString& InDisplayName, bool bInTrafficAI);
	void EnterVehicle(ABaileyCharacter* Driver);
	void ExitVehicle();
	float GetSpeedMPH() const { return FMath::Abs(CurrentSpeed) * 0.0223694f; }
	FString GetVehicleName() const { return VehicleDisplayName; }
	bool IsOccupied() const { return CurrentDriver != nullptr; }
	void RepairAndRespray();

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* CollisionBox;

	UPROPERTY(VisibleAnywhere)
	USceneComponent* VisualRoot;

	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere)
	UCameraComponent* Camera;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* SeatedDriverMesh;

	UPROPERTY()
	TArray<UStaticMeshComponent*> Wheels;

	UPROPERTY()
	TArray<UStaticMeshComponent*> BrakeLights;

	UPROPERTY()
	TArray<UStaticMeshComponent*> BodyPaintParts;

	UPROPERTY()
	TArray<UPointLightComponent*> HeadlightGlows;

	UPROPERTY()
	ABaileyCharacter* CurrentDriver = nullptr;

	FString VehicleDisplayName = TEXT("Ridgeback 441");
	EGTA7CarStyle CarStyle = EGTA7CarStyle::RidgebackSports;
	bool bTrafficAI = false;
	float TrafficBaseSpeed = 950.f;
	float MaxSpeed = 3400.f;
	float Acceleration = 1900.f;
	float TurnRate = 115.f;
	float CurrentSpeed = 0.f;
	float CurrentSteer = 0.f;
	float CamYawOffset = 0.f;
	float CamPitch = -14.f;
	int32 CamMode = 0; // 0 = Far Chase, 1 = Close Chase, 2 = Hood
	float IdleOrbitTimer = 0.f;
	bool bHasLastMousePos = false;
	float LastMouseX = 0.f;
	float LastMouseY = 0.f;
	float CityBaseZ = 1500.f;

private:
	UStaticMesh* CubeMesh = nullptr;
	UStaticMesh* CylMesh = nullptr;
	UMaterialInterface* BaseMat = nullptr;
	UStaticMeshComponent* AddPart(const FName& Name, UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color);
	void BuildCarMesh(const FLinearColor& PaintColor);
};
