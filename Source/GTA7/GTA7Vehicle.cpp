#include "GTA7Vehicle.h"
#include "LittleMexicoCity.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "BaileyCharacter.h"
#include "GTA7GameMode.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "EngineUtils.h"
#include "GTA7HUD.h"

AGTA7Vehicle::AGTA7Vehicle()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeF(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeF.Succeeded()) CubeMesh = CubeF.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylF(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylF.Succeeded()) CylMesh = CylF.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatF(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatF.Succeeded()) BaseMat = MatF.Object;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->SetBoxExtent(FVector(230.f, 102.f, 68.f));
	CollisionBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = CollisionBox;

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(RootComponent);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 620.f;
	SpringArm->SetRelativeLocation(FVector(0.f, 0.f, 145.f));
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 8.5f;
	SpringArm->bEnableCameraRotationLag = true;
	SpringArm->CameraRotationLagSpeed = 7.f;
	SpringArm->ProbeChannel = ECC_WorldStatic;
	SpringArm->bDoCollisionTest = true;
	SpringArm->bUsePawnControlRotation = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
	Camera->FieldOfView = 78.f;

	SeatedDriverMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SeatedDriver"));
	SeatedDriverMesh->SetupAttachment(VisualRoot);
	if (CylMesh) SeatedDriverMesh->SetStaticMesh(CylMesh);
	SeatedDriverMesh->SetRelativeLocation(FVector(-12.f, -32.f, 62.f));
	SeatedDriverMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.55f));
	SeatedDriverMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SeatedDriverMesh->SetVisibility(false);
}

void AGTA7Vehicle::BeginPlay()
{
	Super::BeginPlay();
	CityBaseZ = GetActorLocation().Z - 68.f;
}

UStaticMeshComponent* AGTA7Vehicle::AddPart(const FName& Name, UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(VisualRoot);
	if (Mesh) Comp->SetStaticMesh(Mesh);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(Rot);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->RegisterComponent();
	if (BaseMat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Comp->SetMaterial(0, MID);
	}
	return Comp;
}

void AGTA7Vehicle::ConfigureStyle(EGTA7CarStyle InStyle, const FLinearColor& PaintColor, const FString& InDisplayName, bool bInTrafficAI)
{
	CarStyle = InStyle;
	VehicleDisplayName = InDisplayName;
	bTrafficAI = bInTrafficAI;

	switch (CarStyle)
	{
	case EGTA7CarStyle::RidgebackSports: MaxSpeed = 3900.f; Acceleration = 2400.f; TurnRate = 128.f; break;
	case EGTA7CarStyle::BlackCharger:    MaxSpeed = 3650.f; Acceleration = 2150.f; TurnRate = 118.f; break;
	case EGTA7CarStyle::StreetSedan:     MaxSpeed = 2900.f; Acceleration = 1650.f; TurnRate = 112.f; break;
	case EGTA7CarStyle::PickupTruck:     MaxSpeed = 2650.f; Acceleration = 1480.f; TurnRate = 102.f; break;
	case EGTA7CarStyle::CitySUV:         MaxSpeed = 2750.f; Acceleration = 1550.f; TurnRate = 105.f; break;
	}

	BuildCarMesh(PaintColor);
}

