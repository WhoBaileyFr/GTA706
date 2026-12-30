#include "LittleMexicoCity.h"
#include "BaileyCharacter.h"
#include "GTA7GameMode.h"
#include "GTA7Vehicle.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Animation/AnimInstance.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/Engine.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "CollisionShape.h"

ALittleMexicoCity::ALittleMexicoCity()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("CityRoot"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeF(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeF.Succeeded()) CubeMesh = CubeF.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylF(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylF.Succeeded()) CylMesh = CylF.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphF(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphF.Succeeded()) SphereMesh = SphF.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatF(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatF.Succeeded()) BaseMat = MatF.Object;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MM(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (MM.Succeeded()) MannyMesh = MM.Object;
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> QM(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	if (QM.Succeeded()) QuinnMesh = QM.Object;
	static ConstructorHelpers::FClassFinder<UAnimInstance> ABP(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (ABP.Succeeded()) UnarmedAnimClass = ABP.Class;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MAsph(TEXT("/Game/LittleMexico/Materials/M_AAA_Asphalt.M_AAA_Asphalt"));
	if (MAsph.Succeeded()) MatAsphalt = MAsph.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MConc(TEXT("/Game/LittleMexico/Materials/M_AAA_Concrete.M_AAA_Concrete"));
	if (MConc.Succeeded()) MatConcrete = MConc.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MBrk(TEXT("/Game/LittleMexico/Materials/M_AAA_Brick.M_AAA_Brick"));
	if (MBrk.Succeeded()) MatBrick = MBrk.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MPls(TEXT("/Game/LittleMexico/Materials/M_AAA_Plaster.M_AAA_Plaster"));
	if (MPls.Succeeded()) MatPlaster = MPls.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MGrn(TEXT("/Game/LittleMexico/Materials/M_LM_Granite.M_LM_Granite"));
	if (MGrn.Succeeded()) MatGranite = MGrn.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MRck(TEXT("/Game/LittleMexico/Materials/M_LM_Rock.M_LM_Rock"));
	if (MRck.Succeeded()) MatRock = MRck.Object;

}


// ===================== Realism pack =====================
UStaticMesh* ALittleMexicoCity::LoadRealismMesh(const TCHAR* Folder, const TCHAR* AssetName)
{
	// UE 5.9 Interchange lays imported glTF meshes out slightly differently depending on settings,
	// so probe every layout it is known to produce. Missing assets simply return nullptr (cube fallback).
	const FString F(Folder);
	const FString N(AssetName);
	const FString Candidates[] = {
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/%s/%s/StaticMeshes/%s.%s"), *F, *N, *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/%s/StaticMeshes/%s.%s"), *F, *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/%s/%s.%s"), *F, *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/%s.%s"), *F, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/StaticMeshes/%s.%s"), *F, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/%s/StaticMeshes/%s_0.%s_0"), *F, *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/%s/%s/StaticMeshes/SM_%s.SM_%s"), *F, *N, *N, *N)
	};
	for (const FString& Path : Candidates)
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path))
		{
			return M;
		}
	}
	return nullptr;
}

UStaticMeshComponent* ALittleMexicoCity::SpawnRealMesh(UStaticMesh* MeshAsset, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bCastShadow)
{
	if (!MeshAsset) return nullptr;
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Realism_%d"), DetailCounter++));
	Comp->SetupAttachment(RootComponent);
	Comp->SetStaticMesh(MeshAsset);
	Comp->SetWorldLocation(Loc);
	Comp->SetWorldRotation(Rot);
	Comp->SetWorldScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision); // collision stays on the hidden building shells / city deck
	Comp->SetCastShadow(bCastShadow);
	Comp->RegisterComponent();
	return Comp;
}

UStaticMesh* ALittleMexicoCity::PickBuildingMesh(const FString& Name, int32 Index, int32 Style, int32 Stories) const
{
	if (Name.Contains(TEXT("706 GARAGE")) || Name.Contains(TEXT("TIRE")) || Name.Contains(TEXT("AUTO"))) return BldgGarage ? BldgGarage : BldgBrick;
	if (Name.Contains(TEXT("AMMU"))) return BldgGunStore ? BldgGunStore : BldgBrick;
	if (Name.Contains(TEXT("DRIP")) || Name.Contains(TEXT("SNEAKER"))) return BldgClothing ? BldgClothing : BldgBrick;
	if (Name.Contains(TEXT("NEON LOUNGE")) || Name.Contains(TEXT("CLUB")) || Name.Contains(TEXT("ARCADE")) || Name.Contains(TEXT("CINEMA"))) return BldgNightclub ? BldgNightclub : BldgBrick;
	if (Name.Contains(TEXT("PLAZA TOWER")) || Style == 4 || Stories >= 5) return BldgTower ? BldgTower : BldgApartments;
	if (Style == 1 || Stories >= 3 || Name.Contains(TEXT("APARTMENT")) || Name.Contains(TEXT("LOFTS")) || Name.Contains(TEXT("MOTEL")) || Name.Contains(TEXT("TOWNHOME")) || Name.Contains(TEXT("HOTEL")))
	{
		return BldgApartments ? BldgApartments : BldgBrick;
	}
	if (Style == 2) return BldgGarage ? BldgGarage : BldgBrick; // warehouses: industrial bays
	// Storefronts alternate brick and warm stucco for street variety
	UStaticMesh* A = (Index % 2 == 0) ? BldgStucco : BldgBrick;
	UStaticMesh* B = (Index % 2 == 0) ? BldgBrick : BldgStucco;
	return A ? A : B;
}

bool ALittleMexicoCity::PlaceRealBuilding(UStaticMesh* MeshAsset, const FVector& Center, float Width, float Depth, float FacingYaw)
{
	if (!MeshAsset) return false;
	// Archetypes are authored 15 m (frontage) x 11 m (depth), front facade facing glTF +Z == UE +Y.
	const FBox BB = MeshAsset->GetBoundingBox();
	const FVector Size = BB.GetSize();
	if (Size.X < 100.f || Size.Y < 100.f || Size.Z < 100.f) return false;
	const bool bFrontIsY = Size.Y >= Size.X; // depth axis is the shorter horizontal axis
	const float Frontage = bFrontIsY ? Size.X : Size.Y;
	const float DepthAxis = bFrontIsY ? Size.Y : Size.X;
	const float S = FMath::Clamp(FMath::Min(Width / Frontage, Depth / DepthAxis), 0.6f, 1.4f);
	// Rotate so the front facade looks along FacingYaw (FacingYaw 90 => +Y, -90 => -Y)
	const float MeshFrontYaw = bFrontIsY ? 90.f : 0.f;
	const float Yaw = FacingYaw - MeshFrontYaw;
	// Put the base on the ground and center the footprint on the lot
	const FVector LocalCenter((BB.Min.X + BB.Max.X) * 0.5f, (BB.Min.Y + BB.Max.Y) * 0.5f, BB.Min.Z);
	const FRotator Rot(0.f, Yaw, 0.f);
	const FVector Loc = FVector(Center.X, Center.Y, CityZ) - Rot.RotateVector(LocalCenter * S);
	return SpawnRealMesh(MeshAsset, Loc, Rot, FVector(S), true) != nullptr;
}

void ALittleMexicoCity::SpawnRealRoads()
{
	if (!RoadStraight && !RoadCross) return;
	const float AveY[4] = { -8200.f, -3000.f, 3000.f, 8200.f };
	const float StX[4] = { -8800.f, -5000.f, 5000.f, 8800.f };
	const float CrossY[5] = { -8200.f, -3000.f, 0.f, 3000.f, 8200.f };
	const float Tile = 1200.f;
	const float Clear = 880.f; // keep straight tiles out of the intersection squares
	// Road meshes: asphalt top at local z=0, sidewalks +-8.6 m. Sit just above the old asphalt slabs.
	const float RoadZ = CityZ + 3.5f;
	auto NearCross = [&](float V, const float* Arr, int32 Num, float Radius) -> bool
	{
		for (int32 k = 0; k < Num; ++k)
		{
			if (FMath::Abs(V - Arr[k]) < Radius) return true;
		}
		return false;
	};
	if (RoadStraight)
	{
		// East-west roads: Main Street + 4 avenues (tile runs along local X)
		for (float X = -15600.f; X <= 15600.f; X += Tile)
		{
			if (NearCross(X, StX, 4, Clear + Tile * 0.5f)) continue;
			SpawnRealMesh(RoadStraight, FVector(X, 0.f, RoadZ), FRotator::ZeroRotator, FVector(1.f), false);
			for (int32 a = 0; a < 4; ++a)
			{
				SpawnRealMesh(RoadStraight, FVector(X, AveY[a], RoadZ), FRotator::ZeroRotator, FVector(1.f), false);
			}
		}
		// North-south streets
		for (float Y = -12600.f; Y <= 12600.f; Y += Tile)
		{
			if (NearCross(Y, CrossY, 5, Clear + Tile * 0.5f)) continue;
			for (int32 s = 0; s < 4; ++s)
			{
				SpawnRealMesh(RoadStraight, FVector(StX[s], Y, RoadZ + 0.3f), FRotator(0.f, 90.f, 0.f), FVector(1.f), false);
			}
		}
	}
	if (RoadCross)
	{
		for (int32 s = 0; s < 4; ++s)
		{
			for (int32 c = 0; c < 5; ++c)
			{
				SpawnRealMesh(RoadCross, FVector(StX[s], CrossY[c], RoadZ + 0.6f), FRotator::ZeroRotator, FVector(1.f), false);
			}
		}
	}
}

void ALittleMexicoCity::DressPedestrian(USkeletalMeshComponent* Ped, int32 Index)
{
	if (!Ped) return;
	// Textured street clothes: denim jacket / hoodie / streetwear jersey / dark tones, per pedestrian
	const TCHAR* ClothPaths[] = {
		TEXT("/Game/LittleMexico/Realism/Characters/Textures/T_NPC_DenimJacket.T_NPC_DenimJacket"),
		TEXT("/Game/LittleMexico/Realism/Characters/Textures/T_NPC_Hoodie.T_NPC_Hoodie"),
		TEXT("/Game/LittleMexico/Realism/Characters/Textures/T_NPC_Streetwear.T_NPC_Streetwear"),
		TEXT("/Game/LittleMexico/Realism/Characters/Textures/T_Bailey_JetBlack_Fit.T_Bailey_JetBlack_Fit")
	};
	const FLinearColor ClothCols[] = {
		FLinearColor(0.20f, 0.29f, 0.44f, 1.f),
		FLinearColor(0.27f, 0.28f, 0.31f, 1.f),
		FLinearColor(0.59f, 0.24f, 0.19f, 1.f),
		FLinearColor(0.06f, 0.06f, 0.07f, 1.f),
		FLinearColor(0.45f, 0.40f, 0.30f, 1.f),
		FLinearColor(0.16f, 0.26f, 0.18f, 1.f)
	};
	UTexture* ClothTex = LoadObject<UTexture>(nullptr, ClothPaths[Index % UE_ARRAY_COUNT(ClothPaths)]);
	UMaterialInterface* ClothBase = BaseMat;
	if (ClothTex)
	{
		if (UMaterialInterface* TM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LittleMexico/Realism/Characters/M_LM_ClothTextured.M_LM_ClothTextured")))
		{
			ClothBase = TM;
		}
	}
	if (ClothBase)
	{
		UMaterialInstanceDynamic* CM = UMaterialInstanceDynamic::Create(ClothBase, this);
		CM->SetVectorParameterValue(TEXT("Color"), ClothCols[Index % UE_ARRAY_COUNT(ClothCols)]);
		if (ClothTex && ClothBase != BaseMat) CM->SetTextureParameterValue(TEXT("ClothTex"), ClothTex);
		for (int32 m = 0; m < Ped->GetNumMaterials(); ++m) Ped->SetMaterial(m, CM);
	}

	// Real human head (face, skin, hair) covering the mannequin head
	const bool bFemale = (Index % 2 == 1);
	UStaticMesh* HeadMesh = bFemale ? (NpcHeadFemale ? NpcHeadFemale : NpcHeadMale) : (NpcHeadMale ? NpcHeadMale : NpcHeadFemale);
	if (!HeadMesh) return;
	if (!Ped->DoesSocketExist(TEXT("head"))) return;
	UStaticMeshComponent* Head = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("PedHead_%d"), Index));
	Head->SetStaticMesh(HeadMesh);
	Head->SetupAttachment(Ped, TEXT("head"));
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Head->SetCastShadow(false);
	// Mannequin head bone: +X runs up the skull. glTF Y-up imports as UE +Z up, face glTF +Z -> UE +Y.
	Head->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Head->SetRelativeLocation(FVector(-4.f, 0.f, 0.f));
	Head->SetRelativeScale3D(FVector(1.12f));
	Head->RegisterComponent();
}
// =================== end Realism pack ===================

void ALittleMexicoCity::BeginPlay()
{
	Super::BeginPlay();
}

UStaticMeshComponent* ALittleMexicoCity::SpawnBox(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bCollide, UMaterialInterface* MatOverride)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(RootComponent);
	if (CubeMesh) Comp->SetStaticMesh(CubeMesh);
	Comp->SetWorldLocation(Loc);
	Comp->SetWorldScale3D(Scale);
	Comp->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (bCollide) Comp->SetCollisionProfileName(TEXT("BlockAll"));
	Comp->SetCastShadow(bCollide);
	Comp->RegisterComponent();
	if (MatOverride)
	{
		Comp->SetMaterial(0, MatOverride);
	}
	else if (BaseMat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Comp->SetMaterial(0, MID);
	}
	return Comp;
}


UStaticMeshComponent* ALittleMexicoCity::SpawnDetail(const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot, UStaticMesh* Mesh)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Detail_%d"), DetailCounter++));
	Comp->SetupAttachment(RootComponent);
	UStaticMesh* UseMesh = Mesh ? Mesh : CubeMesh;
	if (UseMesh) Comp->SetStaticMesh(UseMesh);
	Comp->SetWorldLocation(Loc);
	Comp->SetWorldRotation(Rot);
	Comp->SetWorldScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	Comp->RegisterComponent();
	if (BaseMat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Comp->SetMaterial(0, MID);
	}
	return Comp;
}

void ALittleMexicoCity::SpawnSignText(const FVector& Loc, const FRotator& Rot, const FString& Text, const FLinearColor& Color, float WorldSize)
{
	UTextRenderComponent* Txt = NewObject<UTextRenderComponent>(this, *FString::Printf(TEXT("DetailTxt_%d"), DetailCounter++));
	Txt->SetupAttachment(RootComponent);
	Txt->SetWorldLocation(Loc);
	Txt->SetWorldRotation(Rot);
	Txt->SetHorizontalAlignment(EHTA_Center);
	Txt->SetVerticalAlignment(EVRTA_TextCenter);
	Txt->SetWorldSize(WorldSize);
	Txt->SetText(FText::FromString(Text));
	Txt->SetTextRenderColor(Color.ToFColor(true));
	Txt->SetCastShadow(false);
	Txt->RegisterComponent();
}

