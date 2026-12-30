#include "BaileyCharacter.h"
#include "GTA7Vehicle.h"
#include "GTA7GameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimMontage.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "LittleMexicoCity.h"
#include "EngineUtils.h"
#include "GTA7HUD.h"

ABaileyCharacter::ABaileyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// 6'1" (185 cm) Bailey Jones
	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.5f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 500.f, 0.f);
	// Grounded GTA-style footing: quick but weighty starts, firm stops, no ice-skating.
	GetCharacterMovement()->MaxAcceleration = 1500.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1700.f;
	GetCharacterMovement()->GroundFriction = 7.5f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.0f;
	// Grounded, realistic ~2 ft athletic human jump
	GetCharacterMovement()->JumpZVelocity = 400.f;
	GetCharacterMovement()->GravityScale = 1.35f;
	GetCharacterMovement()->AirControl = 0.30f;
	GetCharacterMovement()->MaxWalkSpeed = 360.f;

	// Load real UE 5.9 Manny Mannequin + Unarmed AnimBP + Pistol Fire Montage
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (MannyMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MannyMesh.Object);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.5f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetRelativeScale3D(FVector(1.03f)); // 6'1" stature
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimBP(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (AnimBP.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(AnimBP.Class);
	}

	static ConstructorHelpers::FObjectFinder<UAnimMontage> FireM(TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Fire_Montage.MM_Pistol_Fire_Montage"));
	if (FireM.Succeeded())
	{
		PistolFireMontage = FireM.Object;
	}

	// Smooth GTA Third-Person SpringArm Camera
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 440.f;
	CameraBoom->SocketOffset = FVector(0.f, 52.f, 50.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;
	CameraBoom->CameraLagMaxDistance = 60.f;
	// Instant 360 look: rotation lag made the view trail and wobble behind the mouse/trackpad.
	CameraBoom->bEnableCameraRotationLag = false;
	// Soul: City is full of thin props, fences and wires; the default camera probe kept snapping the
	// boom in and out against them (visible shake). Pull in only for solid walls/buildings.
	CameraBoom->ProbeSize = 10.f;
	CameraBoom->ProbeChannel = ECC_WorldStatic;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 78.f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereF(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeF(TEXT("/Engine/BasicShapes/Cube.Cube"));

	// Jet-black beanie attached to head socket
	BeanieMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeanieMesh"));
	BeanieMesh->SetupAttachment(GetMesh(), TEXT("head"));
	if (SphereF.Succeeded()) BeanieMesh->SetStaticMesh(SphereF.Object);
	BeanieMesh->SetRelativeLocation(FVector(6.f, 0.f, 0.f));
	BeanieMesh->SetRelativeScale3D(FVector(0.23f, 0.21f, 0.21f));
	BeanieMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Compact matte-black Glock attached to right hand
	GlockSlide = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlockSlide"));
	GlockSlide->SetupAttachment(GetMesh(), TEXT("hand_r"));
	if (CubeF.Succeeded()) GlockSlide->SetStaticMesh(CubeF.Object);
	GlockSlide->SetRelativeLocation(FVector(12.f, 3.f, 4.f));
	GlockSlide->SetRelativeScale3D(FVector(0.20f, 0.036f, 0.048f));
	GlockSlide->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GlockGrip = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlockGrip"));
	GlockGrip->SetupAttachment(GlockSlide);
	if (CubeF.Succeeded()) GlockGrip->SetStaticMesh(CubeF.Object);
	GlockGrip->SetRelativeLocation(FVector(-32.f, 0.f, -55.f));
	GlockGrip->SetRelativeRotation(FRotator(-14.f, 0.f, 0.f));
	GlockGrip->SetRelativeScale3D(FVector(0.32f, 0.85f, 1.85f));
	GlockGrip->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
	MuzzleLight->SetupAttachment(GlockSlide);
	MuzzleLight->SetRelativeLocation(FVector(60.f, 0.f, 5.f));
	MuzzleLight->SetLightColor(FLinearColor(1.0f, 0.65f, 0.2f));
	MuzzleLight->SetIntensity(0.f);
	MuzzleLight->SetAttenuationRadius(450.f);

	// Realism pack attachments (meshes assigned in BeginPlay once the imported assets are known to exist)
	RealHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RealHead"));
	RealHead->SetupAttachment(GetMesh(), TEXT("head"));
	RealHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RealHead->SetVisibility(false);

	RealGlock = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RealGlock"));
	RealGlock->SetupAttachment(GetMesh(), TEXT("hand_r"));
	RealGlock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RealGlock->SetVisibility(false);

	SneakerL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SneakerL"));
	SneakerL->SetupAttachment(GetMesh(), TEXT("foot_l"));
	SneakerL->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SneakerL->SetVisibility(false);

	SneakerR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SneakerR"));
	SneakerR->SetupAttachment(GetMesh(), TEXT("foot_r"));
	SneakerR->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SneakerR->SetVisibility(false);
}

static UStaticMesh* LoadBaileyRealismMesh(const TCHAR* AssetName)
{
	const FString N(AssetName);
	const FString Candidates[] = {
		FString::Printf(TEXT("/Game/LittleMexico/Realism/Characters/%s/%s/StaticMeshes/%s.%s"), *N, *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/Characters/%s/StaticMeshes/%s.%s"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/Characters/%s/%s.%s"), *N, *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/Characters/%s.%s"), *N, *N),
		FString::Printf(TEXT("/Game/LittleMexico/Realism/Characters/StaticMeshes/%s.%s"), *N, *N)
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

void ABaileyCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Apply Bailey's signature Jet-Black Fit PBR material across Manny slots + beanie + Glock
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat)
	{
		UMaterialInstanceDynamic* JetBlack = UMaterialInstanceDynamic::Create(BaseMat, this);
		JetBlack->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.025f, 0.025f, 0.03f, 1.f));
		UMaterialInstanceDynamic* MatteGun = UMaterialInstanceDynamic::Create(BaseMat, this);
		MatteGun->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.055f, 0.06f, 1.f));

		for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i)
		{
			GetMesh()->SetMaterial(i, JetBlack);
		}
		BeanieMesh->SetMaterial(0, JetBlack);
		GlockSlide->SetMaterial(0, MatteGun);
		GlockGrip->SetMaterial(0, JetBlack);
		OutfitMID = JetBlack;

		// Textured jet-black fabric if the realism clothing material was created by import_realism.py
		if (UMaterialInterface* ClothMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LittleMexico/Realism/Characters/MI_Bailey_JetBlack.MI_Bailey_JetBlack")))
		{
			OutfitMID = UMaterialInstanceDynamic::Create(ClothMat, this);
			for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i)
			{
				GetMesh()->SetMaterial(i, OutfitMID);
			}
		}
	}

	// Real human face + jet-black knit beanie, covering the mannequin head
	if (RealHead)
	{
		if (UStaticMesh* HeadMesh = LoadBaileyRealismMesh(TEXT("bailey_head_beanie")))
		{
			RealHead->SetStaticMesh(HeadMesh);
			// Mannequin head bone +X points up the skull; imported glTF up (+Y) becomes UE +Z, face +Z -> UE +Y
			RealHead->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
			RealHead->SetRelativeLocation(FVector(-4.f, 0.f, 0.f));
			RealHead->SetRelativeScale3D(FVector(1.12f));
			RealHead->SetVisibility(true);
			if (BeanieMesh) BeanieMesh->SetVisibility(false);
		}
	}

	// Detailed matte-black Glock 19 (slide serrations, trigger guard, textured grip, sights)
	if (RealGlock)
	{
		if (UStaticMesh* GunMesh = LoadBaileyRealismMesh(TEXT("bailey_glock19")))
		{
			RealGlock->SetStaticMesh(GunMesh);
			RealGlock->SetRelativeLocation(FVector(-9.f, 4.f, -2.f));
			RealGlock->SetRelativeRotation(FRotator(0.f, -90.f, 90.f));
			RealGlock->SetRelativeScale3D(FVector(1.f));
			RealGlock->SetVisibility(true);
			if (GlockSlide) GlockSlide->SetVisibility(false);
			if (GlockGrip) GlockGrip->SetVisibility(false);
			if (MuzzleLight) MuzzleLight->AttachToComponent(RealGlock, FAttachmentTransformRules::KeepRelativeTransform);
			if (MuzzleLight) MuzzleLight->SetRelativeLocation(FVector(13.f, 0.f, 1.2f));
		}
	}

	// Black low-top sneakers
	if (UStaticMesh* Shoe = LoadBaileyRealismMesh(TEXT("bailey_sneakers")))
	{
		UStaticMeshComponent* Shoes[2] = { SneakerL, SneakerR };
		for (UStaticMeshComponent* S : Shoes)
		{
			if (!S) continue;
			S->SetStaticMesh(Shoe);
			S->SetRelativeScale3D(FVector(1.f));
			S->SetVisibility(true);
		}
	}

	// Bailey = the clean, verified full-color Mixamo Ch28 rig. The Humanoit Fitted_body mesh is
	// intentionally NOT used: its A-pose bind was skinned to the T-pose Mixamo skeleton and twisted
	// the body in-game.
	USkeletalMesh* MixamoBailey = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/LittleMexico/Mixamo/Ch28_nonPBR/Ch28_nonPBR.Ch28_nonPBR"));
	const bool bHumanoitBailey = false;
	if (MixamoBailey)
	{
		GetMesh()->SetSkeletalMesh(MixamoBailey);
		GetMesh()->EmptyOverrideMaterials();
		// Ch28 pivot sits at the soles: capsule half-height 92.5 puts the shoes flush on the ground.
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.5f));
		GetMesh()->SetRelativeScale3D(FVector(1.04f)); // 6'1" Bailey
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		if (RealHead) RealHead->SetVisibility(false);
		if (BeanieMesh) BeanieMesh->SetVisibility(false);
		if (SneakerL) SneakerL->SetVisibility(false);
		if (SneakerR) SneakerR->SetVisibility(false);
		if (GlockSlide) GlockSlide->SetVisibility(false);
		if (GlockGrip) GlockGrip->SetVisibility(false);
		if (RealGlock)
		{
			RealGlock->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("RightHand"));
			RealGlock->SetRelativeLocation(FVector(0.f, 9.5f, 3.5f));
			RealGlock->SetRelativeRotation(FRotator(0.f, 90.f, 90.f));
			RealGlock->SetRelativeScale3D(FVector(0.88f));
			RealGlock->SetVisibility(false);
		}
		AnimIdle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/LittleMexico/Mixamo/Anims/Ch28/Idle.Idle"));
		AnimWalk = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/LittleMexico/Mixamo/Anims/Ch28/Walking.Walking"));
		AnimRun  = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/LittleMexico/Mixamo/Anims/Ch28/Running.Running"));
		AnimJump = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/LittleMexico/Mixamo/Anims/Ch28/Jumping.Jumping"));
		if (AnimIdle)
		{
			GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			GetMesh()->PlayAnimation(AnimIdle, true);
			GetMesh()->TickAnimation(0.05f, false);
			GetMesh()->RefreshBoneTransforms();
			CurrentAnimState = 0;
		}
		// Attach Bailey's signature jet-black knit beanie cleanly on Mixamo head
		if (BeanieMesh)
		{
			BeanieMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("Head"));
			BeanieMesh->SetRelativeLocation(FVector(0.f, 15.5f, 2.5f));
			BeanieMesh->SetRelativeRotation(FRotator::ZeroRotator);
			BeanieMesh->SetRelativeScale3D(FVector(0.24f, 0.17f, 0.24f));
			BeanieMesh->SetHiddenInGame(true);
			BeanieMesh->SetVisibility(false);
		}
		// Humanoit hair cards imported as a static mesh already placed in character space.
		// Parent to the mesh component (not the Head bone) so the baked placement stays aligned.
		if (bHumanoitBailey)
		{
			if (UStaticMesh* HairCards = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/LittleMexico/Characters/BaileyHumanoit/Baked_hair_cards.Baked_hair_cards")))
			{
				UStaticMeshComponent* HairComp = NewObject<UStaticMeshComponent>(this, TEXT("BaileyHairCards"));
				HairComp->SetStaticMesh(HairCards);
				HairComp->SetupAttachment(GetMesh());
				HairComp->SetRelativeLocation(FVector::ZeroVector);
				HairComp->SetRelativeRotation(FRotator::ZeroRotator);
				HairComp->SetRelativeScale3D(FVector(1.f));
				HairComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				HairComp->RegisterComponent();
			}
		}
	}
}