void AGTA7Vehicle::BuildCarMesh(const FLinearColor& PaintColor)
{
	FString FolderPath;
	switch (CarStyle)
	{
	case EGTA7CarStyle::RidgebackSports: FolderPath = TEXT("/Game/LittleMexico/CleanModels/ferrari/ferrari/StaticMeshes"); break;
	case EGTA7CarStyle::BlackCharger:    FolderPath = TEXT("/Game/LittleMexico/CleanModels/muscle/muscle/StaticMeshes"); break;
	case EGTA7CarStyle::StreetSedan:     FolderPath = TEXT("/Game/LittleMexico/CleanModels/family_sedan/family-sedan/StaticMeshes"); break;
	case EGTA7CarStyle::PickupTruck:     FolderPath = TEXT("/Game/LittleMexico/CleanModels/pickup/pickup/StaticMeshes"); break;
	case EGTA7CarStyle::CitySUV:         FolderPath = TEXT("/Game/LittleMexico/CleanModels/suv/suv/StaticMeshes"); break;
	}

	FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Assets;
	ARM.Get().ScanPathsSynchronous({ FolderPath }, true);
	ARM.Get().GetAssetsByPath(FName(*FolderPath), Assets, false);

	USceneComponent* CarModelRoot = NewObject<USceneComponent>(this, TEXT("CarModelRoot"));
	CarModelRoot->SetupAttachment(VisualRoot);
	CarModelRoot->RegisterComponent();

	FBox CombinedBox(ForceInit);
	int32 LoadedParts = 0;

	for (const FAssetData& AD : Assets)
	{
		UStaticMesh* SM = Cast<UStaticMesh>(AD.GetAsset());
		if (!SM) continue;
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("CarPart_%d"), LoadedParts));
		Part->SetupAttachment(CarModelRoot);
		Part->SetStaticMesh(SM);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(LoadedParts < 2);
		Part->RegisterComponent();
		{
			const FString PartName = AD.AssetName.ToString().ToLower();
			if (PartName.Contains(TEXT("body")) || PartName.Contains(TEXT("hood")) || PartName.Contains(TEXT("door")) || PartName.Contains(TEXT("boot")) || PartName.Contains(TEXT("fender")))
			{
				BodyPaintParts.Add(Part);
			}
		}

		// Tint primary body parts on non-Ferrari cars if desired, keep Ferrari's gorgeous native red/carbon/glass materials
		if (CarStyle != EGTA7CarStyle::RidgebackSports && BaseMat)
		{
			FString PName = AD.AssetName.ToString().ToLower();
			if (PName.Contains(TEXT("body")) || PName.Contains(TEXT("hood")) || PName.Contains(TEXT("door")) || PName.Contains(TEXT("boot")) || PName.Contains(TEXT("fender")))
			{
				UMaterialInstanceDynamic* PM = UMaterialInstanceDynamic::Create(BaseMat, this);
				PM->SetVectorParameterValue(TEXT("Color"), PaintColor);
				Part->SetMaterial(0, PM);
			}
		}

		FBox B = SM->GetBoundingBox();
		if (B.IsValid) CombinedBox += B;
		LoadedParts++;
	}

	if (LoadedParts > 0 && CombinedBox.IsValid)
	{
		FVector Size = CombinedBox.GetSize();
		float MaxHoriz = FMath::Max(Size.X, Size.Y);
		float TargetLen = (CarStyle == EGTA7CarStyle::PickupTruck) ? 510.f : ((CarStyle == EGTA7CarStyle::BlackCharger) ? 490.f : 465.f);
		float UniformScale = (MaxHoriz > 1.f) ? (TargetLen / MaxHoriz) : 1.0f;

		// Orient longest axis along +X (forward)
		float FinalYaw = (Size.Y > Size.X) ? 90.f : 0.f;
		FVector Center = CombinedBox.GetCenter();
		float BottomZ = CombinedBox.Min.Z;

		CarModelRoot->SetRelativeScale3D(FVector(UniformScale));
		CarModelRoot->SetRelativeRotation(FRotator(0.f, FinalYaw, 0.f));
		// Ground bottom of tires flush with CollisionBox bottom (-68 cm)
		FVector Offset = FRotator(0.f, FinalYaw, 0.f).RotateVector(FVector(-Center.X, -Center.Y, -BottomZ)) * UniformScale;
		Offset.Z -= 68.f;
		CarModelRoot->SetRelativeLocation(Offset);
	}
	else
	{
		// Safe fallback if folder empty
		AddPart(TEXT("FallbackChassis"), CubeMesh, FVector(0.f, 0.f, -8.f), FRotator::ZeroRotator, FVector(4.6f, 2.0f, 0.68f), PaintColor);
	}

	// Dark driver silhouette (visible when Bailey drives)
	if (BaseMat && SeatedDriverMesh)
	{
		UMaterialInstanceDynamic* DMID = UMaterialInstanceDynamic::Create(BaseMat, this);
		DMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.03f, 0.03f, 0.035f, 1.f));
		SeatedDriverMesh->SetMaterial(0, DMID);
	}
}