void ALittleMexicoCity::SpawnHeroLight(const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius)
{
	if (DynamicLightCount >= 8) return; // MacBook Neo Cool-Run budget
	UPointLightComponent* Glow = NewObject<UPointLightComponent>(this, *FString::Printf(TEXT("HeroLight_%d"), DynamicLightCount));
	Glow->SetupAttachment(RootComponent);
	Glow->SetWorldLocation(Loc);
	Glow->SetLightColor(Color);
	Glow->SetIntensity(Intensity);
	Glow->SetAttenuationRadius(Radius);
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
	DynamicLightCount++;
}

void ALittleMexicoCity::AddShopZone(const FString& Name, const FString& Type, const FVector& FrontMarker, const FLinearColor& Color)
{
	FShopZone Z;
	Z.Name = Name;
	Z.Type = Type;
	Z.Location = FrontMarker;
	Z.Color = Color;
	ShopZones.Add(Z);

	// Flat emissive-bright marker pad on the sidewalk (no light component)
	SpawnDetail(FVector(FrontMarker.X, FrontMarker.Y, CityZ + 22.f), FVector(1.6f, 1.6f, 0.04f), Color);
}

void ALittleMexicoCity::SpawnStreetLamp(int32 Index, const FVector& BasePos, float ArmYaw)
{
	if (RealLamp)
	{
		// Cobra-head lamp; its arm reaches along local +Z (glTF) == UE +Y, so rotate to ArmYaw
		SpawnRealMesh(RealLamp, FVector(BasePos.X, BasePos.Y, CityZ + 20.f), FRotator(0.f, ArmYaw - 90.f, 0.f), FVector(1.f), false);
		return;
	}
	const FLinearColor IronCol(0.07f, 0.075f, 0.085f, 1.f);
	const FLinearColor BulbCol(1.0f, 0.82f, 0.48f, 1.f);
	UStaticMeshComponent* Pole = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("LampPole_%d"), Index));
	Pole->SetupAttachment(RootComponent);
	if (CylMesh) Pole->SetStaticMesh(CylMesh);
	Pole->SetWorldLocation(FVector(BasePos.X, BasePos.Y, CityZ + 290.f));
	Pole->SetWorldScale3D(FVector(0.14f, 0.14f, 5.8f));
	Pole->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pole->SetCastShadow(false);
	Pole->RegisterComponent();
	if (BaseMat)
	{
		UMaterialInstanceDynamic* IM = UMaterialInstanceDynamic::Create(BaseMat, this);
		IM->SetVectorParameterValue(TEXT("Color"), IronCol);
		Pole->SetMaterial(0, IM);
	}

	FVector ArmDir = FRotator(0.f, ArmYaw, 0.f).Vector();
	FVector BulbPos = FVector(BasePos.X, BasePos.Y, CityZ + 565.f) + ArmDir * 95.f;
	SpawnBox(*FString::Printf(TEXT("LampArm_%d"), Index),
		FVector(BasePos.X, BasePos.Y, CityZ + 575.f) + ArmDir * 48.f,
		FVector(0.95f, 0.10f, 0.10f), IronCol, false)->SetWorldRotation(FRotator(0.f, ArmYaw, 0.f));
	SpawnBox(*FString::Printf(TEXT("LampBulb_%d"), Index),
		BulbPos, FVector(0.32f, 0.22f, 0.14f), BulbCol, false);

}

void ALittleMexicoCity::SpawnCornerStopSign(int32 Index, const FVector& BasePos, float FacingYaw)
{
	// Strictly on sidewalk corner curb — NEVER on asphalt!
	SpawnBox(*FString::Printf(TEXT("StopPole_%d"), Index),
		FVector(BasePos.X, BasePos.Y, CityZ + 125.f), FVector(0.08f, 0.08f, 2.5f),
		FLinearColor(0.55f, 0.57f, 0.60f, 1.f), false);
	UStaticMeshComponent* Plate = SpawnBox(*FString::Printf(TEXT("StopPlate_%d"), Index),
		FVector(BasePos.X, BasePos.Y, CityZ + 245.f), FVector(0.05f, 0.72f, 0.72f),
		FLinearColor(0.82f, 0.09f, 0.08f, 1.f), false);
	Plate->SetWorldRotation(FRotator(0.f, FacingYaw, 0.f));
}

void ALittleMexicoCity::SpawnBoulevardArch(int32 Index, float XPos, const FString& Title)
{
	const FLinearColor Steel(0.06f, 0.065f, 0.075f, 1.f);
	const FLinearColor Gold(0.98f, 0.74f, 0.18f, 1.f);
	SpawnBox(*FString::Printf(TEXT("ArchL_%d"), Index), FVector(XPos, -840.f, CityZ + 380.f), FVector(0.35f, 0.35f, 7.6f), Steel, false);
	SpawnBox(*FString::Printf(TEXT("ArchR_%d"), Index), FVector(XPos,  840.f, CityZ + 380.f), FVector(0.35f, 0.35f, 7.6f), Steel, false);
	SpawnBox(*FString::Printf(TEXT("ArchBar_%d"), Index), FVector(XPos, 0.f, CityZ + 740.f), FVector(0.42f, 17.5f, 1.05f), Steel, false);

	UTextRenderComponent* Txt = NewObject<UTextRenderComponent>(this, *FString::Printf(TEXT("ArchTxt_%d"), Index));
	Txt->SetupAttachment(RootComponent);
	Txt->SetWorldLocation(FVector(XPos - 26.f, 0.f, CityZ + 740.f));
	Txt->SetWorldRotation(FRotator(0.f, 180.f, 0.f));
	Txt->SetHorizontalAlignment(EHTA_Center);
	Txt->SetVerticalAlignment(EVRTA_TextCenter);
	Txt->SetWorldSize(64.f);
	Txt->SetText(FText::FromString(Title));
	Txt->SetTextRenderColor(Gold.ToFColor(true));
	Txt->RegisterComponent();
}

void ALittleMexicoCity::SpawnTree(int32 Index, const FVector& BasePos)
{
	// Keep trees off parked cars & Bailey spawn zone
	for (TActorIterator<AGTA7Vehicle> VIt(GetWorld()); VIt; ++VIt)
	{
		if (FVector::Dist2D(VIt->GetActorLocation(), BasePos) < 520.f) return;
	}
	if (FVector::Dist2D(FVector(-2780.f, 880.f, 0.f), BasePos) < 600.f) return;
	bool bSpruce = (Index % 2 == 0);
	const TCHAR* Paths[3] = {
		bSpruce ? TEXT("/Game/LittleMexico/CleanModels/spruce/spruce/StaticMeshes/trunk_lod1.trunk_lod1")
		        : TEXT("/Game/LittleMexico/CleanModels/plane_tree/plane-tree/StaticMeshes/trunk_lod1.trunk_lod1"),
		bSpruce ? TEXT("/Game/LittleMexico/CleanModels/spruce/spruce/StaticMeshes/branches_lod1.branches_lod1")
		        : TEXT("/Game/LittleMexico/CleanModels/plane_tree/plane-tree/StaticMeshes/branches_lod1.branches_lod1"),
		bSpruce ? TEXT("/Game/LittleMexico/CleanModels/spruce/spruce/StaticMeshes/needles_lod1.needles_lod1")
		        : TEXT("/Game/LittleMexico/CleanModels/plane_tree/plane-tree/StaticMeshes/leaves_lod1.leaves_lod1")
	};
	const FLinearColor Cols[3] = {
		FLinearColor(0.20f, 0.13f, 0.08f, 1.f),
		FLinearColor(0.18f, 0.12f, 0.07f, 1.f),
		bSpruce ? FLinearColor(0.06f, 0.16f, 0.07f, 1.f) : FLinearColor(0.12f, 0.26f, 0.09f, 1.f)
	};

	for (int32 p = 0; p < 3; ++p)
	{
		UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Paths[p]);
		if (!SM) continue;
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("RealTree_%d_%d"), Index, p));
		Comp->SetupAttachment(RootComponent);
		Comp->SetStaticMesh(SM);
		Comp->SetWorldLocation(FVector(BasePos.X, BasePos.Y, CityZ + 10.f));
		Comp->SetWorldScale3D(FVector(0.85f));
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(false);
		Comp->RegisterComponent();
		if (BaseMat)
		{
			UMaterialInstanceDynamic* TM = UMaterialInstanceDynamic::Create(BaseMat, this);
			TM->SetVectorParameterValue(TEXT("Color"), Cols[p]);
			Comp->SetMaterial(0, TM);
		}
	}
}


void ALittleMexicoCity::SpawnStorefront(int32 Index, const FVector& Center, float Width, float Depth, float Height, const FLinearColor& WallCol, const FLinearColor& SignCol, const FString& SignText, float FacingYaw)
{
	UMaterialInterface* WallMat = (Index % 3 == 0) ? MatBrick : ((Index % 3 == 1) ? MatPlaster : MatGranite);

	// 1. Main solid building shell (the ONLY shadow caster of this building) - kept as the collision hull
	UStaticMeshComponent* Shell = SpawnBox(*FString::Printf(TEXT("Bldg_%d"), Index),
		FVector(Center.X, Center.Y, CityZ + Height * 50.f),
		FVector(Width / 100.f, Depth / 100.f, Height),
		WallCol, true, WallMat);

	// Realism pack: swap the stretched cube visuals for a real architectural glTF building
	{
		const int32 StyleHint = (Height >= 12.f) ? 4 : 0;
		UStaticMesh* RealMesh = PickBuildingMesh(FString(SignText), Index, StyleHint, (Height >= 12.f) ? 5 : 2);
		if (PlaceRealBuilding(RealMesh, Center, Width, Depth, FacingYaw))
		{
			++RealBuildingCount;
			if (Shell) Shell->SetVisibility(false);
			FBuildingFootprint RFP;
			RFP.Location = FVector(Center.X, Center.Y, CityZ);
			RFP.Size = FVector2D(Width, Depth);
			BuildingFootprints.Add(RFP);
			return; // the glTF carries its own windows, awnings, cornice and roof detail
		}
	}

	const FRotator Rot(0.f, FacingYaw, 0.f);
	const FVector Fwd = Rot.Vector();
	const FVector FrontPos = Center + Fwd * (Depth * 0.5f + 6.f);
	const bool bAlongY = FMath::Abs(Fwd.Y) > 0.5f;

	// 2. Cornice roof ledge
	SpawnDetail(FVector(Center.X, Center.Y, CityZ + Height * 100.f + 22.f),
		FVector(Width / 100.f + 0.42f, Depth / 100.f + 0.42f, 0.44f),
		FLinearColor(0.14f, 0.12f, 0.11f, 1.f));

	// 3. Combined facade band: ground-floor glowing storefront glass + upper-story window strip
	//    (one component keeps the MacBook Neo component budget lean)
	SpawnDetail(FVector(FrontPos.X, FrontPos.Y, CityZ + Height * 50.f + 40.f),
		bAlongY ? FVector(0.14f, (Width * 0.80f) / 100.f, FMath::Max(2.6f, Height * 0.72f))
		        : FVector((Width * 0.80f) / 100.f, 0.14f, FMath::Max(2.6f, Height * 0.72f)),
		FLinearColor(0.10f, 0.12f, 0.17f, 1.f), Rot);

	// 4. Awning (or rooftop HVAC for tall landmarks)
	if (Height >= 12.f)
	{
		SpawnDetail(FVector(Center.X + 180.f, Center.Y - 120.f, CityZ + Height * 100.f + 95.f),
			FVector(2.6f, 2.0f, 1.4f), FLinearColor(0.32f, 0.34f, 0.36f, 1.f));
	}
	else
	{
		SpawnDetail(FVector(FrontPos.X, FrontPos.Y, CityZ + 335.f) + Fwd * 58.f,
			bAlongY ? FVector(1.35f, (Width * 0.80f) / 100.f, 0.18f)
			        : FVector((Width * 0.80f) / 100.f, 1.35f, 0.18f),
			SignCol, FRotator(bAlongY ? -15.f : 0.f, FacingYaw, bAlongY ? 0.f : 15.f));
	}

	// 5. Neon / painted signboard
	SpawnDetail(FVector(FrontPos.X, FrontPos.Y, CityZ + 435.f) + Fwd * 18.f,
		bAlongY ? FVector(0.22f, (Width * 0.68f) / 100.f, 0.96f)
		        : FVector((Width * 0.68f) / 100.f, 0.22f, 0.96f),
		FLinearColor(0.03f, 0.035f, 0.045f, 1.f), Rot);

	const float TextSize = FMath::Clamp(760.f / FMath::Max(6.f, (float)SignText.Len()), 30.f, 54.f);
	SpawnSignText(FVector(FrontPos.X, FrontPos.Y, CityZ + 435.f) + Fwd * 32.f, Rot, SignText, SignCol, TextSize);

	FBuildingFootprint FP;
	FP.Location = FVector(Center.X, Center.Y, CityZ);
	FP.Size = bAlongY ? FVector2D(Width, Depth) : FVector2D(Depth, Width);
	BuildingFootprints.Add(FP);
}