namespace GTA7Weapons
{
	static const TCHAR* Names[4] = { TEXT("GLOCK 19"), TEXT("MICRO SMG"), TEXT("CARBINE RIFLE"), TEXT("TACTICAL SHOTGUN") };
	static const int32 Prices[4] = { 0, 250, 600, 450 };
	static const int32 MagSize[4] = { 15, 30, 30, 8 };
	static const int32 ReserveMax[4] = { 90, 180, 150, 40 };
	static const float Cooldown[4] = { 0.20f, 0.075f, 0.11f, 0.80f };
	static const float SpreadDeg[4] = { 0.35f, 1.8f, 0.25f, 5.5f };
	static const int32 Pellets[4] = { 1, 1, 1, 8 };
	static const TCHAR* Outfits[4] = { TEXT("JET-BLACK 706"), TEXT("CRIMSON STREET"), TEXT("MIDNIGHT LEATHER"), TEXT("CREAM & GOLD") };
}

FString ABaileyCharacter::GetWeaponName() const { return GTA7Weapons::Names[FMath::Clamp(CurrentWeapon, 0, 3)]; }
FString ABaileyCharacter::GetOutfitName() const { return GTA7Weapons::Outfits[FMath::Clamp(OutfitIndex, 0, 3)]; }
int32 ABaileyCharacter::GetWeaponMagSize() const { return GTA7Weapons::MagSize[FMath::Clamp(CurrentWeapon, 0, 3)];  }