void AGTA7Vehicle::RepairAndRespray()
{
	static const FLinearColor Gloss[] = {
		FLinearColor(0.02f, 0.02f, 0.025f, 1.f),  // gloss black
		FLinearColor(0.70f, 0.04f, 0.03f, 1.f),   // candy red
		FLinearColor(0.05f, 0.12f, 0.45f, 1.f),   // deep blue
		FLinearColor(0.90f, 0.90f, 0.88f, 1.f),   // pearl white
		FLinearColor(0.95f, 0.55f, 0.05f, 1.f),   // 706 orange
		FLinearColor(0.10f, 0.35f, 0.18f, 1.f),   // racing green
		FLinearColor(0.85f, 0.70f, 0.20f, 1.f)    // gold
	};
	const FLinearColor Paint = Gloss[FMath::RandRange(0, UE_ARRAY_COUNT(Gloss) - 1)];
	if (BaseMat)
	{
		if (BodyPaintParts.Num() == 0)
		{
			// Fallback chassis (or model without named body parts): repaint every visual mesh
			TArray<USceneComponent*> Kids;
			VisualRoot->GetChildrenComponents(true, Kids);
			for (USceneComponent* K : Kids)
			{
				if (UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(K))
				{
					if (SM != SeatedDriverMesh) BodyPaintParts.Add(SM);
				}
			}
		}
		for (UStaticMeshComponent* Part : BodyPaintParts)
		{
			if (!Part) continue;
			UMaterialInstanceDynamic* PM = UMaterialInstanceDynamic::Create(BaseMat, this);
			PM->SetVectorParameterValue(TEXT("Color"), Paint);
			for (int32 m = 0; m < Part->GetNumMaterials(); ++m) Part->SetMaterial(m, PM);
		}
	}
	// Full repair: reset any body roll / pitch damage pose
	if (VisualRoot) VisualRoot->SetRelativeRotation(FRotator::ZeroRotator);
}

void AGTA7Vehicle::EnterVehicle(ABaileyCharacter* Driver)
{
	if (!Driver) return;
	CurrentDriver = Driver;
	bTrafficAI = false;
	CamYawOffset = 0.f;
	CamPitch = -14.f;
	SeatedDriverMesh->SetVisibility(true);

	if (APlayerController* PC = Cast<APlayerController>(Driver->GetController()))
	{
		Driver->SetActorHiddenInGame(true);
		Driver->SetActorEnableCollision(false);
		PC->Possess(this);
		PC->SetViewTargetWithBlend(this, 0.25f);
	}
}

void AGTA7Vehicle::ExitVehicle()
{
	if (!CurrentDriver) return;
	ABaileyCharacter* Driver = CurrentDriver;
	CurrentDriver = nullptr;
	// A parked car must not keep its old momentum for the next time it is entered
	CurrentSpeed = 0.f;
	CurrentSteer = 0.f;
	SeatedDriverMesh->SetVisibility(false);

	// Step out on the driver's side; if a wall or prop is there, try the other side, behind, then above
	const FVector Up(0.f, 0.f, 45.f);
	const FVector Candidates[] = {
		GetActorLocation() - GetActorRightVector() * 165.f + Up,
		GetActorLocation() + GetActorRightVector() * 165.f + Up,
		GetActorLocation() - GetActorForwardVector() * 310.f + Up
	};
	FVector ExitLoc = GetActorLocation() + FVector(0.f, 0.f, 180.f);
	FCollisionQueryParams ExitQuery(SCENE_QUERY_STAT(VehicleExit), false);
	ExitQuery.AddIgnoredActor(this);
	ExitQuery.AddIgnoredActor(Driver);
	for (const FVector& Candidate : Candidates)
	{
		if (!GetWorld()->OverlapBlockingTestByChannel(Candidate, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(42.f, 92.f), ExitQuery))
		{
			ExitLoc = Candidate;
			break;
		}
	}
	Driver->SetActorLocation(ExitLoc, false, nullptr, ETeleportType::TeleportPhysics);
	Driver->SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	Driver->SetActorHiddenInGame(false);
	Driver->SetActorEnableCollision(true);
	Driver->ActiveVehicle = nullptr;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->Possess(Driver);
		PC->SetControlRotation(FRotator(-10.f, GetActorRotation().Yaw, 0.f));
		PC->SetViewTargetWithBlend(Driver, 0.22f);
	}
}