void ALittleMexicoCity::SpawnDistrictBuilding(int32 Index, const FVector& Center, float Width, float Depth, int32 Stories, const FLinearColor& WallCol, const FLinearColor& AccentCol, const FString& SignText, float FacingYaw, int32 Style)
{
	// Stories 1..5 -> real-world heights (ground floor taller for retail)
	const float StoryH[6] = { 4.2f, 4.2f, 7.4f, 10.6f, 13.8f, 17.2f };
	const int32 S = FMath::Clamp(Stories, 1, 5);
	const float Height = StoryH[S];
	UMaterialInterface* WallMat = (Index % 3 == 0) ? MatBrick : ((Index % 3 == 1) ? MatPlaster : MatGranite);
	if (Style == 2) WallMat = MatConcrete; // warehouses: poured concrete

	// 1. Main shell (kept as the collision hull)
	UStaticMeshComponent* Shell = SpawnBox(*FString::Printf(TEXT("DistBldg_%d"), Index),
		FVector(Center.X, Center.Y, CityZ + Height * 50.f),
		FVector(Width / 100.f, Depth / 100.f, Height),
		WallCol, true, WallMat);

	// Realism pack: real architectural glTF building matched to this lot's shop / landmark type
	{
		UStaticMesh* RealMesh = PickBuildingMesh(FString(SignText), Index, Style, S);
		if (PlaceRealBuilding(RealMesh, Center, Width, Depth, FacingYaw))
		{
			++RealBuildingCount;
			if (Shell) Shell->SetVisibility(false);
			FBuildingFootprint RFP;
			RFP.Location = FVector(Center.X, Center.Y, CityZ);
			RFP.Size = (FMath::Abs(FRotator(0.f, FacingYaw, 0.f).Vector().Y) > 0.5f) ? FVector2D(Width, Depth) : FVector2D(Depth, Width);
			BuildingFootprints.Add(RFP);
			return;
		}
	}

	const FRotator Rot(0.f, FacingYaw, 0.f);
	const FVector Fwd = Rot.Vector();
	const FVector FrontPos = Center + Fwd * (Depth * 0.5f + 6.f);
	const bool bAlongY = FMath::Abs(Fwd.Y) > 0.5f;
	const float RoofZ = CityZ + Height * 100.f;

	// 2. Cornice / parapet
	SpawnDetail(FVector(Center.X, Center.Y, RoofZ + 20.f),
		FVector(Width / 100.f + 0.36f, Depth / 100.f + 0.36f, 0.40f),
		(Style == 1) ? FLinearColor(0.78f, 0.74f, 0.66f, 1.f) : FLinearColor(0.14f, 0.12f, 0.11f, 1.f));

	// 3. Facade: glowing retail glass for shops, framed window grid band for apartments / warehouses
	FLinearColor FacadeCol = FLinearColor(0.10f, 0.12f, 0.17f, 1.f);
	if (Style == 1) FacadeCol = FLinearColor(0.62f, 0.52f, 0.36f, 1.f);      // warm apartment windows
	if (Style == 2) FacadeCol = FLinearColor(0.20f, 0.22f, 0.25f, 1.f);      // industrial clerestory
	if (Style == 4) FacadeCol = FLinearColor(0.16f, 0.30f, 0.42f, 1.f);      // tower curtain glass
	SpawnDetail(FVector(FrontPos.X, FrontPos.Y, CityZ + Height * 50.f + 30.f),
		bAlongY ? FVector(0.14f, (Width * 0.82f) / 100.f, FMath::Max(2.4f, Height * 0.74f))
		        : FVector((Width * 0.82f) / 100.f, 0.14f, FMath::Max(2.4f, Height * 0.74f)),
		FacadeCol, Rot);

	// 4. Style piece: awning / water tower / roll-up door / gas canopy / rooftop HVAC
	if (Style == 1)
	{
		// Rooftop wooden water tower on legs
		SpawnDetail(FVector(Center.X - Width * 0.22f, Center.Y + Depth * 0.15f, RoofZ + 230.f),
			FVector(1.7f, 1.7f, 3.0f), FLinearColor(0.36f, 0.22f, 0.12f, 1.f), FRotator::ZeroRotator, CylMesh);
	}
	else if (Style == 2)
	{
		// Warehouse roll-up loading door
		SpawnDetail(FrontPos + FVector(0.f, 0.f, CityZ + 190.f) - FVector(0.f, 0.f, FrontPos.Z),
			bAlongY ? FVector(0.16f, 4.2f, 3.6f) : FVector(4.2f, 0.16f, 3.6f),
			FLinearColor(0.42f, 0.44f, 0.46f, 1.f), Rot);
	}
	else if (Style == 3)
	{
		// Gas station canopy over the forecourt
		SpawnDetail(FVector(FrontPos.X, FrontPos.Y, CityZ + 470.f) + Fwd * 520.f,
			bAlongY ? FVector(9.0f, (Width * 0.95f) / 100.f, 0.55f) : FVector((Width * 0.95f) / 100.f, 9.0f, 0.55f),
			AccentCol);
	}
	else if (Style == 4)
	{
		SpawnDetail(FVector(Center.X, Center.Y, RoofZ + 120.f),
			FVector(3.2f, 2.4f, 1.8f), FLinearColor(0.32f, 0.34f, 0.36f, 1.f));
	}
	else
	{
		SpawnDetail(FVector(FrontPos.X, FrontPos.Y, CityZ + 335.f) + Fwd * 58.f,
			bAlongY ? FVector(1.35f, (Width * 0.80f) / 100.f, 0.18f)
			        : FVector((Width * 0.80f) / 100.f, 1.35f, 0.18f),
			AccentCol, FRotator(bAlongY ? -15.f : 0.f, FacingYaw, bAlongY ? 0.f : 15.f));
	}

	// 5. Signboard
	const float SignZ = (Style == 3) ? CityZ + 470.f : CityZ + 435.f;
	const FVector SignBase = (Style == 3) ? (FVector(FrontPos.X, FrontPos.Y, SignZ) + Fwd * 520.f) : (FVector(FrontPos.X, FrontPos.Y, SignZ) + Fwd * 18.f);
	SpawnDetail(SignBase,
		bAlongY ? FVector(0.22f, (Width * 0.70f) / 100.f, 0.96f) : FVector((Width * 0.70f) / 100.f, 0.22f, 0.96f),
		FLinearColor(0.03f, 0.035f, 0.045f, 1.f), Rot);
	const float TextSize = FMath::Clamp(760.f / FMath::Max(6.f, (float)SignText.Len()), 28.f, 54.f);
	SpawnSignText(SignBase + Fwd * 14.f, Rot, SignText, AccentCol, TextSize);

	FBuildingFootprint FP;
	FP.Location = FVector(Center.X, Center.Y, CityZ);
	FP.Size = bAlongY ? FVector2D(Width, Depth) : FVector2D(Depth, Width);
	BuildingFootprints.Add(FP);
}

// =====================================================================
//  SOUL: CITY  (/Game/SoulCity/Maps/LV_Soul_Slum)
//  Inside Epic's artist-built Soul: City map none of the procedural
//  placeholder city (deck, roads, buildings, poles, trees, sky, sun, fog,
//  post-process, living neighborhood, clutter) is spawned, so the real
//  environment, lighting and atmosphere stay completely untouched.
//  Only the story cast is placed: Malik, the red Ridgeback 441 and a handful
//  of walking Mixamo locals, all snapped onto the real street surface.
// =====================================================================
bool ALittleMexicoCity::TraceSoulGround(const FVector& XY, float FromZ, float& OutZ) const
{
	UWorld* W = GetWorld();
	if (!W) return false;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(SoulGround), true);
	Q.AddIgnoredActor(this);
	const FVector Start(XY.X, XY.Y, FromZ);
	const FVector End(XY.X, XY.Y, FromZ - 20000.f);
	FHitResult Hit;
	if (W->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Q) && Hit.bBlockingHit && !Hit.bStartPenetrating)
	{
		OutZ = Hit.ImpactPoint.Z;
		return true;
	}
	if (W->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Q) && Hit.bBlockingHit && !Hit.bStartPenetrating)
	{
		OutZ = Hit.ImpactPoint.Z;
		return true;
	}
	return false;
}

bool ALittleMexicoCity::IsSoulSpotClear(const FVector& FeetLoc, float Radius, float HalfHeight) const
{
	UWorld* W = GetWorld();
	if (!W) return false;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(SoulClear), false);
	Q.AddIgnoredActor(this);
	const FVector Center = FeetLoc + FVector(0.f, 0.f, HalfHeight + 8.f);
	return !W->OverlapBlockingTestByChannel(Center, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight), Q);
}

USkeletalMeshComponent* ALittleMexicoCity::SpawnSoulPedestrian(int32 Index, int32 MeshIdx, const FVector& FeetLoc, const FVector& Dir, float Range, bool bIdle, const FString& Name)
{
	const TCHAR* MixamoPaths[3] = {
		TEXT("/Game/LittleMexico/Mixamo/Ch33_nonPBR/Ch33_nonPBR.Ch33_nonPBR"),
		TEXT("/Game/LittleMexico/Mixamo/Ch37_nonPBR/Ch37_nonPBR.Ch37_nonPBR"),
		TEXT("/Game/LittleMexico/Mixamo/Ch28_nonPBR/Ch28_nonPBR.Ch28_nonPBR")
	};
	const TCHAR* MixamoKeys[3] = { TEXT("Ch33"), TEXT("Ch37"), TEXT("Ch28") };
	const int32 M = MeshIdx % 3;
	USkeletalMesh* MixMesh = LoadObject<USkeletalMesh>(nullptr, MixamoPaths[M]);
	USkeletalMesh* UseMesh = MixMesh ? MixMesh : (MannyMesh ? MannyMesh : QuinnMesh);
	if (!UseMesh) return nullptr;

	USkeletalMeshComponent* Ped = NewObject<USkeletalMeshComponent>(this, *Name);
	Ped->SetupAttachment(RootComponent);
	Ped->SetSkeletalMesh(UseMesh);
	if (MixMesh) Ped->EmptyOverrideMaterials(); // keep the full-color Mixamo textures
	Ped->SetWorldLocation(FeetLoc);
	const FVector FlatDir = Dir.GetSafeNormal2D();
	// Idle characters face along Dir; walking Mixamo meshes face +Y, so offset by -90
	const float FaceYaw = bIdle ? FlatDir.Rotation().Yaw : (FlatDir.Rotation().Yaw - 90.f);
	Ped->SetWorldRotation(FRotator(0.f, FaceYaw, 0.f));
	Ped->SetWorldScale3D(FVector(0.98f));
	Ped->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ped->SetCastShadow(true);
	Ped->RegisterComponent();

	if (MixMesh)
	{
		const FString AnimPath = bIdle
			? FString::Printf(TEXT("/Game/LittleMexico/Mixamo/Anims/%s/Idle.Idle"), MixamoKeys[M])
			: FString::Printf(TEXT("/Game/LittleMexico/Mixamo/Anims/%s/Walking.Walking"), MixamoKeys[M]);
		if (UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *AnimPath))
		{
			Ped->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			Ped->PlayAnimation(A, true);
			Ped->TickAnimation(0.17f * (Index + 1), false);
			Ped->RefreshBoneTransforms();
		}
	}

	FGTA7Pedestrian Info;
	Info.Body = Ped;
	Info.BasePos = FeetLoc;
	Info.WalkDir = FlatDir.IsNearlyZero() ? FVector(1.f, 0.f, 0.f) : FlatDir;
	Info.WalkRange = Range;
	Info.Speed = 95.f + (float)((Index * 7) % 31);
	Info.bIdle = bIdle;
	Pedestrians.Add(Info);
	return Ped;
}