void ABaileyCharacter::ApplyOutfit()
{
	if (!OutfitMID) return;
	FLinearColor Col(0.025f, 0.025f, 0.03f, 1.f);
	switch (OutfitIndex)
	{
	case 1: Col = FLinearColor(0.42f, 0.035f, 0.04f, 1.f); break;
	case 2: Col = FLinearColor(0.07f, 0.045f, 0.035f, 1.f); break;
	case 3: Col = FLinearColor(0.86f, 0.78f, 0.58f, 1.f); break;
	default: break;
	}
	OutfitMID->SetVectorParameterValue(TEXT("Color"), Col);
}

void ABaileyCharacter::CycleGunStore(AGTA7GameMode* GM)
{
	if (!GM) return;
	WeaponMag[CurrentWeapon] = MagAmmo;
	WeaponReserve[CurrentWeapon] = ReserveAmmo;

	const int32 Next = (CurrentWeapon + 1) % 4;
	if (!bWeaponOwned[Next])
	{
		if (GM->Cash < GTA7Weapons::Prices[Next])
		{
			GM->ShowShopNotice(TEXT("AMMU-706"), FString::Printf(TEXT("%s costs $%d - not enough cash."), GTA7Weapons::Names[Next], GTA7Weapons::Prices[Next]));
			return;
		}
		GM->Cash -= GTA7Weapons::Prices[Next];
		bWeaponOwned[Next] = true;
	}
	CurrentWeapon = Next;
	MagAmmo = GTA7Weapons::MagSize[CurrentWeapon];
	ReserveAmmo = GTA7Weapons::ReserveMax[CurrentWeapon];
	WeaponMag[CurrentWeapon] = MagAmmo;
	WeaponReserve[CurrentWeapon] = ReserveAmmo;

	// Visual length cue on the held weapon
	const float Len[4] = { 0.20f, 0.26f, 0.42f, 0.38f };
	if (GlockSlide) GlockSlide->SetRelativeScale3D(FVector(Len[CurrentWeapon], 0.036f, 0.048f));

	GM->ShowShopNotice(TEXT("AMMU-706"), FString::Printf(TEXT("%s equipped - ammo refilled %d / %d."), GTA7Weapons::Names[CurrentWeapon], MagAmmo, ReserveAmmo));
}