void AGTA7Vehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AGTA7GameMode* GM = GetWorld() ? Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	if (GM && GM->GameStateMode != EGTA7State::Playing)
	{
		bHasLastMousePos = false;
		return;
	}

	if (CurrentDriver)
	{
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (!PC) return;

		if (PC->WasInputKeyJustPressed(EKeys::E))
		{
			// At 706 Garage, E repairs + resprays instead of exiting (F always exits)
			bool bGarage = false;
			for (TActorIterator<ALittleMexicoCity> It(GetWorld()); It; ++It)
			{
				if (It->TryInteractDriving(this, GM)) { bGarage = true; break; }
			}
			if (bGarage) return;
			ExitVehicle();
			return;
		}
		if (PC->WasInputKeyJustPressed(EKeys::F))
		{
			ExitVehicle();
			return;
		}
		if (PC->WasInputKeyJustPressed(EKeys::C))
		{
			CamMode = (CamMode + 1) % 3;
		}
		if (GM && GM->bAwaitingChapter3Choice)
		{
			if (PC->WasInputKeyJustPressed(EKeys::One)) GM->SelectChapter3Choice(1);
			if (PC->WasInputKeyJustPressed(EKeys::Two)) GM->SelectChapter3Choice(2);
		}

		// Throttle / Brake / Reverse
		float Throttle = 0.f;
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) Throttle += 1.f;
		if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) Throttle -= 1.f;

		float Steer = 0.f;
		if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) Steer += 1.f;
		if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) Steer -= 1.f;

		bool bHandbrake = PC->IsInputKeyDown(EKeys::SpaceBar);

		if (bHandbrake)
		{
			CurrentSpeed = FMath::FInterpTo(CurrentSpeed, 0.f, DeltaTime, 3.8f);
		}
		else if (Throttle > 0.f)
		{
			// Acceleration curve: strong pull from a stop, easing off toward top speed
			const float SpeedRatio = FMath::Clamp(CurrentSpeed / MaxSpeed, 0.f, 1.f);
			const float AccelCurve = FMath::Lerp(1.15f, 0.45f, SpeedRatio * SpeedRatio);
			CurrentSpeed = FMath::Clamp(CurrentSpeed + Acceleration * AccelCurve * DeltaTime, -950.f, MaxSpeed);
		}
		else if (Throttle < 0.f)
		{
			float BrakeForce = (CurrentSpeed > 50.f) ? Acceleration * 2.2f : Acceleration * 0.9f;
			CurrentSpeed = FMath::Clamp(CurrentSpeed - BrakeForce * DeltaTime, -950.f, MaxSpeed);
		}
		else
		{
			// Coasting: engine braking, a bit firmer so lifting off slows the car naturally
			CurrentSpeed = FMath::FInterpTo(CurrentSpeed, 0.f, DeltaTime, 1.6f);
			if (FMath::Abs(CurrentSpeed) < 4.f) CurrentSpeed = 0.f;
		}

		// Smooth speed-sensitive steering
		// Steering: responsive turn-in, quicker self-centering when the key is released
		const float SteerInterp = (Steer == 0.f) ? 12.f : 8.f;
		CurrentSteer = FMath::FInterpTo(CurrentSteer, Steer, DeltaTime, SteerInterp);
		if (Steer == 0.f && FMath::Abs(CurrentSteer) < 0.01f) CurrentSteer = 0.f;
		float SpeedFactor = FMath::Clamp(FMath::Abs(CurrentSpeed) / 550.f, 0.f, 1.f);
		// Speed-sensitive steering: full lock at low speed, steadier at high speed
		float HighSpeedDamp = FMath::Lerp(1.0f, 0.48f, FMath::Clamp(FMath::Abs(CurrentSpeed) / MaxSpeed, 0.f, 1.f));
		float DriftBoost = bHandbrake ? 1.45f : 1.0f;
		float DirSign = (CurrentSpeed >= 0.f) ? 1.f : -1.f;
		float DeltaYaw = CurrentSteer * TurnRate * SpeedFactor * HighSpeedDamp * DriftBoost * DirSign * DeltaTime;
		AddActorWorldRotation(FRotator(0.f, DeltaYaw, 0.f));

		// Move with sweep collision slide
		FVector MoveDelta = GetActorForwardVector() * (CurrentSpeed * DeltaTime);
		FHitResult Hit;
		AddActorWorldOffset(MoveDelta, true, &Hit);
		if (Hit.bBlockingHit)
		{
			CurrentSpeed *= 0.35f;
			FVector Slide = FVector::VectorPlaneProject(MoveDelta * (1.f - Hit.Time), Hit.Normal);
			AddActorWorldOffset(Slide, true);
		}

		// Keep grounded on Little Mexico city deck
		FVector Loc = GetActorLocation();
		Loc.X = FMath::Clamp(Loc.X, -15000.f, 15000.f);
		Loc.Y = FMath::Clamp(Loc.Y, -15000.f, 15000.f);
		Loc.Z = CityBaseZ + 68.f;
		SetActorLocation(Loc);

		// Subtle AAA body roll & brake pitch
		float TargetRoll = -CurrentSteer * SpeedFactor * 3.8f;
		float TargetPitch = (Throttle > 0.f) ? 1.6f : ((Throttle < 0.f || bHandbrake) ? -2.2f : 0.f);
		FRotator VisRot = VisualRoot->GetRelativeRotation();
		VisualRoot->SetRelativeRotation(FMath::RInterpTo(VisRot, FRotator(TargetPitch, 0.f, TargetRoll), DeltaTime, 7.f));

		// Smooth GTA Chase Camera (Mouse/Trackpad Orbit + Auto-Center behind car!)
		float MX = 0.f, MY = 0.f;
		PC->GetInputMouseDelta(MX, MY);
		// MouseX/MouseY arrive scaled by the 0.07 axis sensitivity; convert back to raw pixels so
		// small trackpad movements still orbit the chase camera. Same signs and feel as before.
		float RawX = MX / 0.07f;
		float RawY = MY / 0.07f;
		// macOS fallback: cursor-position tracking when the mouse is not captured (see BaileyCharacter).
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
		if (RawX != 0.f || RawY != 0.f)
		{
			float Sens = GM ? GM->MouseSensitivity : 1.0f;
			CamYawOffset = FMath::Clamp(CamYawOffset + RawX * 0.154f * Sens, -150.f, 150.f);
			CamPitch = FMath::Clamp(CamPitch + RawY * 0.112f * Sens, -38.f, 8.f);
			IdleOrbitTimer = 0.f;
		}
		else
		{
			IdleOrbitTimer += DeltaTime;
			if (IdleOrbitTimer > 1.2f && FMath::Abs(CurrentSpeed) > 120.f)
			{
				CamYawOffset = FMath::FInterpTo(CamYawOffset, 0.f, DeltaTime, 3.2f);
				CamPitch = FMath::FInterpTo(CamPitch, -14.f, DeltaTime, 2.5f);
			}
		}

		float TargetArm = (CamMode == 0) ? 640.f : ((CamMode == 1) ? 460.f : 120.f);
		FVector TargetCamLoc = (CamMode == 2) ? FVector(85.f, 0.f, 102.f) : FVector(0.f, 0.f, 145.f);
		SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArm, DeltaTime, 8.f);
		SpringArm->SetRelativeLocation(FMath::VInterpTo(SpringArm->GetRelativeLocation(), TargetCamLoc, DeltaTime, 8.f));
		SpringArm->SetRelativeRotation(FRotator(CamPitch, CamYawOffset, 0.f));

		// Keep Bailey synced for minimap/mission triggers
		CurrentDriver->SetActorLocation(GetActorLocation());
	}
	else if (bTrafficAI)
	{
		// Clean autonomous city traffic cruising straight along lanes, looping smoothly
		FHitResult Hit;
		AddActorWorldOffset(GetActorForwardVector() * (TrafficBaseSpeed * DeltaTime), true, &Hit);
		if (Hit.bBlockingHit)
		{
			AddActorWorldRotation(FRotator(0.f, 180.f, 0.f));
		}
		FVector Loc = GetActorLocation();
		if (FMath::Abs(Loc.X) > 11500.f || FMath::Abs(Loc.Y) > 11500.f)
		{
			AddActorWorldRotation(FRotator(0.f, 180.f, 0.f));
			Loc.X = FMath::Clamp(Loc.X, -11200.f, 11200.f);
			Loc.Y = FMath::Clamp(Loc.Y, -11200.f, 11200.f);
		}
		Loc.Z = CityBaseZ + 68.f;
		SetActorLocation(Loc);
	}
}