void ALittleMexicoCity::BuildSoulCityPopulation()
{
	UWorld* W = GetWorld();
	if (!W) return;
	Pedestrians.Empty();
	ShopZones.Empty();
	BuildingFootprints.Empty();

	// Subtle cinematic grade for Soul: City only (post-process, no new content, no extra lights).
	// Slightly warmer white balance, a touch more contrast and saturation, gentle vignette, and a
	// small exposure lift so the streets read richer instead of flat blue-gray.
	{
		UPostProcessComponent* PP = NewObject<UPostProcessComponent>(this, TEXT("SoulCityCinematicPP"));
		PP->SetupAttachment(RootComponent);
		PP->bUnbound = true;
		PP->Priority = 100.f; // win over the map's own post-process volumes
		PP->Settings.bOverride_WhiteTemp = true;
		PP->Settings.WhiteTemp = 6200.f;
		PP->Settings.bOverride_ColorContrast = true;
		PP->Settings.ColorContrast = FVector4(1.06f, 1.06f, 1.06f, 1.0f);
		PP->Settings.bOverride_ColorSaturation = true;
		PP->Settings.ColorSaturation = FVector4(1.08f, 1.06f, 1.02f, 1.0f);
		PP->Settings.bOverride_ColorGain = true;
		// Brighten the dark alleys: lift gain and gamma so Bailey and the street read clearly.
		PP->Settings.ColorGain = FVector4(1.55f, 1.48f, 1.38f, 1.0f);
		PP->Settings.bOverride_ColorGamma = true;
		PP->Settings.ColorGamma = FVector4(1.14f, 1.12f, 1.09f, 1.0f);
		PP->Settings.bOverride_VignetteIntensity = true;
		PP->Settings.VignetteIntensity = 0.22f;
		PP->Settings.bOverride_BloomIntensity = true;
		PP->Settings.BloomIntensity = 0.45f;
		PP->Settings.bOverride_AutoExposureBias = true;
		PP->Settings.AutoExposureBias = 0.35f;
		PP->Settings.bOverride_FilmToe = true;
		PP->Settings.FilmToe = 0.28f;
		PP->Settings.bOverride_ColorOffset = true;
		PP->Settings.ColorOffset = FVector4(0.014f, 0.012f, 0.011f, 0.0f);
		PP->Settings.bOverride_FilmGrainIntensity = true;
		PP->Settings.FilmGrainIntensity = 0.0f;
		PP->RegisterComponent();
	}

	// Thin out heavy ground fog so the street isn't choked in gray smoke.
	for (TActorIterator<AExponentialHeightFog> It(W); It; ++It)
	{
		if (UExponentialHeightFogComponent* FC = It->GetComponent())
		{
			const float NewDensity = FMath::Min(FC->FogDensity * 0.45f, 0.015f);
			UE_LOG(LogTemp, Log, TEXT("SoulCity: fog %s density %.4f -> %.4f"), *It->GetName(), FC->FogDensity, NewDensity);
			FC->SetFogDensity(NewDensity);
		}
	}
	// Gently raise very dim sun / sky fill without washing out highlights.
	for (TActorIterator<ADirectionalLight> It(W); It; ++It)
	{
		if (UDirectionalLightComponent* DC = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
		{
			UE_LOG(LogTemp, Log, TEXT("SoulCity: sun %s intensity %.2f"), *It->GetName(), DC->Intensity);
			if (DC->Intensity < 2.5f) DC->SetIntensity(2.5f);
		}
	}
	for (TActorIterator<ASkyLight> It(W); It; ++It)
	{
		if (USkyLightComponent* SC = It->GetLightComponent())
		{
			UE_LOG(LogTemp, Log, TEXT("SoulCity: skylight %s intensity %.2f"), *It->GetName(), SC->Intensity);
			if (SC->Intensity < 2.6f) SC->SetIntensity(2.6f);
		}
	}

	// 1. Bailey starts on the map's own PlayerStart, snapped down onto the real street surface.
	FVector StartLoc(-3088.7f, 568.6f, 122.7f); // LV_Soul_Slum PlayerStart_1 (fallback if the actor is missing)
	float StartYaw = 0.f;
	TActorIterator<APlayerStart> StartIt(W);
	if (StartIt)
	{
		StartLoc = StartIt->GetActorLocation();
		StartYaw = StartIt->GetActorRotation().Yaw;
	}
	float GroundZ = StartLoc.Z - 92.f;
	if (!TraceSoulGround(StartLoc, StartLoc.Z + 60.f, GroundZ))
	{
		TraceSoulGround(StartLoc, StartLoc.Z + 3000.f, GroundZ);
	}
	SoulSpawnLocation = FVector(StartLoc.X, StartLoc.Y, GroundZ + 92.5f + 3.f);
	SoulSpawnYaw = StartYaw;
	CityZ = GroundZ;
	UE_LOG(LogTemp, Log, TEXT("SoulCity: PlayerStart %s ground %.1f -> Bailey spawn %s yaw %.1f"), *StartLoc.ToString(), GroundZ, *SoulSpawnLocation.ToString(), StartYaw);

	const FVector Fwd = FRotator(0.f, StartYaw, 0.f).Vector();
	const FVector Right = FRotator(0.f, StartYaw + 90.f, 0.f).Vector();
	const FVector Base(StartLoc.X, StartLoc.Y, 0.f);

	// Grounded, collision-free standing spot near an offset from the PlayerStart (same street level only)
	auto FindSpot = [&](const FVector& Desired, float Radius, float HalfH, FVector& OutFeet) -> bool
	{
		const FVector Nudges[] = { FVector::ZeroVector, Right * 80.f, Right * -80.f, Fwd * 120.f, Fwd * -120.f, Right * 160.f, Right * -160.f, Fwd * 240.f, Fwd * -240.f };
		for (const FVector& N : Nudges)
		{
			const FVector P = Desired + N;
			float GZ = 0.f;
			if (!TraceSoulGround(P, GroundZ + 95.f, GZ)) continue;
			if (FMath::Abs(GZ - GroundZ) > 65.f) continue;
			const FVector Feet(P.X, P.Y, GZ);
			if (!IsSoulSpotClear(Feet, Radius, HalfH)) continue;
			OutFeet = Feet;
			return true;
		}
		return false;
	};

	// 2. Malik waiting just ahead of Bailey
	{
		FVector Feet;
		if (FindSpot(Base + Fwd * 330.f + Right * 150.f, 40.f, 88.f, Feet))
		{
			const FVector ToBailey = (Base - FVector(Feet.X, Feet.Y, 0.f)).GetSafeNormal2D();
			SpawnSoulPedestrian(0, 1, Feet + FVector(0.f, 0.f, 1.f), ToBailey, 0.f, true, TEXT("Malik_SoulCity"));
			UE_LOG(LogTemp, Log, TEXT("SoulCity: Malik at %s"), *Feet.ToString());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("SoulCity: no clear spot found for Malik"));
		}
	}

	// 3. Red Ridgeback 441 parked along the street ahead of Bailey, clear of walls, poles and props
	{
		const FVector CarOffsets[] = {
			Fwd * 1250.f + Right * -40.f, Fwd * 1100.f + Right * 60.f, Fwd * 1450.f + Right * -60.f,
			Fwd * 950.f + Right * -120.f, Fwd * 1650.f, Fwd * 800.f + Right * 120.f,
			Fwd * -900.f, Right * 700.f, Right * -700.f
		};
		bool bPlaced = false;
		for (const FVector& Off : CarOffsets)
		{
			const FVector P = Base + Off;
			float GZ = 0.f;
			if (!TraceSoulGround(P, GroundZ  + 90.f, GZ)) continue;
			if (FMath::Abs(GZ - GroundZ) > 200.f) continue;
			// Car collision box half-extents 230 x 102 x 68, bottom flush with the tires
			const FVector Center(P.X, P.Y, GZ + 68.f + 8.f);
			FCollisionQueryParams Q(SCENE_QUERY_STAT(SoulCar), false);
			Q.AddIgnoredActor(this);
			const FQuat Rot = FRotator(0.f, StartYaw, 0.f).Quaternion();
			const FCollisionShape CarShape = FCollisionShape::MakeBox(FVector(250.f, 120.f, 62.f));
			if (W->OverlapBlockingTestByChannel(Center, Rot, ECC_WorldStatic, CarShape, Q)) continue;
			if (W->OverlapBlockingTestByChannel(Center, Rot, ECC_WorldDynamic, CarShape, Q)) continue;
			bool bFlat = true;
			const FVector Corners[] = { Fwd * 220.f, Fwd * -220.f, Right * 100.f, Right * -100.f };
			for (const FVector& Cnr : Corners)
			{
				float CZ = 0.f;
				if (!TraceSoulGround(P + Cnr, GroundZ  + 90.f, CZ) || FMath::Abs(CZ - GZ) > 30.f) { bFlat = false; break; }
			}
			if (!bFlat) continue;
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AGTA7Vehicle* Car = W->SpawnActor<AGTA7Vehicle>(AGTA7Vehicle::StaticClass(), FVector(P.X, P.Y, GZ + 70.f), FRotator(0.f, StartYaw, 0.f), SP);
			if (Car)
			{
				Car->ConfigureStyle(EGTA7CarStyle::RidgebackSports, FLinearColor(0.82f, 0.08f, 0.07f, 1.f), TEXT("Ridgeback 441"), false);
				UE_LOG(LogTemp, Log, TEXT("SoulCity: Ridgeback 441 at %s"), *Car->GetActorLocation().ToString());
			}
			bPlaced = true;
			break;
		}
		if (!bPlaced) UE_LOG(LogTemp, Warning, TEXT("SoulCity: no clear spot found for the Ridgeback"));
	}

	// 4. Walking Mixamo locals (Ch33 / Ch37 / Ch28) on the street around Bailey
	{
		struct FSoulPed { FVector Off; float DirSign; float Range; int32 Mesh; };
		const FSoulPed Peds[] = {
			{ Fwd * 520.f  + Right * -170.f,  1.f, 420.f, 0 },
			{ Fwd * 820.f  + Right *  190.f, -1.f, 420.f, 1 },
			{ Fwd * 1500.f + Right *  180.f,  1.f, 500.f, 2 },
			{ Fwd * 1900.f + Right * -180.f, -1.f, 500.f, 0 },
			{ Fwd * -420.f + Right *  160.f,  1.f, 300.f, 1 },
			{ Fwd * 2300.f + Right *  150.f, -1.f, 500.f, 2 },
		};
		int32 Count = 0;
		for (int32 i = 0; i < UE_ARRAY_COUNT(Peds); ++i)
		{
			FVector Feet;
			if (!FindSpot(Base + Peds[i].Off, 38.f, 86.f, Feet)) continue;
			SpawnSoulPedestrian(i + 1, Peds[i].Mesh, Feet + FVector(0.f, 0.f, 1.f), Fwd * Peds[i].DirSign, Peds[i].Range, false, FString::Printf(TEXT("SoulPed_%d"), i));
			++Count;
		}
		UE_LOG(LogTemp, Log, TEXT("SoulCity: %d walking locals placed"), Count);
	}

	// 5. Mission waypoint beacon (hidden until a mission shows it)
	BeaconPillar = NewObject<UStaticMeshComponent>(this, TEXT("MissionBeacon"));
	BeaconPillar->SetupAttachment(RootComponent);
	if (CylMesh) BeaconPillar->SetStaticMesh(CylMesh);
	BeaconPillar->SetWorldScale3D(FVector(1.1f, 1.1f, 18.f));
	BeaconPillar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconPillar->SetCastShadow(false);
	BeaconPillar->RegisterComponent();
	if (BaseMat)
	{
		UMaterialInstanceDynamic* BM = UMaterialInstanceDynamic::Create(BaseMat, this);
		BM->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.76f, 0.14f, 1.f));
		BeaconPillar->SetMaterial(0, BM);
	}
	BeaconPillar->SetVisibility(false);
}