void ABaileyCharacter::CycleOutfit(AGTA7GameMode* GM)
{
	OutfitIndex = (OutfitIndex + 1) % 4;
	ApplyOutfit();
	if (GM) GM->ShowShopNotice(TEXT("706 DRIP"), FString::Printf(TEXT("Outfit: %s"), *GetOutfitName()));
}

void ABaileyCharacter::RestoreVitals()
{
	Health = 100.f;
	Armor = 100.f;
}

void ABaileyCharacter::UpdateNearbyVehicle()
{
	NearbyVehicle = nullptr;
	float BestDist = 440.f;
	for (TActorIterator<AGTA7Vehicle> It(GetWorld()); It; ++It)
	{
		AGTA7Vehicle* Car = *It;
		if (!Car || Car->IsOccupied()) continue;
		float D = FVector::Dist(GetActorLocation(), Car->GetActorLocation());
		if (D < BestDist)
		{
			BestDist = D;
			NearbyVehicle = Car;
		}
	}
}

void ABaileyCharacter::FireGlock()
{
	if (FireCooldown > 0.f) return;
	if (MagAmmo <= 0) { ReloadGlock(); return; }

	const int32 WIdx = FMath::Clamp(CurrentWeapon, 0, 3);
	MagAmmo--;
	FireCooldown = GTA7Weapons::Cooldown[WIdx];
	MuzzleTimer = 0.06f;
	MuzzleLight->SetIntensity(18000.f);

	if (PistolFireMontage && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Play(PistolFireMontage, 1.15f);
	}

	// Crisp camera recoil kick
	AddControllerPitchInput(WIdx == 3 ? -1.4f : (WIdx == 2 ? -0.85f : -0.65f));

	// Line trace from camera center
	FVector CamLoc = FollowCamera->GetComponentLocation();
	FVector CamFwd = FollowCamera->GetForwardVector();

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FVector MuzzleLoc = GlockSlide->GetComponentLocation() + GetActorForwardVector() * 18.f;

	// Weapon-specific spread + pellet count (shotgun fires 8 pellets)
	for (int32 Pellet = 0; Pellet < GTA7Weapons::Pellets[WIdx]; ++Pellet)
	{
		const FVector Dir = FMath::VRandCone(CamFwd, FMath::DegreesToRadians(GTA7Weapons::SpreadDeg[WIdx]));
		const FVector PelletEnd = CamLoc + Dir * ((WIdx == 3) ? 4500.f : 8000.f);
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CamLoc, PelletEnd, ECC_Visibility, Params);
		const FVector ImpactPt = bHit ? Hit.ImpactPoint : PelletEnd;

		// Golden bullet tracer + impact spark flash
		DrawDebugLine(GetWorld(), MuzzleLoc, ImpactPt, FColor(255, 220, 120), false, 0.08f, 0, 1.8f);
		if (bHit)
		{
			DrawDebugPoint(GetWorld(), ImpactPt, 14.f, FColor(255, 165, 50), false, 0.25f);
		}
	}

	if (AGTA7GameMode* GM = Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->OnPlayerFiredWeapon(GetActorLocation());
	}
}

