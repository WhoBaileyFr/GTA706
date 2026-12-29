#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LittleMexicoCity.generated.h"

class UStaticMesh;
class USkeletalMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class ABaileyCharacter;
class AGTA7Vehicle;
class AGTA7GameMode;

USTRUCT()
struct FGTA7Pedestrian
{
	GENERATED_BODY()
	UPROPERTY()
	USkeletalMeshComponent* Body = nullptr;
	FVector BasePos = FVector::ZeroVector;
	FVector WalkDir = FVector(1.f, 0.f, 0.f);
	float WalkRange = 2200.f;
	float Speed = 140.f;
	bool bFleeing = false;
	float FleeTimer = 0.f;
	bool bIdle = false; // hometown locals hanging out / chatting (stay put, idle pose)
};

// Interactive storefront zone (marker sits on the sidewalk in front of the door)
USTRUCT()
struct FShopZone
{
	GENERATED_BODY()
	FString Name;
	FString Type; // "Gun", "Clothing", "Garage", "Food", "Health"
	FVector Location = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::White;
};

// Living Neighborhood wildlife / pets (dogs, cats, birds, deer)
USTRUCT()
struct FLivingCreature
{
	GENERATED_BODY()
	UPROPERTY()
	UStaticMeshComponent* Body = nullptr;
	FVector Center = FVector::ZeroVector;
	FVector Dir = FVector(1.f, 0.f, 0.f);
	float Range = 600.f;
	float Speed = 90.f;
	float Phase = 0.f;
	float Radius = 800.f;
	float Height = 0.f;
	float MeshFrontYaw = 90.f; // glTF front (+Z) maps to UE +Y
	int32 Kind = 0; // 0 dog, 1 cat, 2 bird, 3 deer
};

// Radar footprint of one building (world-space center + full size in cm)
USTRUCT()
struct FBuildingFootprint
{
	GENERATED_BODY()
	FVector Location = FVector::ZeroVector;
	FVector2D Size = FVector2D(1000.f, 1000.f);
};

UCLASS()
class GTA7_API ALittleMexicoCity : public AActor
{
	GENERATED_BODY()

public:
	ALittleMexicoCity();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void BuildCity(float BaseZ);
	bool IsSoulCityMap() const { return bSoulCityMap; }
	FVector GetSoulSpawnLocation() const { return SoulSpawnLocation; }
	float GetSoulSpawnYaw() const { return SoulSpawnYaw; }
	void SetMissionBeacon(const FVector& WorldPos, bool bVisible);
	void TriggerPedestriansFlee(const FVector& ShotOrigin);

	// Shops: returns index into ShopZones of the closest zone within Radius, or -1
	int32 FindNearbyShop(const FVector& WorldLoc, float Radius) const;
	// On-foot E press. Returns true if a shop consumed the key.
	bool TryInteractOnFoot(ABaileyCharacter* Bailey, AGTA7GameMode* GM);
	// Driving E press near 706 Garage. Returns true if the garage consumed the key (so the car does not exit).
	bool TryInteractDriving(AGTA7Vehicle* Car, AGTA7GameMode* GM);
	FString GetShopPrompt(int32 ShopIndex, bool bDriving) const;

	static constexpr float ShopRadius = 450.f;
	static constexpr float GarageDriveRadius = 1500.f;

	float CityZ = 1500.f;
	bool bSoulCityMap = false;
	FVector SoulSpawnLocation = FVector::ZeroVector;
	float SoulSpawnYaw = 0.f;

	UPROPERTY()
	UStaticMeshComponent* BeaconPillar = nullptr;

	UPROPERTY()
	TArray<FGTA7Pedestrian> Pedestrians;

	UPROPERTY()
	TArray<FShopZone> ShopZones;

	UPROPERTY()
	TArray<FBuildingFootprint> BuildingFootprints;