void ALittleMexicoCity::BuildCity(float BaseZ)
{
	bSoulCityMap = GetWorld() && GetWorld()->GetMapName().Contains(TEXT("Soul"));
	if (bSoulCityMap)
	{
		CityZ = BaseZ;
		BuildSoulCityPopulation();
		return;
	}
	CityZ = BaseZ;
	DynamicLightCount = 0;
	RealBuildingCount = 0;
	BldgBrick = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_storefront_brick"));
	BldgStucco = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_storefront_stucco"));
	BldgGarage = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_garage_706"));
	BldgGunStore = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_gunstore_ammu706"));
	BldgClothing = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_clothing_drip"));
	BldgNightclub = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_nightclub_neon"));
	BldgApartments = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_apartments_4story"));
	BldgTower = LoadRealismMesh(TEXT("Buildings"), TEXT("bldg_tower_5story"));
	RoadStraight = LoadRealismMesh(TEXT("Props"), TEXT("road_tile_straight"));
	RoadCross = LoadRealismMesh(TEXT("Props"), TEXT("road_intersection"));
	RealLamp = LoadRealismMesh(TEXT("Props"), TEXT("streetlamp_realistic"));
	NpcHeadMale = LoadRealismMesh(TEXT("Characters"), TEXT("npc_head_male"));
	NpcHeadFemale = LoadRealismMesh(TEXT("Characters"), TEXT("npc_head_female"));
	ShopZones.Empty();
	BuildingFootprints.Empty();
	Pedestrians.Empty();

	// 1. Cinematic Golden-Hour Sun, SkyAtmosphere, SkyLight, Sunset Fog & Filmic Post-Process
	if (GEngine && GetWorld()) { GEngine->Exec(GetWorld(), TEXT("DisableAllScreenMessages")); }
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) { It->Destroy(); }
	UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(this, TEXT("GoldenSun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetWorldRotation(FRotator(-16.f, 32.f, 0.f));
	Sun->SetLightColor(FLinearColor(1.0f, 0.72f, 0.42f));
	Sun->SetIntensity(7.2f);
	Sun->SetCastShadows(true);
	Sun->bAtmosphereSunLight = true;
	Sun->RegisterComponent();

	USkyAtmosphereComponent* Sky = NewObject<USkyAtmosphereComponent>(this, TEXT("SkyAtmo"));
	Sky->SetupAttachment(RootComponent);
	Sky->RegisterComponent();

	USkyLightComponent* SkyL = NewObject<USkyLightComponent>(this, TEXT("SkyLight"));
	SkyL->SetupAttachment(RootComponent);
	SkyL->bRealTimeCapture = true;
	SkyL->SetIntensity(1.25f);
	SkyL->RegisterComponent();

	UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this, TEXT("SunsetFog"));
	Fog->SetupAttachment(RootComponent);
	Fog->SetWorldLocation(FVector(0.f, 0.f, CityZ + 200.f));
	Fog->SetFogDensity(0.0065f);
	Fog->SetFogInscatteringColor(FLinearColor(0.88f, 0.56f, 0.34f));
	Fog->RegisterComponent();

	UPostProcessComponent* PP = NewObject<UPostProcessComponent>(this, TEXT("CinematicPP"));
	PP->SetupAttachment(RootComponent);
	PP->bUnbound = true;
	PP->Settings.bOverride_BloomIntensity = true;
	PP->Settings.BloomIntensity = 0.65f;
	PP->Settings.bOverride_BloomThreshold = true;
	PP->Settings.BloomThreshold = 0.85f;
	PP->Settings.bOverride_VignetteIntensity = true;
	PP->Settings.VignetteIntensity = 0.32f;
	PP->Settings.bOverride_ColorSaturation = true;
	PP->Settings.ColorSaturation = FVector4(1.12f, 1.08f, 1.02f, 1.0f);
	PP->Settings.bOverride_ColorContrast = true;
	PP->Settings.ColorContrast = FVector4(1.06f, 1.06f, 1.06f, 1.0f);
	PP->Settings.bOverride_WhiteTemp = true;
	PP->Settings.WhiteTemp = 5800.f;
	PP->RegisterComponent();

	// 2. 4x4 Road Grid (4 East-West avenues + 4 North-South streets) + the original Main Street boulevard
	const FLinearColor GroundCol(0.15f, 0.16f, 0.13f, 1.f);
	const FLinearColor AsphaltCol(0.075f, 0.078f, 0.085f, 1.f);
	const FLinearColor SidewalkCol(0.24f, 0.23f, 0.22f, 1.f);
	const FLinearColor YellowLine(0.94f, 0.70f, 0.12f, 1.f);
	const FLinearColor WhiteLine(0.90f, 0.90f, 0.88f, 1.f);

	SpawnBox(TEXT("CityDeck"), FVector(0.f, 0.f, CityZ - 50.f), FVector(380.f, 380.f, 1.0f), GroundCol, true)->SetCastShadow(false);

	// Main Street (original boulevard, kept for Act I missions, spawn and traffic)
	SpawnBox(TEXT("MainStreet"), FVector(0.f, 0.f, CityZ + 1.f), FVector(320.f, 14.f, 0.04f), AsphaltCol, false, MatAsphalt);

	const float AveY[4] = { -8200.f, -3000.f, 3000.f, 8200.f };
	for (int32 i = 0; i < 4; ++i)
	{
		SpawnBox(*FString::Printf(TEXT("Avenue_%d"), i), FVector(0.f, AveY[i], CityZ + 1.f), FVector(320.f, 12.f, 0.04f), AsphaltCol, false, MatAsphalt);
	}
	const float StX[4] = { -8800.f, -5000.f, 5000.f, 8800.f };
	for (int32 i = 0; i < 4; ++i)
	{
		SpawnBox(*FString::Printf(TEXT("Street_%d"), i), FVector(StX[i], 0.f, CityZ + 1.5f), FVector(12.f, 260.f, 0.04f), AsphaltCol, false, MatAsphalt);
	}

	// Double-yellow center lines on Main Street and the four avenues
	SpawnBox(TEXT("MainYellow1"), FVector(0.f, -14.f, CityZ + 3.f), FVector(300.f, 0.14f, 0.02f), YellowLine, false);
	SpawnBox(TEXT("MainYellow2"), FVector(0.f,  14.f, CityZ + 3.f), FVector(300.f, 0.14f, 0.02f), YellowLine, false);
	for (int32 i = 0; i < 4; ++i)
	{
		SpawnBox(*FString::Printf(TEXT("AveYelA_%d"), i), FVector(0.f, AveY[i] - 14.f, CityZ + 3.f), FVector(300.f, 0.12f, 0.02f), YellowLine, false);
		SpawnBox(*FString::Printf(TEXT("AveYelB_%d"), i), FVector(0.f, AveY[i] + 14.f, CityZ + 3.f), FVector(300.f, 0.12f, 0.02f), YellowLine, false);
	}

	// Crosswalks at every grid intersection (and Main Street crossings)
	const float CrossY[5] = { -8200.f, -3000.f, 0.f, 3000.f, 8200.f };
	int32 CWIdx = 0;
	for (int32 sx = 0; sx < 4; ++sx)
	{
		for (int32 cy = 0; cy < 5; ++cy)
		{
			const float HalfRoad = (CrossY[cy] == 0.f) ? 700.f : 600.f;
			for (int32 s = -3; s <= 3; ++s)
			{
				SpawnBox(*FString::Printf(TEXT("CW_%d"), CWIdx++), FVector(StX[sx] + s * 150.f, CrossY[cy] - HalfRoad - 130.f, CityZ + 3.2f), FVector(0.65f, 2.2f, 0.02f), WhiteLine, false);
				SpawnBox(*FString::Printf(TEXT("CW_%d"), CWIdx++), FVector(StX[sx] + s * 150.f, CrossY[cy] + HalfRoad + 130.f, CityZ + 3.2f), FVector(0.65f, 2.2f, 0.02f), WhiteLine, false);
			}
		}
	}

	// Concrete sidewalks along Main Street and both sides of every avenue, split by the N-S streets
	const float SegX[5] = { -10900.f, -6900.f, 0.f, 6900.f, 10900.f };
	const float SegLen[5] = { 40.f, 30.f, 86.f, 30.f, 40.f };
	int32 SWIdx = 0;
	int32 LampIdx = 0;
	for (int32 i = 0; i < 5; ++i)
	{
		SpawnBox(*FString::Printf(TEXT("SW_%d"), SWIdx++), FVector(SegX[i], -940.f, CityZ + 10.f), FVector(SegLen[i], 4.6f, 0.20f), SidewalkCol, true, MatConcrete)->SetCastShadow(false);
		SpawnBox(*FString::Printf(TEXT("SW_%d"), SWIdx++), FVector(SegX[i],  940.f, CityZ + 10.f), FVector(SegLen[i], 4.6f, 0.20f), SidewalkCol, true, MatConcrete)->SetCastShadow(false);
		for (int32 a = 0; a < 4; ++a)
		{
			SpawnBox(*FString::Printf(TEXT("SW_%d"), SWIdx++), FVector(SegX[i], AveY[a] - 830.f, CityZ + 10.f), FVector(SegLen[i], 4.2f, 0.20f), SidewalkCol, true, MatConcrete)->SetCastShadow(false);
			SpawnBox(*FString::Printf(TEXT("SW_%d"), SWIdx++), FVector(SegX[i], AveY[a] + 830.f, CityZ + 10.f), FVector(SegLen[i], 4.2f, 0.20f), SidewalkCol, true, MatConcrete)->SetCastShadow(false);
		}
	}
	// Realism pack: photographic asphalt, double-yellow lines, lane dashes, curbs, sidewalks and zebra crosswalks
	SpawnRealRoads();

	// Streetlamps with emissive bulbs (no dynamic lights) along Main Street and the avenues
	const float LampX[6] = { -11000.f, -6900.f, -2200.f, 2200.f, 6900.f, 11000.f };
	for (int32 i = 0; i < 6; ++i)
	{
		SpawnStreetLamp(LampIdx++, FVector(LampX[i], -780.f, 0.f),  90.f);
		SpawnStreetLamp(LampIdx++, FVector(LampX[i],  780.f, 0.f), -90.f);
		SpawnStreetLamp(LampIdx++, FVector(LampX[i] + 600.f, AveY[1] + 720.f, 0.f), -90.f);
		SpawnStreetLamp(LampIdx++, FVector(LampX[i] + 600.f, AveY[2] - 720.f, 0.f),  90.f);
	}

	// Stop signs on sidewalk corners of the original Main Street intersections
	const float StopX[3] = { -5000.f, 0.f, 5000.f };
	for (int32 i = 0; i < 3; ++i)
	{
		if (i == 1) continue; // no N-S street at X=0
		SpawnCornerStopSign(i * 2,     FVector(StopX[i] - 740.f,  780.f, 0.f), 180.f);
		SpawnCornerStopSign(i * 2 + 1, FVector(StopX[i] + 740.f, -780.f, 0.f), 0.f);
	}
	SpawnCornerStopSign(8, FVector(-5740.f, 780.f, 0.f), 180.f);
	SpawnCornerStopSign(9, FVector(5740.f, -780.f, 0.f), 0.f);

	// Iconic Little Mexico / 706 Boulevard Arches
	// Removed floating boulevard arch per user feedback
	// Removed floating boulevard arch per user feedback

	// 3. Original Main Street row — story landmarks kept in place for Act I M01-M06, renamed to the 706 roster where they match
	struct FShopDef { FVector Pos; float W; float D; float H; FLinearColor Wall; FLinearColor Accent; const TCHAR* Name; float Yaw; };
	const FShopDef Shops[] = {
		{ FVector(-6800.f, -1850.f, 0.f), 1500.f, 1100.f, 8.2f,  FLinearColor(0.50f, 0.30f, 0.24f, 1.f), FLinearColor(0.95f, 0.62f, 0.20f, 1.f), TEXT("PANADERIA ROSA"), 90.f },
		{ FVector(-3400.f, -1850.f, 0.f), 1450.f, 1100.f, 8.0f,  FLinearColor(0.56f, 0.27f, 0.19f, 1.f), FLinearColor(0.96f, 0.64f, 0.16f, 1.f), TEXT("EL MERCADO FRESH"), 90.f },
		{ FVector(-1700.f, -1850.f, 0.f), 1350.f, 1100.f, 6.8f,  FLinearColor(0.68f, 0.48f, 0.34f, 1.f), FLinearColor(0.94f, 0.24f, 0.18f, 1.f), TEXT("TACOS EL REY"), 90.f },
		{ FVector( 1800.f, -1850.f, 0.f), 1500.f, 1100.f, 7.6f,  FLinearColor(0.42f, 0.24f, 0.18f, 1.f), FLinearColor(0.98f, 0.74f, 0.20f, 1.f), TEXT("DOWNTOWN DINER"), 90.f },
		{ FVector( 3500.f, -1850.f, 0.f), 1400.f, 1100.f, 8.8f,  FLinearColor(0.52f, 0.36f, 0.28f, 1.f), FLinearColor(0.20f, 0.86f, 0.68f, 1.f), TEXT("LA PLAZA COFFEE"), 90.f },
		{ FVector( 6800.f, -1850.f, 0.f), 1500.f, 1100.f, 17.2f, FLinearColor(0.44f, 0.28f, 0.22f, 1.f), FLinearColor(0.96f, 0.54f, 0.16f, 1.f), TEXT("PLAZA TOWER 706"), 90.f },
		{ FVector(-6800.f,  1850.f, 0.f), 1500.f, 1100.f, 7.4f,  FLinearColor(0.46f, 0.32f, 0.24f, 1.f), FLinearColor(0.92f, 0.34f, 0.22f, 1.f), TEXT("706 TIRE & WHEEL"), -90.f },
		{ FVector(-3400.f,  1850.f, 0.f), 1450.f, 1100.f, 7.2f,  FLinearColor(0.48f, 0.26f, 0.20f, 1.f), FLinearColor(0.96f, 0.48f, 0.15f, 1.f), TEXT("706 GARAGE"), -90.f },
		{ FVector(-1700.f,  1850.f, 0.f), 1350.f, 1100.f, 8.0f,  FLinearColor(0.60f, 0.45f, 0.36f, 1.f), FLinearColor(0.98f, 0.78f, 0.22f, 1.f), TEXT("ELENA'S AUTO"), -90.f },
		{ FVector( 1800.f,  1850.f, 0.f), 1450.f, 1100.f, 7.0f,  FLinearColor(0.38f, 0.22f, 0.18f, 1.f), FLinearColor(0.96f, 0.25f, 0.34f, 1.f), TEXT("CLUB SUNDOWN"), -90.f },
		{ FVector( 3500.f,  1850.f, 0.f), 1500.f, 1100.f, 9.0f,  FLinearColor(0.50f, 0.32f, 0.24f, 1.f), FLinearColor(0.96f, 0.66f, 0.18f, 1.f), TEXT("CRUZ HOLDINGS"), -90.f },
		{ FVector( 6800.f,  1850.f, 0.f), 1500.f, 1100.f, 7.8f,  FLinearColor(0.58f, 0.40f, 0.30f, 1.f), FLinearColor(0.28f, 0.78f, 0.94f, 1.f), TEXT("BARBERSHOP 706"), -90.f }
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Shops); ++i)
	{
		SpawnStorefront(i, Shops[i].Pos, Shops[i].W, Shops[i].D, Shops[i].H, Shops[i].Wall, Shops[i].Accent, Shops[i].Name, Shops[i].Yaw);
	}
	// 706 Garage iconic orange/black service bay door on its front face (only if the real garage glTF is missing)
	if (!BldgGarage)
	{
		SpawnDetail(FVector(-3400.f, 1850.f - 556.f, CityZ + 170.f), FVector(4.6f, 0.16f, 3.2f), FLinearColor(0.95f, 0.42f, 0.08f, 1.f));
		SpawnDetail(FVector(-3400.f, 1850.f - 566.f, CityZ + 170.f), FVector(3.8f, 0.16f, 2.6f), FLinearColor(0.04f, 0.04f, 0.045f, 1.f));
	}

	// 4. District buildings filling the 4x4 grid (Styles: 0 shop, 1 apartments/water tower, 2 warehouse, 3 gas canopy, 4 tower)
	struct FDistDef { float X; float Y; int32 Stories; int32 Style; FLinearColor Wall; FLinearColor Accent; const TCHAR* Name; float Yaw; };
	const FLinearColor Brick(0.52f, 0.28f, 0.20f, 1.f);
	const FLinearColor Sand(0.70f, 0.56f, 0.40f, 1.f);
	const FLinearColor Cream(0.78f, 0.70f, 0.56f, 1.f);
	const FLinearColor Teal(0.22f, 0.42f, 0.42f, 1.f);
	const FLinearColor Slate(0.34f, 0.36f, 0.40f, 1.f);
	const FLinearColor Rose(0.66f, 0.40f, 0.40f, 1.f);
	const FLinearColor Ochre(0.72f, 0.50f, 0.20f, 1.f);
	const FLinearColor Terra(0.60f, 0.32f, 0.22f, 1.f);
	const FLinearColor NeonPink(1.0f, 0.25f, 0.62f, 1.f);
	const FLinearColor NeonBlue(0.20f, 0.55f, 1.0f, 1.f);
	const FLinearColor NeonGreen(0.30f, 1.0f, 0.45f, 1.f);
	const FLinearColor Gold(0.98f, 0.76f, 0.20f, 1.f);
	const FLinearColor Orange(0.98f, 0.50f, 0.12f, 1.f);
	const FLinearColor White(0.95f, 0.95f, 0.92f, 1.f);

	const float RowNI = -4650.f; // faces +Y toward avenue -3000
	const float RowNO = -6400.f; // faces -Y toward avenue -8200
	const float RowFN = -9850.f; // faces +Y toward avenue -8200
	const float RowSI =  4650.f; // faces -Y toward avenue +3000
	const float RowSO =  6550.f; // faces +Y toward avenue +8200

	const FDistDef Dist[] = {
		// North inner row
		{ -11800.f, RowNI, 1, 0, Slate, Gold,     TEXT("AMMU-706 GUN STORE"), 90.f },
		{ -10200.f, RowNI, 2, 0, Rose,  NeonPink, TEXT("706 DRIP CLOTHING"), 90.f },
		{  -6900.f, RowNI, 1, 0, Ochre, White,    TEXT("TIENDA LA ESQUINA"), 90.f },
		{  -3400.f, RowNI, 2, 0, Slate, NeonPink, TEXT("NEON LOUNGE (AFTER SUNDOWN)"), 90.f },
		{  -1500.f, RowNI, 2, 0, Teal,  NeonBlue, TEXT("CLUB AZUL"), 90.f },
		{   1500.f, RowNI, 2, 1, Cream, Orange,   TEXT("706 MOTEL"), 90.f },
		{   3400.f, RowNI, 1, 0, Terra, Gold,     TEXT("LA FRONTERA CANTINA"), 90.f },
		{   6900.f, RowNI, 1, 0, Slate, Orange,   TEXT("AUTOZONE 706 / PARTS"), 90.f },
		{  10200.f, RowNI, 1, 0, Brick, Gold,     TEXT("706 PAWN & GOLD"), 90.f },
		{  11800.f, RowNI, 1, 0, Ochre, NeonGreen,TEXT("CORNER BODEGA NORTH"), 90.f },
		// North outer row
		{ -11800.f, RowNO, 3, 0, Cream, Gold,     TEXT("LITTLE MEXICO BANK & TRUST"), -90.f },
		{ -10200.f, RowNO, 2, 0, Slate, NeonBlue, TEXT("706 POLICE PRECINCT"), -90.f },
		{  -6900.f, RowNO, 1, 0, White, NeonGreen,TEXT("706 PHARMACY"), -90.f },
		{  -3400.f, RowNO, 2, 0, Brick, NeonPink, TEXT("VINYL & BEATS RECORDS"), -90.f },
		{  -1500.f, RowNO, 1, 0, Rose,  White,    TEXT("706 SNEAKER VAULT"), -90.f },
		{   1500.f, RowNO, 1, 0, Teal,  White,    TEXT("EL SOL LAUNDROMAT"), -90.f },
		{   3400.f, RowNO, 2, 0, Terra, Orange,   TEXT("706 GYM & BOXING"), -90.f },
		{   6900.f, RowNO, 1, 0, Ochre, NeonPink, TEXT("TAQUERIA NOCTURNA"), -90.f },
		{  10200.f, RowNO, 1, 0, Brick, Gold,     TEXT("706 LIQUOR & ICE"), -90.f },
		{  11800.f, RowNO, 1, 3, White, Orange,   TEXT("GAS & GO 706"), -90.f },
		// Far north row
		{ -11800.f, RowFN, 4, 1, Sand,  White,    TEXT("VISTA APARTMENTS A"), 90.f },
		{ -10200.f, RowFN, 4, 1, Cream, White,    TEXT("VISTA APARTMENTS B"), 90.f },
		{  -6900.f, RowFN, 3, 1, Rose,  White,    TEXT("VISTA APARTMENTS C"), 90.f },
		{  -3400.f, RowFN, 4, 1, Sand,  White,    TEXT("VISTA APARTMENTS D"), 90.f },
		{  -1500.f, RowFN, 5, 1, Slate, Gold,     TEXT("SOLANA LOFTS A"), 90.f },
		{   1500.f, RowFN, 5, 1, Teal,  Gold,     TEXT("SOLANA LOFTS B"), 90.f },
		{   3400.f, RowFN, 2, 1, Ochre, White,    TEXT("CALLE 706 TOWNHOMES A"), 90.f },
		{   6900.f, RowFN, 2, 1, Terra, White,    TEXT("CALLE 706 TOWNHOMES B"), 90.f },
		{  10200.f, RowFN, 2, 1, Brick, White,    TEXT("CALLE 706 TOWNHOMES C"), 90.f },
		{  11800.f, RowFN, 1, 0, Slate, Gold,     TEXT("706 BAIL BONDS"), 90.f },
		// South inner row
		{ -11800.f, RowSI, 1, 2, Slate, White,    TEXT("SOUTHSIDE WAREHOUSE 1"), -90.f },
		{ -10200.f, RowSI, 1, 2, Slate, Orange,   TEXT("SOUTHSIDE WAREHOUSE 2"), -90.f },
		{  -6900.f, RowSI, 2, 2, Slate, Gold,     TEXT("SOUTHSIDE WAREHOUSE 3"), -90.f },
		{  -3400.f, RowSI, 1, 0, Ochre, NeonGreen,TEXT("CHECK CASHING 706"), -90.f },
		{  -1500.f, RowSI, 1, 0, Slate, NeonBlue, TEXT("METRO WIRELESS 706"), -90.f },
		{   1500.f, RowSI, 1, 0, Cream, Rose,     TEXT("EL CAMINO BAKERY"), -90.f },
		{   3400.f, RowSI, 1, 0, Brick, White,    TEXT("706 BARBER & FADE"), -90.f },
		{   6900.f, RowSI, 1, 0, Teal,  Orange,   TEXT("MARISCOS DEL SUR"), -90.f },
		{  10200.f, RowSI, 2, 0, Slate, NeonPink, TEXT("706 ARCADE"), -90.f },
		{  11800.f, RowSI, 2, 0, Brick, Gold,     TEXT("LITTLE MEXICO CINEMA"), -90.f },
		// South outer row
		{ -11800.f, RowSO, 1, 0, Terra, Orange,   TEXT("706 HARDWARE"), 90.f },
		{ -10200.f, RowSO, 1, 0, Ochre, NeonGreen,TEXT("CORNER BODEGA SOUTH"), 90.f }
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Dist); ++i)
	{
		const float Wd = 1500.f;
		SpawnDistrictBuilding(100 + i, FVector(Dist[i].X, Dist[i].Y, 0.f), Wd, 1100.f, Dist[i].Stories, Dist[i].Wall, Dist[i].Accent, Dist[i].Name, Dist[i].Yaw, Dist[i].Style);
	}

	// 5. Interactive shop zones on the sidewalk directly in front of each storefront door
	AddShopZone(TEXT("AMMU-706 GUN STORE"), TEXT("Gun"),      FVector(-11800.f, RowNI + 550.f + 230.f, CityZ), Gold);
	AddShopZone(TEXT("706 DRIP CLOTHING"),  TEXT("Clothing"), FVector(-10200.f, RowNI + 550.f + 230.f, CityZ), FLinearColor(0.2f, 0.9f, 1.f, 1.f));
	AddShopZone(TEXT("706 GARAGE"),         TEXT("Garage"),   FVector(-3400.f, 1850.f - 550.f - 230.f, CityZ), Orange);
	AddShopZone(TEXT("TACOS EL REY"),       TEXT("Food"),     FVector(-1700.f, -1850.f + 550.f + 230.f, CityZ), NeonGreen);
	AddShopZone(TEXT("706 PHARMACY"),       TEXT("Health"),   FVector(-6900.f, RowNO - 550.f - 230.f, CityZ), NeonGreen);

	// Hero lights only (Cool-Run budget: max 8 in the city)
	SpawnHeroLight(FVector(-3400.f, 1000.f, CityZ + 380.f), FLinearColor(1.0f, 0.55f, 0.18f), 6000.f, 1400.f);   // 706 Garage
	SpawnHeroLight(FVector(-11800.f, RowNI + 800.f, CityZ + 380.f), FLinearColor(1.0f, 0.78f, 0.30f), 5000.f, 1200.f); // Ammu-706
	SpawnHeroLight(FVector(-10200.f, RowNI + 800.f, CityZ + 380.f), FLinearColor(1.0f, 0.35f, 0.70f), 5000.f, 1200.f); // 706 Drip
	SpawnHeroLight(FVector(6800.f, -1000.f, CityZ + 900.f), FLinearColor(1.0f, 0.62f, 0.25f), 5500.f, 1600.f);   // Plaza Tower
	SpawnHeroLight(FVector(-3400.f, RowNI + 800.f, CityZ + 380.f), FLinearColor(1.0f, 0.25f, 0.62f), 5000.f, 1200.f); // Neon Lounge
	SpawnHeroLight(FVector(-1500.f, RowNI + 800.f, CityZ + 380.f), FLinearColor(0.20f, 0.50f, 1.0f), 5000.f, 1200.f); // Club Azul
	SpawnHeroLight(FVector(11800.f, RowNO - 900.f, CityZ + 420.f), FLinearColor(1.0f, 0.85f, 0.60f), 5000.f, 1400.f); // Gas & Go
	SpawnHeroLight(FVector(-1700.f, -1050.f, CityZ + 360.f), FLinearColor(1.0f, 0.70f, 0.38f), 4500.f, 1100.f);  // Tacos El Rey

	// Distant textured sunset mountains
	const FLinearColor MtnCol(0.32f, 0.22f, 0.17f, 1.f);
	SpawnBox(TEXT("Mtn_E"), FVector(17500.f, -2500.f, CityZ + 1200.f), FVector(28.f, 110.f, 28.f), MtnCol, false, MatRock);
	SpawnBox(TEXT("Mtn_W"), FVector(-17500.f, 2500.f, CityZ + 1050.f), FVector(28.f, 110.f, 24.f), MtnCol, false, MatRock);
	SpawnBox(TEXT("Mtn_N"), FVector(1200.f, -17500.f, CityZ + 1350.f), FVector(120.f, 28.f, 30.f), MtnCol, false, MatRock);
	SpawnBox(TEXT("Mtn_S"), FVector(-1200.f, 17500.f, CityZ + 1150.f), FVector(120.f, 28.f, 26.f), MtnCol, false, MatRock);

	// Spruce & plane trees lining the main boulevards (kept off the asphalt)
	const FVector TreeLocs[] = {
		FVector(-4300.f, -1100.f, 0.f), FVector(-1000.f, -1100.f, 0.f), FVector(1000.f, -1100.f, 0.f),
		FVector( 4300.f, -1100.f, 0.f), FVector(-4300.f,  1100.f, 0.f), FVector( 1000.f,  1100.f, 0.f),
		FVector( 4300.f,  1100.f, 0.f), FVector( 8400.f, -1100.f, 0.f), FVector( 8400.f,  1100.f, 0.f),
		FVector(-8400.f, -1100.f, 0.f), FVector(-8400.f,  1100.f, 0.f),
		FVector(-6900.f, -3830.f, 0.f), FVector( 0.f, -3830.f, 0.f), FVector(6900.f, -3830.f, 0.f),
		FVector(-6900.f,  3830.f, 0.f), FVector( 0.f,  3830.f, 0.f), FVector(6900.f,  3830.f, 0.f)
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(TreeLocs); ++i)
	{
		SpawnTree(i, TreeLocs[i]);
	}

	// 6. 12 real high-poly stealable / drivable vehicles parked in lanes (never on sidewalks)
	auto SpawnCar = [&](const FVector& Pos, float Yaw, EGTA7CarStyle Style, const FLinearColor& Col, const FString& Name, bool bAI)
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGTA7Vehicle* Car = GetWorld()->SpawnActor<AGTA7Vehicle>(AGTA7Vehicle::StaticClass(), FVector(Pos.X, Pos.Y, CityZ + 68.f), FRotator(0.f, Yaw, 0.f), SP);
		if (Car) Car->ConfigureStyle(Style, Col, Name, bAI);
	};

	SpawnCar(FVector(-2600.f,  340.f, 0.f),   0.f,  EGTA7CarStyle::RidgebackSports, FLinearColor(0.82f, 0.08f, 0.07f, 1.f), TEXT("Ridgeback 441"), false);
	SpawnCar(FVector(-3200.f,  340.f, 0.f),   0.f,  EGTA7CarStyle::BlackCharger,    FLinearColor(0.03f, 0.03f, 0.035f, 1.f), TEXT("706 Black Charger"), false);
	SpawnCar(FVector(-1200.f, -340.f, 0.f), 180.f,  EGTA7CarStyle::StreetSedan,     FLinearColor(0.55f, 0.58f, 0.62f, 1.f), TEXT("Silver Street Sedan"), true);
	SpawnCar(FVector( 2400.f,  340.f, 0.f),   0.f,  EGTA7CarStyle::PickupTruck,     FLinearColor(0.14f, 0.28f, 0.18f, 1.f), TEXT("706 Work Pickup"), true);
	SpawnCar(FVector( 5600.f, -340.f, 0.f), 180.f,  EGTA7CarStyle::CitySUV,         FLinearColor(0.16f, 0.18f, 0.22f, 1.f), TEXT("Charcoal SUV"), true);
	SpawnCar(FVector( -5300.f, 2600.f, 0.f), -90.f, EGTA7CarStyle::StreetSedan,     FLinearColor(0.76f, 0.75f, 0.72f, 1.f), TEXT("Pearl Sedan"), true);
	SpawnCar(FVector(  5300.f,-2600.f, 0.f),  90.f, EGTA7CarStyle::PickupTruck,     FLinearColor(0.10f, 0.16f, 0.28f, 1.f), TEXT("Navy Pickup"), true);
	SpawnCar(FVector(-1500.f, -3300.f, 0.f), 180.f, EGTA7CarStyle::StreetSedan,     FLinearColor(0.62f, 0.12f, 0.10f, 1.f), TEXT("Crimson Sedan"), false);
	SpawnCar(FVector( 1200.f,  3300.f, 0.f),   0.f, EGTA7CarStyle::CitySUV,         FLinearColor(0.85f, 0.84f, 0.80f, 1.f), TEXT("White SUV"), false);
	SpawnCar(FVector(-9100.f,  1500.f, 0.f), -90.f, EGTA7CarStyle::PickupTruck,     FLinearColor(0.30f, 0.22f, 0.14f, 1.f), TEXT("Brown Pickup"), true);
	SpawnCar(FVector( 9100.f, -1500.f, 0.f),  90.f, EGTA7CarStyle::StreetSedan,     FLinearColor(0.08f, 0.20f, 0.36f, 1.f), TEXT("Blue Sedan"), true);
	SpawnCar(FVector( 3000.f, -8500.f, 0.f), 180.f, EGTA7CarStyle::BlackCharger,    FLinearColor(0.20f, 0.20f, 0.22f, 1.f), TEXT("Graphite Coupe"), false);

	// 7. 14 real animated UE 5.9 human pedestrians walking the sidewalks with real walk cycles
	UAnimSequence* WalkAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	if (!WalkAnim)
	{
		WalkAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
	}

	const FLinearColor PedColors[] = {
		FLinearColor(0.14f, 0.18f, 0.28f, 1.f),
		FLinearColor(0.42f, 0.16f, 0.16f, 1.f),
		FLinearColor(0.18f, 0.28f, 0.20f, 1.f),
		FLinearColor(0.48f, 0.36f, 0.22f, 1.f),
		FLinearColor(0.12f, 0.12f, 0.15f, 1.f),
		FLinearColor(0.34f, 0.20f, 0.32f, 1.f),
		FLinearColor(0.55f, 0.50f, 0.42f, 1.f)
	};
	struct FPedDef { float X; float Y; float DirX; float Range; };
	const FPedDef Peds[] = {
		{ -3200.f,  -920.f,  1.f, 1800.f }, { -1750.f,  920.f, -1.f, 1800.f },
		{  -300.f,  -920.f,  1.f, 1800.f }, {  1150.f,  920.f, -1.f, 1800.f },
		{  2600.f,  -920.f,  1.f, 1800.f }, {  4050.f,  920.f, -1.f, 1800.f },
		{ -7600.f,  -920.f,  1.f, 1200.f }, {  7600.f,  920.f, -1.f, 1200.f },
		{ -2000.f, -3830.f,  1.f, 2000.f }, {  2000.f, -3830.f, -1.f, 2000.f },
		{ -2000.f,  3830.f,  1.f, 2000.f }, {  2000.f,  3830.f, -1.f, 2000.f },
		{ -11800.f, -3830.f, 1.f, 900.f },  {  10200.f, -7370.f, -1.f, 900.f }
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Peds); ++i)
	{
		// Sidewalk slab top is CityZ + 20: feet planted flush on the sidewalk, never floating
		FVector PPos(Peds[i].X, Peds[i].Y, CityZ + 20.f);
		USkeletalMeshComponent* Ped = NewObject<USkeletalMeshComponent>(this, *FString::Printf(TEXT("HumanPed_%d"), i));
		Ped->SetupAttachment(RootComponent);
		const TCHAR* MixamoPaths[3] = {
			TEXT("/Game/LittleMexico/Mixamo/Ch33_nonPBR/Ch33_nonPBR.Ch33_nonPBR"),
			TEXT("/Game/LittleMexico/Mixamo/Ch37_nonPBR/Ch37_nonPBR.Ch37_nonPBR"),
			TEXT("/Game/LittleMexico/Mixamo/Ch28_nonPBR/Ch28_nonPBR.Ch28_nonPBR")
		};
		const TCHAR* MixamoKeys[3] = { TEXT("Ch33"), TEXT("Ch37"), TEXT("Ch28") };
		USkeletalMesh* MixMesh = LoadObject<USkeletalMesh>(nullptr, MixamoPaths[i % 3]);
		const bool bIsMixamo = (MixMesh != nullptr);
		USkeletalMesh* UseMesh = bIsMixamo ? MixMesh : ((i % 2 == 0) ? MannyMesh : QuinnMesh);
		if (!UseMesh) UseMesh = MannyMesh ? MannyMesh : QuinnMesh;
		if (UseMesh)
		{
			Ped->SetSkeletalMesh(UseMesh);
			if (bIsMixamo) Ped->EmptyOverrideMaterials();
		}
		Ped->SetWorldLocation(PPos);
		const FVector Dir(Peds[i].DirX, 0.f, 0.f);
		Ped->SetWorldRotation(FRotator(0.f, Dir.Rotation().Yaw - 90.f, 0.f));
		Ped->SetWorldScale3D(FVector(bIsMixamo ? (0.96f + 0.04f * (i % 3)) : 1.0f));
		Ped->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ped->SetCastShadow(false);
		Ped->RegisterComponent();

		FGTA7Pedestrian Info;
		Info.Body = Ped;
		Info.BasePos = PPos;
		Info.WalkDir = Dir;
		Info.WalkRange = Peds[i].Range;
		Info.Speed = 95.f + (float)((i * 7) % 31);

		if (bIsMixamo)
		{
			FString WPath = FString::Printf(TEXT("/Game/LittleMexico/Mixamo/Anims/%s/Walking.Walking"), MixamoKeys[i % 3]);
			if (UAnimSequence* MWalk = LoadObject<UAnimSequence>(nullptr, *WPath))
			{
				Ped->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				Ped->PlayAnimation(MWalk, true);
				Ped->SetPlayRate(FMath::Clamp(Info.Speed / 135.f, 0.72f, 1.0f));
				Ped->TickAnimation(0.15f * (i + 1), false);
				Ped->RefreshBoneTransforms();
			}
		}
		else
		{
			if (WalkAnim)
			{
				Ped->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				Ped->PlayAnimation(WalkAnim, true);
				Ped->SetPlayRate(Info.Speed / 145.f);
			}
			else if (UnarmedAnimClass) Ped->SetAnimInstanceClass(UnarmedAnimClass);
			DressPedestrian(Ped, i);
		}
		Pedestrians.Add(Info);
	}

	// 8. Glowing 3D Mission Waypoint Beacon
	BeaconPillar = NewObject<UStaticMeshComponent>(this, TEXT("MissionBeacon"));
	BeaconPillar->SetupAttachment(RootComponent);
	if (CylMesh) BeaconPillar->SetStaticMesh(CylMesh);
	BeaconPillar->SetWorldScale3D(FVector(1.1f, 1.1f, 18.f));
	BeaconPillar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconPillar->SetCastShadow(false);
	BeaconPillar->RegisterComponent();
	if (BaseMat)
	{
		UMaterialInstanceDynamic* BM = UMaterialInstanceDynamic::Create(BaseMat, this);
		BM->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.76f, 0.14f, 1.f));
		BeaconPillar->SetMaterial(0, BM);
	}
	BeaconPillar->SetVisibility(false);

	// 9. Living Neighborhood: houses, yard sales, pets & wildlife, hometown locals
	BuildLivingNeighborhood();

	// 10. Real Poly Haven Photogrammetry Urban & Alley Props (trash cans, trash bags, cardboard boxes,
	//     fire hydrants, utility boxes, concrete barriers, benches, barrels, graffiti roller-shutters)
	{
		struct FAAAPropPlacement { const TCHAR* Path; FVector Loc; float Yaw; float Scale; };
		const TCHAR* P_Hydrant  = TEXT("/Game/LittleMexico/AAAProps/fire_hydrant/fire_hydrant_1k/StaticMeshes/fire_hydrant_aged.fire_hydrant_aged");
		const TCHAR* P_TrashBag = TEXT("/Game/LittleMexico/AAAProps/trashbag/trashbag_1k/StaticMeshes/trashbag_1k.trashbag_1k");
		const TCHAR* P_Box      = TEXT("/Game/LittleMexico/AAAProps/cardboard_box_01/cardboard_box_01_1k/StaticMeshes/cardboard_box_01_1k.cardboard_box_01_1k");
		const TCHAR* P_UtilBox  = TEXT("/Game/LittleMexico/AAAProps/utility_box_02/utility_box_02_1k/StaticMeshes/utility_box_02_1k.utility_box_02_1k");
		const TCHAR* P_Barrier  = TEXT("/Game/LittleMexico/AAAProps/concrete_road_barrier_02/concrete_road_barrier_02_1k/StaticMeshes/concrete_road_barrier_02_1k.concrete_road_barrier_02_1k");
		const TCHAR* P_Bench    = TEXT("/Game/LittleMexico/AAAProps/painted_wooden_bench/painted_wooden_bench_1k/StaticMeshes/painted_wooden_bench_1k.painted_wooden_bench_1k");
		const TCHAR* P_Barrel   = TEXT("/Game/LittleMexico/AAAProps/barrel_03/barrel_03_1k/StaticMeshes/barrel_03_1k.barrel_03_1k");
		const TCHAR* P_Shutter  = TEXT("/Game/LittleMexico/AAAProps/rollershutter_door/rollershutter_door_1k/StaticMeshes/rollershutter_door_graffiti.rollershutter_door_graffiti");
		const TCHAR* P_Lamp     = TEXT("/Game/LittleMexico/AAAProps/street_lamp_01/street_lamp_01_1k/StaticMeshes/street_lamp_01_1k.street_lamp_01_1k");

		const float SZ = CityZ + 20.f;
		const FAAAPropPlacement Props[] = {
			// Main Street curbs, shops, and 706 Garage detail
			{ P_Hydrant,  FVector(-1200.f,  -880.f, SZ),   0.f, 1.0f },
			{ P_Hydrant,  FVector( 1600.f,   880.f, SZ), 180.f, 1.0f },
			{ P_Hydrant,  FVector(-3900.f,   880.f, SZ), 180.f, 1.0f },
			{ P_Bench,    FVector(-1550.f, -1040.f, SZ),   0.f, 1.0f },
			{ P_Bench,    FVector(  700.f, -1040.f, SZ),   0.f, 1.0f },
			{ P_Bench,    FVector( 2400.f,  1040.f, SZ), 180.f, 1.0f },
			{ P_UtilBox,  FVector(-2600.f, -1120.f, SZ),   0.f, 1.0f },
			{ P_UtilBox,  FVector(  100.f,  1120.f, SZ), 180.f, 1.0f },
			{ P_UtilBox,  FVector( 3300.f, -1120.f, SZ),   0.f, 1.0f },
			// Alley & back-of-shop grime (trash bags, cardboard boxes, barrels)
			{ P_TrashBag, FVector(-2050.f, -1180.f, SZ),  25.f, 1.1f },
			{ P_TrashBag, FVector(-2110.f, -1210.f, SZ), 110.f, 1.0f },
			{ P_Box,      FVector(-2170.f, -1180.f, SZ),  15.f, 1.15f },
			{ P_Barrel,   FVector(-3100.f,  1180.f, SZ),   0.f, 1.05f },
			{ P_Barrel,   FVector(-3180.f,  1210.f, SZ),  45.f, 1.05f },
			{ P_TrashBag, FVector(-3240.f,  1190.f, SZ),  80.f, 1.1f },
			{ P_Box,      FVector( 1150.f, -1190.f, SZ),  30.f, 1.1f },
			{ P_TrashBag, FVector( 1220.f, -1180.f, SZ), 140.f, 1.05f },
			{ P_Barrel,   FVector( 2900.f,  1180.f, SZ),  10.f, 1.05f },
			// Concrete road barriers at street corners / 706 Garage yard
			{ P_Barrier,  FVector(-4750.f,  -850.f, SZ),  90.f, 1.0f },
			{ P_Barrier,  FVector(-4750.f,   850.f, SZ),  90.f, 1.0f },
			{ P_Barrier,  FVector( 4750.f,  -850.f, SZ),  90.f, 1.0f },
			// Graffiti roller-shutter bay doors on 706 Garage & alley shops
			{ P_Shutter,  FVector(-3400.f,  1280.f, SZ), 180.f, 1.0f },
			{ P_Shutter,  FVector(  900.f,  1280.f, SZ), 180.f, 1.0f },
			// Realistic photogrammetry streetlamps along Main Street
			{ P_Lamp,     FVector(-2400.f,  -900.f, SZ),   0.f, 1.0f },
			{ P_Lamp,     FVector(    0.f,  -900.f, SZ),   0.f, 1.0f },
			{ P_Lamp,     FVector( 2400.f,  -900.f, SZ),   0.f, 1.0f },
			{ P_Lamp,     FVector(-2400.f,   900.f, SZ), 180.f, 1.0f },
			{ P_Lamp,     FVector(    0.f,   900.f, SZ), 180.f, 1.0f },
			{ P_Lamp,     FVector( 2400.f,   900.f, SZ), 180.f, 1.0f },
		};
		for (int32 p = 0; p < UE_ARRAY_COUNT(Props); ++p)
		{
			if (UStaticMesh* PM = LoadObject<UStaticMesh>(nullptr, Props[p].Path))
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("SpawnAAAUrbanClutter_%d"), p));
				C->SetupAttachment(RootComponent);
				C->SetStaticMesh(PM);
				C->SetWorldLocation(Props[p].Loc);
				C->SetWorldRotation(FRotator(0.f, Props[p].Yaw, 0.f));
				C->SetWorldScale3D(FVector(Props[p].Scale));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetCastShadow(false);
				C->RegisterComponent();
			}
		}
	}
}