void ABaileyCharacter::ReloadGlock()
{
	int32 Needed = GetWeaponMagSize() - MagAmmo;
	if (Needed <= 0 || ReserveAmmo <= 0) return;
	int32 Take = FMath::Min(Needed, ReserveAmmo);
	MagAmmo += Take;
	ReserveAmmo -= Take;
}

void ABaileyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (RealGlock)
	{
		RealGlock->SetVisibility(bIsAiming || FireCooldown > 0.f);
	}
	if (AnimIdle && GetMesh())
	{
		const float Spd = GetVelocity().Size2D();
		const bool bInAir = GetCharacterMovement() && GetCharacterMovement()->IsFalling();
		int32 DesiredAnim = 0;
		if (bInAir && AnimJump) DesiredAnim = 3;
		else if (Spd > 380.f && AnimRun) DesiredAnim = 2;
		else if (Spd > 35.f && AnimWalk) DesiredAnim = 1;
		else DesiredAnim = 0;

		if (DesiredAnim != CurrentAnimState)
		{
			CurrentAnimState = DesiredAnim;
			UAnimSequence* Seq = (DesiredAnim == 3) ? AnimJump : (DesiredAnim == 2 ? AnimRun : (DesiredAnim == 1 ? AnimWalk : AnimIdle));
			if (Seq)
			{
				GetMesh()->PlayAnimation(Seq, DesiredAnim != 3);
				GetMesh()->SetPlayRate(DesiredAnim == 2 ? 1.15f : 1.0f);
			}
		}
	}

	if (FireCooldown > 0.f) FireCooldown -= DeltaTime;
	if (MuzzleTimer > 0.f)
	{
		MuzzleTimer -= DeltaTime;
		if (MuzzleTimer <= 0.f) MuzzleLight->SetIntensity(0.f);
	}

	AGTA7GameMode* GM = GetWorld() ? Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || (GM && GM->GameStateMode != EGTA7State::Playing))
	{
		bHasLastMousePos = false;
		return;
	}



	if (GM && GM->bAwaitingChapter3Choice)
	{
		if (PC->WasInputKeyJustPressed(EKeys::One)) GM->SelectChapter3Choice(1);
		if (PC->WasInputKeyJustPressed(EKeys::Two)) GM->SelectChapter3Choice(2);
	}

	// Smooth Mouse & Trackpad Camera Orbit + Arrow fallback
	// ROOT CAUSE of "can't look around" after 14b4ade: DefaultInput.ini sets the MouseX/MouseY axis
	// sensitivity to 0.07, and GetInputMouseDelta() returns that already-scaled value. The 0.02
	// "sub-pixel" deadzone added in 14b4ade therefore discarded every delta below ~0.29 raw pixels
	// per frame, so normal mouse/trackpad motion barely or never turned the camera.
	// Fix: no deadzone. Convert back to raw pixels, apply a degrees-per-pixel sensitivity close to the
	// original feel, and lightly smooth the look to remove jitter without feeling floaty.
	float MX = 0.f, MY = 0.f;
	PC->GetInputMouseDelta(MX, MY);
	float Sens = GM ? GM->MouseSensitivity : 1.0f;
	const float AxisSens = 0.07f; // MouseX/MouseY Sensitivity in Config/DefaultInput.ini
	float RawX = MX / AxisSens;
	float RawY = MY / AxisSens;
	// macOS fallback: if the hardware cursor is not captured (the arrow stays visible), the engine
	// reports no mouse delta. Track the cursor position instead so swiping still turns the camera.
	{
		const AGTA7HUD* HUD = Cast<AGTA7HUD>(PC->GetHUD());
		const bool bWheelOpen = HUD && HUD->IsWeaponWheelOpen();
		float CurX = 0.f, CurY = 0.f;
		if (bWheelOpen || !PC->GetMousePosition(CurX, CurY))
		{
			bHasLastMousePos = false;
		}
		else
		{
			if (FMath::Abs(RawX) < 1e-3f && FMath::Abs(RawY) < 1e-3f && bHasLastMousePos)
			{
				const float DX = CurX - LastMouseX;
				const float DY = CurY - LastMouseY;
				if (FMath::Abs(DX) <= 250.f && FMath::Abs(DY) <= 250.f)
				{
					RawX = DX;
					RawY = DY;
				}
			}
			LastMouseX = CurX;
			LastMouseY = CurY;
			bHasLastMousePos = true;
			int32 ViewW = 0, ViewH = 0;
			PC->GetViewportSize(ViewW, ViewH);
			if (ViewW > 300 && ViewH > 300 &&
				(CurX < 120.f || CurY < 120.f || CurX > ViewW - 120.f || CurY > ViewH - 120.f))
			{
				PC->SetMouseLocation(ViewW / 2, ViewH / 2);
				LastMouseX = float(ViewW / 2);
				LastMouseY = float(ViewH / 2);
			}
		}
	}
	const float TargetYaw = RawX * 0.065f * Sens;    // degrees this frame (was RawX * 0.07 * 0.85)
	const float TargetPitch = RawY * 0.052f * Sens;  // degrees this frame (was RawY * 0.07 * 0.70)
	const float SmoothAlpha = 1.f - FMath::Exp(-DeltaTime * 40.f);
	SmoothedLookYaw = FMath::Lerp(SmoothedLookYaw, TargetYaw, SmoothAlpha);
	SmoothedLookPitch = FMath::Lerp(SmoothedLookPitch, TargetPitch, SmoothAlpha);
	if (RawX == 0.f && FMath::Abs(SmoothedLookYaw) < 0.002f) SmoothedLookYaw = 0.f;
	if (RawY == 0.f && FMath::Abs(SmoothedLookPitch) < 0.002f) SmoothedLookPitch = 0.f;
	// Legacy input scales are 1.0 in UE 5.9, so these values are degrees. Same signs as before.
	if (SmoothedLookYaw != 0.f) AddControllerYawInput(SmoothedLookYaw);
	if (SmoothedLookPitch != 0.f) AddControllerPitchInput(-SmoothedLookPitch);
	// Keep the look pitch in a sane range so the spring arm never flips over the top or under the floor.
	{
		FRotator CR = PC->GetControlRotation();
		const float Pitch = FRotator::NormalizeAxis(CR.Pitch);
		const float Clamped = FMath::Clamp(Pitch, -60.f, 35.f);
		if (!FMath::IsNearlyEqual(Pitch, Clamped, 0.01f))
		{
			CR.Pitch = Clamped;
			PC->SetControlRotation(CR);
		}
	}
	if (PC->IsInputKeyDown(EKeys::Left))  AddControllerYawInput(-110.f * DeltaTime);
	if (PC->IsInputKeyDown(EKeys::Right)) AddControllerYawInput( 110.f * DeltaTime);

	// Aiming (Right-Click or Q)
	bIsAiming = PC->IsInputKeyDown(EKeys::RightMouseButton);
	bUseControllerRotationYaw = bIsAiming;
	GetCharacterMovement()->bOrientRotationToMovement = !bIsAiming;

	float TargetFOV = bIsAiming ? 54.f : 78.f;
	// Pulled back slightly so Bailey is framed head-to-toe (never cut off at the knees)
	float TargetArm = bIsAiming ? 200.f : 440.f;
	FVector TargetOffset = bIsAiming ? FVector(0.f, 68.f, 60.f) : FVector(0.f, 52.f, 50.f);
	FollowCamera->FieldOfView = FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 12.f);
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArm, DeltaTime, 12.f);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, TargetOffset, DeltaTime, 12.f);

	// Movement (WASD relative to camera)
	bool bSprinting = PC->IsInputKeyDown(EKeys::LeftShift) && !bIsAiming;
	GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? 220.f : (bSprinting ? 660.f : 360.f);

	const FRotator YawRot(0.f, PC->GetControlRotation().Yaw, 0.f);
	const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	if (PC->IsInputKeyDown(EKeys::W)) AddMovementInput(Fwd, 1.f);
	if (PC->IsInputKeyDown(EKeys::S)) AddMovementInput(Fwd, -1.f);
	if (PC->IsInputKeyDown(EKeys::D)) AddMovementInput(Right, 1.f);
	if (PC->IsInputKeyDown(EKeys::A)) AddMovementInput(Right, -1.f);

	// Jump (Space)
	if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) Jump();
	if (PC->WasInputKeyJustReleased(EKeys::SpaceBar)) StopJumping();

	// Fire Glock (Left-Click or G) & Reload (R)
	if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::G))
	{
		FireGlock();
	}
	if (PC->WasInputKeyJustPressed(EKeys::R))
	{
		ReloadGlock();
	}

	// Shops: E interacts with a storefront within 450 units (F still enters any nearby car)
	UpdateNearbyVehicle();
	bool bShopUsedE = false;
	if (GM && PC->WasInputKeyJustPressed(EKeys::E))
	{
		for (TActorIterator<ALittleMexicoCity> It(GetWorld()); It; ++It)
		{
			if (It->TryInteractOnFoot(this, GM)) { bShopUsedE = true; break; }
		}
	}

	// Steal / Enter any nearby vehicle (F or E)
	if (!bShopUsedE && NearbyVehicle && (PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::E)))
	{
		ActiveVehicle = NearbyVehicle;
		NearbyVehicle->EnterVehicle(this);
	}
}