	int32 DynamicLightCount = 0;

private:
	bool TraceSoulGround(const FVector& XY, float FromZ, float& OutZ) const;
	bool IsSoulSpotClear(const FVector& FeetLoc, float Radius, float HalfHeight) const;
	void BuildSoulCityPopulation();
	USkeletalMeshComponent* SpawnSoulPedestrian(int32 Index, int32 MeshIdx, const FVector& FeetLoc, const FVector& Dir, float Range, bool bIdle, const FString& Name);
	UStaticMesh* CubeMesh = nullptr;
	UStaticMesh* CylMesh = nullptr;
	UStaticMesh* SphereMesh = nullptr;
	USkeletalMesh* MannyMesh = nullptr;
	USkeletalMesh* QuinnMesh = nullptr;
	UClass* UnarmedAnimClass = nullptr;
	UMaterialInterface* BaseMat = nullptr;
	UMaterialInterface* MatAsphalt = nullptr;
	UMaterialInterface* MatConcrete = nullptr;
	UMaterialInterface* MatBrick = nullptr;
	UMaterialInterface* MatPlaster = nullptr;
	UMaterialInterface* MatGranite = nullptr;
	UMaterialInterface* MatRock = nullptr;

	int32 DetailCounter = 0;

	UStaticMeshComponent* SpawnBox(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bCollide = true, UMaterialInterface* MatOverride = nullptr);
	UStaticMeshComponent* SpawnDetail(const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator, UStaticMesh* Mesh = nullptr);
	void SpawnSignText(const FVector& Loc, const FRotator& Rot, const FString& Text, const FLinearColor& Color, float WorldSize);
	void SpawnStorefront(int32 Index, const FVector& Center, float Width, float Depth, float Height, const FLinearColor& WallCol, const FLinearColor& SignCol, const FString& SignText, float FacingYaw);
	void SpawnDistrictBuilding(int32 Index, const FVector& Center, float Width, float Depth, int32 Stories, const FLinearColor& WallCol, const FLinearColor& AccentCol, const FString& SignText, float FacingYaw, int32 Style);
	void SpawnHeroLight(const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius);
	void SpawnStreetLamp(int32 Index, const FVector& BasePos, float ArmYaw);
	void SpawnCornerStopSign(int32 Index, const FVector& BasePos, float FacingYaw);
	void SpawnTree(int32 Index, const FVector& BasePos);
	void SpawnBoulevardArch(int32 Index, float XPos, const FString& Title);
	void BuildLivingNeighborhood();
	void SpawnHometownLocals();

	void AddShopZone(const FString& Name, const FString& Type, const FVector& FrontMarker, const FLinearColor& Color);

	// ---- Realism pack (imported glTF architecture, roads, props, character heads) ----
	static UStaticMesh* LoadRealismMesh(const TCHAR* Folder, const TCHAR* AssetName);
	UStaticMeshComponent* SpawnRealMesh(UStaticMesh* MeshAsset, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bCastShadow);
	UStaticMesh* PickBuildingMesh(const FString& Name, int32 Index, int32 Style, int32 Stories) const;
	bool PlaceRealBuilding(UStaticMesh* MeshAsset, const FVector& Center, float Width, float Depth, float FacingYaw);
	void SpawnRealRoads();
	void DressPedestrian(USkeletalMeshComponent* Ped, int32 Index);

	UStaticMesh* BldgBrick = nullptr;
	UStaticMesh* BldgStucco = nullptr;
	UStaticMesh* BldgGarage = nullptr;
	UStaticMesh* BldgGunStore = nullptr;
	UStaticMesh* BldgClothing = nullptr;
	UStaticMesh* BldgNightclub = nullptr;
	UStaticMesh* BldgApartments = nullptr;
	UStaticMesh* BldgTower = nullptr;
	UStaticMesh* RoadStraight = nullptr;
	UStaticMesh* RoadCross = nullptr;
	UStaticMesh* RealLamp = nullptr;
	UStaticMesh* NpcHeadMale = nullptr;
	UStaticMesh* NpcHeadFemale = nullptr;
	int32 RealBuildingCount = 0;

	UPROPERTY()
	TArray<FLivingCreature> LivingCreatures;
	float LivingTime = 0.f;
	int32 LivingHouseCount = 0;
};