int32 ALittleMexicoCity::FindNearbyShop(const FVector& WorldLoc, float Radius) const
{
	int32 Best = -1;
	float BestDist = Radius;
	for (int32 i = 0; i < ShopZones.Num(); ++i)
	{
		const float D = FVector::Dist2D(WorldLoc, ShopZones[i].Location);
		if (D < BestDist)
		{
			BestDist = D;
			Best = i;
		}
	}
	return Best;
}

FString ALittleMexicoCity::GetShopPrompt(int32 ShopIndex, bool bDriving) const
{
	if (!ShopZones.IsValidIndex(ShopIndex)) return FString();
	const FString& T = ShopZones[ShopIndex].Type;
	if (T == TEXT("Gun"))      return TEXT("[E] AMMU-706 GUN STORE \u2014 Buy/Cycle Weapons & Refill Ammo");
	if (T == TEXT("Clothing")) return TEXT("[E] 706 DRIP CLOTHING \u2014 Change Outfit");
	if (T == TEXT("Garage"))   return bDriving ? TEXT("[E] 706 GARAGE \u2014 Full Repair + Custom Respray   |   [F] Exit Car") : TEXT("[E] 706 GARAGE \u2014 Full Repair + Custom Respray Nearest Car");
	if (T == TEXT("Food"))     return TEXT("[E] TACOS EL REY \u2014 Restore 100% Health + Armor");
	if (T == TEXT("Health"))   return TEXT("[E] 706 PHARMACY \u2014 Restore 100% Health + Armor");
	return FString();
}

bool ALittleMexicoCity::TryInteractOnFoot(ABaileyCharacter* Bailey, AGTA7GameMode* GM)
{
	if (!Bailey || !GM) return false;
	const int32 Idx = FindNearbyShop(Bailey->GetActorLocation(), ShopRadius);
	if (Idx < 0) return false;

	const FShopZone& Z = ShopZones[Idx];
	if (Z.Type == TEXT("Gun"))
	{
		Bailey->CycleGunStore(GM);
	}
	else if (Z.Type == TEXT("Clothing"))
	{
		Bailey->CycleOutfit(GM);
	}
	else if (Z.Type == TEXT("Garage"))
	{
		AGTA7Vehicle* Best = nullptr;
		float BestDist = 1600.f;
		for (TActorIterator<AGTA7Vehicle> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist2D(It->GetActorLocation(), Z.Location);
			if (D < BestDist) { BestDist = D; Best = *It; }
		}
		if (Best)
		{
			Best->RepairAndRespray();
			GM->ShowShopNotice(TEXT("706 GARAGE"), FString::Printf(TEXT("%s \u2014 Full repair + custom gloss respray done!"), *Best->GetVehicleName()));
		}
		else
		{
			GM->ShowShopNotice(TEXT("706 GARAGE"), TEXT("Pull a car up to the bay for a full repair & respray."));
		}
	}
	else
	{
		Bailey->RestoreVitals();
		GM->ShowShopNotice(Z.Name, TEXT("Health & Armor restored to 100%."));
	}
	return true;
}

bool ALittleMexicoCity::TryInteractDriving(AGTA7Vehicle* Car, AGTA7GameMode* GM)
{
	if (!Car || !GM) return false;
	for (int32 i = 0; i < ShopZones.Num(); ++i)
	{
		if (ShopZones[i].Type == TEXT("Garage") && FVector::Dist2D(Car->GetActorLocation(), ShopZones[i].Location) < GarageDriveRadius)
		{
			Car->RepairAndRespray();
			GM->ShowShopNotice(TEXT("706 GARAGE"), FString::Printf(TEXT("%s \u2014 Full repair + custom gloss respray done!"), *Car->GetVehicleName()));
			return true;
		}
	}
	return false;
}

void ALittleMexicoCity::SetMissionBeacon(const FVector& WorldPos, bool bVisible)
{
	if (!BeaconPillar) return;
	BeaconPillar->SetWorldLocation(FVector(WorldPos.X, WorldPos.Y, CityZ + 900.f));
	BeaconPillar->SetVisibility(bVisible);
}

void ALittleMexicoCity::TriggerPedestriansFlee(const FVector& ShotOrigin)
{
	for (FGTA7Pedestrian& P : Pedestrians)
	{
		if (!P.Body) continue;
		FVector Loc = P.Body->GetComponentLocation();
		if (FVector::Dist(Loc, ShotOrigin) < 3500.f)
		{
			P.bFleeing = true;
			P.FleeTimer = 8.f;
			FVector Away = (Loc - ShotOrigin);
			Away.Z = 0.f;
			if (!Away.IsNearlyZero()) P.WalkDir = Away.GetSafeNormal();
		}
	}
}

void ALittleMexicoCity::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	for (FGTA7Pedestrian& P : Pedestrians)
	{
		if (!P.Body) continue;
		// Realistic human pace: 150 cm/s walk, 330 cm/s jog when fleeing (matches the stride, no skating)
		if (P.bIdle && !P.bFleeing)
		{
			continue; // neighbors chatting at home stay put in their idle pose
		}
		float MoveSpd = P.bFleeing ? 330.f : P.Speed;
		if (P.bFleeing && !P.bIdle)
		{
			P.Body->SetPlayRate(MoveSpd / 330.f); // jog cycle matches the flee speed
		}
		else if (!P.bIdle)
		{
			P.Body->SetPlayRate(P.Speed / 145.f);
		}
		FVector Loc = P.Body->GetComponentLocation() + P.WalkDir * (MoveSpd * DeltaTime);
		if (P.bFleeing)
		{
			P.FleeTimer -= DeltaTime;
			if (P.FleeTimer <= 0.f) P.bFleeing = false;
		}
		else if (FVector::Dist2D(Loc, P.BasePos) > P.WalkRange)
		{
			P.WalkDir *= -1.f;
		}
		if (bSoulCityMap)
		{
			// Walk the real Soul: City street: follow the ground, turn back at walls and ledges
			const FVector Cur = P.Body->GetComponentLocation();
			if (FVector::Dist2D(Loc, SoulSpawnLocation) > 4500.f)
			{
				P.WalkDir *= -1.f;
				Loc = Cur;
			}
			float GZ = 0.f;
			if (TraceSoulGround(Loc, Cur.Z + 120.f, GZ) && FMath::Abs(GZ + 1.f - Cur.Z) < 60.f)
			{
				Loc.Z = GZ + 1.f;
			}
			else
			{
				P.WalkDir *= -1.f;
				Loc = Cur;
			}
		}
		else
		{
			Loc.X = FMath::Clamp(Loc.X, -13500.f, 13500.f);
			Loc.Y = FMath::Clamp(Loc.Y, -12500.f, 12500.f);
			Loc.Z = CityZ + 20.f; // feet flush on sidewalk top
		}
		P.Body->SetWorldLocation(Loc);
		float FaceYaw = P.WalkDir.Rotation().Yaw - 90.f;
		P.Body->SetWorldRotation(FRotator(0.f, FaceYaw, 0.f));
	}

	// Living Neighborhood wildlife & pets: gentle motion, no shadows
	LivingTime += DeltaTime;
	for (FLivingCreature& C : LivingCreatures)
	{
		if (!C.Body) continue;
		C.Phase += DeltaTime;
		if (C.Kind == 2)
		{
			// Birds glide in slow circles overhead with a soft wing bob
			const float Ang = C.Phase * C.Speed;
			const FVector Loc(C.Center.X + FMath::Cos(Ang) * C.Radius, C.Center.Y + FMath::Sin(Ang) * C.Radius, C.Center.Z + C.Height + FMath::Sin(C.Phase * 2.2f) * 35.f);
			C.Body->SetWorldLocation(Loc);
			const float TangentYaw = FMath::RadiansToDegrees(Ang + PI * 0.5f);
			C.Body->SetWorldRotation(FRotator(0.f, TangentYaw - C.MeshFrontYaw, FMath::Sin(C.Phase * 1.3f) * 12.f));
			continue;
		}
		// Ground animals amble back and forth, pausing now and then to graze / sniff
		const float Cycle = FMath::Fmod(C.Phase, 9.f);
		const bool bPaused = (C.Kind == 3) ? (Cycle > 5.5f) : (Cycle > 7.2f);
		FVector Loc = C.Body->GetComponentLocation();
		if (!bPaused)
		{
			Loc += C.Dir * (C.Speed * DeltaTime);
			if (FVector::Dist2D(Loc, C.Center) > C.Range)
			{
				C.Dir *= -1.f;
			}
		}
		Loc.Z = CityZ + 4.f;
		C.Body->SetWorldLocation(Loc);
		C.Body->SetWorldRotation(FRotator(0.f, C.Dir.Rotation().Yaw - C.MeshFrontYaw, 0.f));
	}
}

// =====================================================================
//  LIVING NEIGHBORHOOD PACK  (/Game/LittleMexico/LivingWorld/)
//  8 houses, 2 yard sales, dogs, cats, birds, deer + hometown locals.
//  Every asset is null-checked: if the pack is not imported yet the city
//  still builds and runs exactly as before.
// =====================================================================
static UStaticMesh* LoadLivingWorldMesh(const TCHAR* AssetName)
{
	const FString N(AssetName);
	const FString Candidates[] = {
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/%s/StaticMeshes/%s.%s"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/%s/%s.%s"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/%s.%s"), *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/StaticMeshes/%s.%s"), *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/%s/StaticMeshes/%s_0.%s_0"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/%s/StaticMeshes/SM_%s.SM_%s"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/Models/%s/StaticMeshes/%s.%s"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/LivingWorld/Models/%s.%s"), *N, *N)
	};
	for (const FString& Path : Candidates)
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path))
		{
			return M;
		}
	}
	return nullptr;
}

void ALittleMexicoCity::BuildLivingNeighborhood()
{
	LivingCreatures.Empty();
	LivingHouseCount = 0;

	UStaticMesh* Ranch = LoadLivingWorldMesh(TEXT("house_ranch"));
	UStaticMesh* Craftsman = LoadLivingWorldMesh(TEXT("house_craftsman"));
	UStaticMesh* YardSale = LoadLivingWorldMesh(TEXT("yard_sale"));
	UStaticMesh* Dog = LoadLivingWorldMesh(TEXT("animal_dog"));
	UStaticMesh* Cat = LoadLivingWorldMesh(TEXT("animal_cat"));
	UStaticMesh* Bird = LoadLivingWorldMesh(TEXT("animal_bird"));
	UStaticMesh* Deer = LoadLivingWorldMesh(TEXT("animal_deer"));

	// Houses are authored in meters, front porch facing glTF +Z == UE +Y.
	// South residential street: south of the +8200 avenue, porches face north (-Y) toward the street.
	// North residential street: north of the far apartment row, porches face south (+Y) toward town.
	struct FHouseDef { float X; float Y; float FacingYaw; bool bCraftsman; };
	const FHouseDef Houses[] = {
		{ -10500.f, 11400.f, -90.f, false }, { -7000.f, 11400.f, -90.f, true },
		{ -3500.f,  11400.f, -90.f, false }, {     0.f, 11400.f, -90.f, true },
		{ -9000.f, -12800.f,  90.f, true },  { -5500.f, -12800.f,  90.f, false },
		{ -2000.f, -12800.f,  90.f, true },  {  1500.f, -12800.f,  90.f, false }
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Houses); ++i)
	{
		UStaticMesh* Mesh = Houses[i].bCraftsman ? (Craftsman ? Craftsman : Ranch) : (Ranch ? Ranch : Craftsman);
		if (!Mesh) continue;
		const FBox BB = Mesh->GetBoundingBox();
		const FVector LocalCenter((BB.Min.X + BB.Max.X) * 0.5f, (BB.Min.Y + BB.Max.Y) * 0.5f, BB.Min.Z);
		const FRotator Rot(0.f, Houses[i].FacingYaw - 90.f, 0.f);
		const FVector Loc = FVector(Houses[i].X, Houses[i].Y, CityZ) - Rot.RotateVector(LocalCenter);
		if (UStaticMeshComponent* H = SpawnRealMesh(Mesh, Loc, Rot, FVector(1.f), true))
		{
			// Solid, so Bailey can't walk through the houses
			H->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			H->SetCollisionResponseToAllChannels(ECR_Block);
			++LivingHouseCount;
		}
		FBuildingFootprint FP;
		FP.Location = FVector(Houses[i].X, Houses[i].Y, CityZ);
		FP.Size = FVector2D(1500.f, 1300.f);
		BuildingFootprints.Add(FP);
	}

	// 2 weekend yard sales in front driveways (front faces the street)
	if (YardSale)
	{
		SpawnRealMesh(YardSale, FVector(-7000.f, 10350.f, CityZ + 2.f), FRotator(0.f, -90.f - 90.f, 0.f), FVector(1.f), false);
		SpawnRealMesh(YardSale, FVector(-5500.f, -11700.f, CityZ + 2.f), FRotator(0.f, 90.f - 90.f, 0.f), FVector(1.f), false);
	}

	auto AddCreature = [&](UStaticMesh* Mesh, int32 Kind, const FVector& At, const FVector& Dir, float Range, float Speed, float Radius, float Height, float Phase)
	{
		if (!Mesh) return;
		UStaticMeshComponent* C = SpawnRealMesh(Mesh, At, FRotator(0.f, Dir.Rotation().Yaw - 90.f, 0.f), FVector(1.f), false);
		if (!C) return;
		C->SetCastShadow(false);
		FLivingCreature Info;
		Info.Body = C;
		Info.Center = At;
		Info.Dir = Dir.GetSafeNormal();
		Info.Range = Range;
		Info.Speed = Speed;
		Info.Radius = Radius;
		Info.Height = Height;
		Info.Phase = Phase;
		Info.Kind = Kind;
		LivingCreatures.Add(Info);
	};

	const float G = CityZ + 4.f;
	// 4 neighborhood dogs trotting along residential yards / sidewalks
	AddCreature(Dog, 0, FVector(-9800.f, 10400.f, G), FVector(1.f, 0.f, 0.f), 700.f, 120.f, 0.f, 0.f, 0.0f);
	AddCreature(Dog, 0, FVector(-2600.f, 10500.f, G), FVector(-1.f, 0.f, 0.f), 650.f, 105.f, 0.f, 0.f, 1.5f);
	AddCreature(Dog, 0, FVector(-8200.f, -11750.f, G), FVector(1.f, 0.f, 0.f), 600.f, 115.f, 0.f, 0.f, 3.0f);
	AddCreature(Dog, 0, FVector(-400.f, -11650.f, G), FVector(-1.f, 0.f, 0.f), 650.f, 100.f, 0.f, 0.f, 4.5f);

	// 4 neighborhood cats prowling near porches & alleys
	AddCreature(Cat, 1, FVector(-10600.f, 10650.f, G), FVector(0.f, 1.f, 0.f), 350.f, 60.f, 0.f, 0.f, 0.5f);
	AddCreature(Cat, 1, FVector(-3300.f, 10600.f, G), FVector(1.f, 0.f, 0.f), 400.f, 55.f, 0.f, 0.f, 2.0f);
	AddCreature(Cat, 1, FVector(-9100.f, -12050.f, G), FVector(1.f, 0.f, 0.f), 350.f, 65.f, 0.f, 0.f, 3.5f);
	AddCreature(Cat, 1, FVector(1600.f, -12000.f, G), FVector(-1.f, 0.f, 0.f), 350.f, 50.f, 0.f, 0.f, 5.0f);

	// 6 birds circling overhead across the golden-hour sky
	AddCreature(Bird, 2, FVector(-6000.f, 9000.f, CityZ), FVector(1.f, 0.f, 0.f), 0.f, 0.22f, 1800.f, 2600.f, 0.0f);
	AddCreature(Bird, 2, FVector(-6000.f, 9000.f, CityZ), FVector(1.f, 0.f, 0.f), 0.f, 0.25f, 2300.f, 2900.f, 2.1f);
	AddCreature(Bird, 2, FVector(-3000.f, -10000.f, CityZ), FVector(1.f, 0.f, 0.f), 0.f, -0.20f, 2000.f, 3100.f, 4.2f);
	AddCreature(Bird, 2, FVector(2000.f, 0.f, CityZ), FVector(1.f, 0.f, 0.f), 0.f, 0.18f, 3200.f, 3600.f, 1.0f);
	AddCreature(Bird, 2, FVector(2000.f, 0.f, CityZ), FVector(1.f, 0.f, 0.f), 0.f, -0.21f, 3800.f, 4000.f, 3.3f);
	AddCreature(Bird, 2, FVector(-1000.f, 11000.f, CityZ), FVector(1.f, 0.f, 0.f), 0.f, 0.24f, 1500.f, 2400.f, 5.4f);

	// 4 whitetail deer grazing in outer backyards & grassy lots
	AddCreature(Deer, 3, FVector(-10400.f, 13400.f, G), FVector(1.f, 0.f, 0.f), 500.f, 45.f, 0.f, 0.f, 0.0f);
	AddCreature(Deer, 3, FVector(-3600.f, 13600.f, G), FVector(-1.f, 0.f, 0.f), 500.f, 40.f, 0.f, 0.f, 2.5f);
	AddCreature(Deer, 3, FVector(-8800.f, -14600.f, G), FVector(1.f, 0.f, 0.f), 450.f, 42.f, 0.f, 0.f, 4.0f);
	AddCreature(Deer, 3, FVector(1400.f, -14700.f, G), FVector(-1.f, 0.f, 0.f), 450.f, 38.f, 0.f, 0.f, 6.0f);

	SpawnHometownLocals();
}

void ALittleMexicoCity::SpawnHometownLocals()
{
	// 6 locals hanging out in pairs, facing each other, idling like neighbors chatting at home.
	// 14 walking pedestrians + 6 locals = 20 animated NPCs, all shadowless for 60 FPS on MacBook Neo.
	struct FLocalDef { float X; float Y; float FaceYaw; };
	const FLocalDef Locals[] = {
		{ -1820.f, -1010.f,   0.f }, { -1680.f, -1010.f, 180.f },   // Tacos El Rey sidewalk
		{ -3470.f,   980.f,   0.f }, { -3330.f,   980.f, 180.f },   // 706 Garage front
		{ -7000.f, 10220.f,  90.f }, { -7000.f, 10090.f, -90.f }    // south yard sale
	};
	const FLinearColor LocalColors[] = {
		FLinearColor(0.20f, 0.24f, 0.34f, 1.f), FLinearColor(0.46f, 0.20f, 0.18f, 1.f),
		FLinearColor(0.22f, 0.32f, 0.24f, 1.f), FLinearColor(0.50f, 0.40f, 0.26f, 1.f),
		FLinearColor(0.16f, 0.16f, 0.18f, 1.f), FLinearColor(0.36f, 0.24f, 0.34f, 1.f)
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Locals); ++i)
	{
		USkeletalMeshComponent* Ped = NewObject<USkeletalMeshComponent>(this, *FString::Printf(TEXT("HometownLocal_%d"), i));
		Ped->SetupAttachment(RootComponent);
		const TCHAR* MixamoPaths[3] = {
			TEXT("/Game/LittleMexico/Mixamo/Ch37_nonPBR/Ch37_nonPBR.Ch37_nonPBR"),
			TEXT("/Game/LittleMexico/Mixamo/Ch33_nonPBR/Ch33_nonPBR.Ch33_nonPBR"),
			TEXT("/Game/LittleMexico/Mixamo/Ch28_nonPBR/Ch28_nonPBR.Ch28_nonPBR")
		};
		const TCHAR* MixamoKeys[3] = { TEXT("Ch37"), TEXT("Ch33"), TEXT("Ch28") };
		USkeletalMesh* MixMesh = LoadObject<USkeletalMesh>(nullptr, MixamoPaths[i % 3]);
		const bool bIsMixamo = (MixMesh != nullptr);
		USkeletalMesh* UseMesh = bIsMixamo ? MixMesh : ((i % 2 == 0) ? QuinnMesh : MannyMesh);
		if (!UseMesh) UseMesh = MannyMesh ? MannyMesh : QuinnMesh;
		if (UseMesh)
		{
			Ped->SetSkeletalMesh(UseMesh);
			if (bIsMixamo) Ped->EmptyOverrideMaterials();
		}
		Ped->SetWorldLocation(FVector(Locals[i].X, Locals[i].Y, CityZ + 20.f));
		Ped->SetWorldRotation(FRotator(0.f, Locals[i].FaceYaw - 90.f, 0.f));
		Ped->SetWorldScale3D(FVector(bIsMixamo ? 0.98f : 1.0f));
		Ped->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ped->SetCastShadow(false);
		Ped->RegisterComponent();
		if (bIsMixamo)
		{
			FString IPath = FString::Printf(TEXT("/Game/LittleMexico/Mixamo/Anims/%s/Idle.Idle"), MixamoKeys[i % 3]);
			if (UAnimSequence* MIdle = LoadObject<UAnimSequence>(nullptr, *IPath))
			{
				Ped->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				Ped->PlayAnimation(MIdle, true);
				Ped->TickAnimation(0.15f * (i + 1), false);
				Ped->RefreshBoneTransforms();
			}
		}
		else
		{
			if (UnarmedAnimClass)
			{
				Ped->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				Ped->SetAnimInstanceClass(UnarmedAnimClass);
			}
			DressPedestrian(Ped, i + 3);
		}

		FGTA7Pedestrian Info;
		Info.Body = Ped;
		Info.BasePos = FVector(Locals[i].X, Locals[i].Y, CityZ + 20.f);
		Info.WalkDir = FVector(1.f, 0.f, 0.f);
		Info.Speed = 105.f;
		Info.bIdle = true;
		Pedestrians.Add(Info);
	}
}
