#include "GTA7GameMode.h"
#include "BaileyCharacter.h"
#include "GTA7Vehicle.h"
#include "GTA7HUD.h"
#include "LittleMexicoCity.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"

AGTA7GameMode::AGTA7GameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ABaileyCharacter::StaticClass();
	HUDClass = AGTA7HUD::StaticClass();
}

void AGTA7GameMode::BeginPlay()
{
	Super::BeginPlay();

	// 8 GB MacBook Neo stability: FXAA (no temporal shimmer), classic shadow maps (no VSM flicker),
	// Lumen off, motion blur off, steady 60 FPS with vsync, 1 GB texture pool.
	{
		static const TCHAR* StableCVars[][2] = {
			{ TEXT("r.AntiAliasingMethod"), TEXT("1") },
			{ TEXT("r.Shadow.Virtual.Enable"), TEXT("0") },
			{ TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("0") },
			{ TEXT("r.ReflectionMethod"), TEXT("0") },
			{ TEXT("r.MotionBlurQuality"), TEXT("0") },
			{ TEXT("r.ScreenPercentage"), TEXT("100") },
			{ TEXT("r.Streaming.PoolSize"), TEXT("1024") },
			{ TEXT("t.MaxFPS"), TEXT("60") },
			{ TEXT("r.VSync"), TEXT("1") },
			// Cinematic clarity on the 8 GB Mac: sharper classic shadows, clean bloom/AO/SSR, sharpening
			{ TEXT("r.ShadowQuality"), TEXT("3") },
			{ TEXT("r.Shadow.MaxResolution"), TEXT("1024") },
			{ TEXT("r.Shadow.CSM.MaxCascades"), TEXT("3") },
			{ TEXT("r.BloomQuality"), TEXT("3") },
			{ TEXT("r.AmbientOcclusionLevels"), TEXT("1") },
			{ TEXT("r.SSR.Quality"), TEXT("1") },
			{ TEXT("r.Tonemapper.Sharpen"), TEXT("0.15") },
			{ TEXT("r.MaxAnisotropy"), TEXT("8") },
			{ TEXT("r.ViewDistanceScale"), TEXT("1.2") },
			{ TEXT("r.SkeletalMeshLODBias"), TEXT("0") },
			{ TEXT("r.MipMapLODBias"), TEXT("0") },
		};
		for (const auto& CV : StableCVars)
		{
			if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(CV[0]))
			{
				Var->Set(CV[1], ECVF_SetByGameSetting);
			}
		}
	}

	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CityActor = GetWorld()->SpawnActor<ALittleMexicoCity>(ALittleMexicoCity::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);
	if (CityActor)
	{
		CityActor->BuildCity(CityDeckZ);
	}

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* P = PC->GetPawn())
		{
			if (CityActor && CityActor->IsSoulCityMap())
			{
				// Soul: City: stand Bailey on the map's own PlayerStart, grounded on the real street
				const float Yaw = CityActor->GetSoulSpawnYaw();
				P->SetActorLocation(CityActor->GetSoulSpawnLocation(), false, nullptr, ETeleportType::TeleportPhysics);
				P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
				PC->SetControlRotation(FRotator(-8.f, Yaw, 0.f));
			}
			else
			{
				P->SetActorLocation(FVector(-2780.f, 880.f, CityDeckZ + 120.f), false, nullptr, ETeleportType::TeleportPhysics);
				P->SetActorRotation(FRotator(0.f, -20.f, 0.f));
				PC->SetControlRotation(FRotator(-12.f, -20.f, 0.f));
			}
		}
	}

	BuildStorySteps();
	GameStateMode = EGTA7State::TitleScreen;
	UpdateInputMode();
}

void AGTA7GameMode::UpdateInputMode()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC) return;

	UGameViewportClient* VP = GetWorld()->GetGameViewport();

	if (GameStateMode == EGTA7State::Playing)
	{
		PendingCaptureFrames = 1;
		PC->bShowMouseCursor = false;
		PC->bEnableClickEvents = false;
		PC->SetIgnoreLookInput(false);
		FInputModeGameOnly Mode;
		Mode.SetConsumeCaptureMouseDown(false);
		PC->SetInputMode(Mode);
		if (VP)
		{
			VP->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
			VP->SetMouseLockMode(EMouseLockMode::LockAlways);
			VP->SetHideCursorDuringCapture(true);
		}
		// Look input is a counter; clear it fully so a menu can never leave the camera ignoring the mouse.
		PC->ResetIgnoreLookInput();
		PC->ResetIgnoreMoveInput();
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
	else
	{
		PC->bShowMouseCursor = true;
		PC->bEnableClickEvents = true;
		PC->SetIgnoreLookInput(true);
		if (VP)
		{
			VP->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
			VP->SetMouseLockMode(EMouseLockMode::DoNotLock);
		}
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().ReleaseAllPointerCapture();
		}
	}
}

void AGTA7GameMode::ApplyGameplayCapture()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || GameStateMode != EGTA7State::Playing) return;
	PC->bShowMouseCursor = false;
	PC->bEnableClickEvents = false;
	FInputModeGameOnly Mode;
	Mode.SetConsumeCaptureMouseDown(false);
	PC->SetInputMode(Mode);
	if (UGameViewportClient* VP = GetWorld()->GetGameViewport())
	{
		VP->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
		VP->SetMouseLockMode(EMouseLockMode::LockAlways);
		VP->SetHideCursorDuringCapture(true);
	}
	if (PC->IsLookInputIgnored()) { PC->ResetIgnoreLookInput(); }
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

void AGTA7GameMode::ShowShopNotice(const FString& Title, const FString& Text, float Duration)
{
	ShopNoticeTitle = Title;
	ShopNoticeText = Text;
	ShopNoticeTimer = Duration;
}

void AGTA7GameMode::QueueDialogue(const FString& Speaker, const FString& Text, float Duration)
{
	FGTA7DialogueLine Line;
	Line.Speaker = Speaker;
	Line.Text = Text;
	Line.Duration = Duration;
	DialogueQueue.Add(Line);
}

// =====================================================================
//  LITTLE MEXICO 706 \u2014 15-MISSION STORY CAMPAIGN (ACTS I\u2013III)
//  Canonical titles, objectives and dialogue from Little-Mexico-Missions.json
//  and Little-Mexico-Dialogue.csv.
// =====================================================================

namespace LMStory
{
	// Waypoint anchors on the sidewalk / street in front of each landmark
	static const FVector CarSpawn(-2600.f, 340.f, 1500.f);
	static const FVector Garage706(-3400.f, 1000.f, 1500.f);
	static const FVector ElenasAuto(-1700.f, 1000.f, 1500.f);
	static const FVector ClubSundown(1800.f, 1000.f, 1500.f);
	static const FVector CruzHoldings(3500.f, 1000.f, 1500.f);
	static const FVector Barbershop(6800.f, 1000.f, 1500.f);
	static const FVector PanaderiaRosa(-6800.f, -1000.f, 1500.f);
	static const FVector Mercado(-3400.f, -1000.f, 1500.f);
	static const FVector TacosElRey(-1700.f, -1000.f, 1500.f);
	static const FVector DowntownDiner(1800.f, -1000.f, 1500.f);
	static const FVector PlazaCoffee(3500.f, -1000.f, 1500.f);
	static const FVector PlazaTower(6800.f, -1000.f, 1500.f);
	static const FVector Ammu706(-11800.f, -3800.f, 1500.f);
	static const FVector Drip706(-10200.f, -3800.f, 1500.f);
	static const FVector NeonLounge(-3400.f, -3800.f, 1500.f);
	static const FVector Motel706(1500.f, -3800.f, 1500.f);
	static const FVector Pharmacy706(-6900.f, -7250.f, 1500.f);
	static const FVector PolicePrecinct(-10200.f, -7250.f, 1500.f);
	static const FVector GasAndGo(11800.f, -7250.f, 1500.f);
	static const FVector MillDepot(-10200.f, 5500.f, 1500.f);     // Southside Warehouse 2
	static const FVector MillLot(-6900.f, 5500.f, 1500.f);        // Southside Warehouse 3 (car meet)
	static const FVector SouthStrip(1500.f, 5500.f, 1500.f);      // El Camino Bakery strip
	static const FVector BodegaSouth(-10200.f, 7350.f, 1500.f);
	static const FVector NorthApts(-10200.f, -9050.f, 1500.f);    // Vista Apartments B
	static const FVector NorthHomes(3400.f, -9050.f, 1500.f);     // Calle 706 Townhomes
	static const FVector RidgeOverlook(14300.f, -5600.f, 1500.f);
	static const FVector NorthWarehouse(1500.f, -11600.f, 1500.f);
	static const FVector ResidentialSouth(-3500.f, 10300.f, 1500.f);
	static const FVector YardSaleSouth(-7000.f, 10300.f, 1500.f);
	static const FVector EastHighway(13500.f, 0.f, 1500.f);
	static const FVector WestHighway(-13500.f, 0.f, 1500.f);
}

FString AGTA7GameMode::MissionTitle(int32 M) const
{
	switch (M)
	{
	case 1:  return TEXT("Home Again");
	case 2:  return TEXT("Back Rent");
	case 3:  return TEXT("Rosa's Table");
	case 4:  return TEXT("Old Name");
	case 5:  return TEXT("The Man on the Corner");
	case 6:  return TEXT("South-Side Fixer");
	case 7:  return TEXT("After Sundown");
	case 8:  return TEXT("Ridge Run");
	case 9:  return TEXT("The Card on the Desk");
	case 10: return TEXT("Midnight Delivery");
	case 11: return TEXT("Nico Comes Around");
	case 12: return TEXT("Heat on Main Street");
	case 13: return TEXT("Paper Trail");
	case 14: return TEXT("Marigold");
	case 15: return TEXT("Following Nico");
	default: return TEXT("Free Roam");
	}
}

FString AGTA7GameMode::ActTitle(int32 M) const
{
	if (M <= 6)  return TEXT("ACT I \u2022 HOME AGAIN");
	if (M <= 12) return TEXT("ACT II \u2022 AFTER SUNDOWN");
	if (M <= 15) return TEXT("ACT III \u2022 THE AGREEMENT");
	return TEXT("LITTLE MEXICO \u2022 706");
}

int32 AGTA7GameMode::RewardForMission(int32 M) const
{
	static const int32 Rewards[15] = { 300, 400, 500, 600, 700, 850, 1000, 1150, 1300, 1500, 1650, 1800, 2000, 2200, 2500 };
	if (M < 1 || M > 15) return 0;
	return Rewards[M - 1];
}

void AGTA7GameMode::BuildStorySteps()
{
	StorySteps.Empty();
	auto Add = [&](int32 M, EGTA7StepKind Kind, const TCHAR* Title, const TCHAR* Desc, const FVector& WP, bool bDriveOnly = false, int32 Heat = 0)
	{
		FGTA7StoryStep S;
		S.Mission = M;
		S.Kind = Kind;
		S.Title = Title;
		S.Desc = Desc;
		S.Waypoint = WP;
		S.bDriveOnly = bDriveOnly;
		S.HeatOnArrive = Heat;
		StorySteps.Add(S);
	};
	using namespace LMStory;

	// ---- ACT I \u2022 HOME AGAIN ----
	Add(1, EGTA7StepKind::EnterCar, TEXT("Get Behind the Wheel"), TEXT("Walk to the red Ridgeback 441 or the 706 Black Charger and press F or E."), CarSpawn);
	Add(1, EGTA7StepKind::Waypoint, TEXT("Ride Highway 706 into Town"), TEXT("Drive east down Main Street with Malik toward the Downtown Diner."), DowntownDiner, true);
	Add(1, EGTA7StepKind::Waypoint, TEXT("Head to 706 Garage"), TEXT("Drive to 706 Garage on Main Street before sundown."), Garage706, true);
	Add(1, EGTA7StepKind::Waypoint, TEXT("Meet Elena at 706 Garage"), TEXT("Get out and walk into the 706 Garage bay to meet Elena."), Garage706);

	Add(2, EGTA7StepKind::Waypoint, TEXT("Talk to Malik about the Back Rent"), TEXT("Meet Malik outside 706 Garage."), Garage706);
	Add(2, EGTA7StepKind::Waypoint, TEXT("Pick Up Luis's Order"), TEXT("Drive to the Downtown Diner and pick up the parts-and-food order."), DowntownDiner);
	Add(2, EGTA7StepKind::Waypoint, TEXT("Deliver to the Mill Depot"), TEXT("Deliver the order to the Little Mexico Mill depot on the south side."), MillDepot, true);
	Add(2, EGTA7StepKind::Waypoint, TEXT("Return to 706 Garage"), TEXT("Bring the cash back to the 706 Garage office."), Garage706);

	Add(3, EGTA7StepKind::Waypoint, TEXT("Go to Rosa's"), TEXT("Drive to Panaderia Rosa on Main Street for dinner with Rosa and Elena."), PanaderiaRosa);
	Add(3, EGTA7StepKind::Waypoint, TEXT("Talk with Nico"), TEXT("Nico showed up late. Catch him outside Elena's Auto."), ElenasAuto);
	Add(3, EGTA7StepKind::Choice, TEXT("On the Porch with Nico"), TEXT("[1] Open up: \"It's harder than I thought, being back.\"   [2] Deflect: \"I'm straight. Don't worry about me.\""), ElenasAuto);
	Add(3, EGTA7StepKind::Waypoint, TEXT("Move the Customer's Sedan"), TEXT("Drive Elena's customer's sedan around to Tacos El Rey and park it."), TacosElRey, true);
	Add(3, EGTA7StepKind::Waypoint, TEXT("Say Goodbye to Rosa"), TEXT("Head back to Panaderia Rosa."), PanaderiaRosa);

	Add(4, EGTA7StepKind::Waypoint, TEXT("Walk the South-Side Strip"), TEXT("Meet Malik on the south-side strip by El Camino Bakery."), SouthStrip);
	Add(4, EGTA7StepKind::Waypoint, TEXT("Deal with Dre"), TEXT("Dre is calling out your old name at the Corner Bodega South."), BodegaSouth);
	Add(4, EGTA7StepKind::Choice, TEXT("Dre Keeps Pushing"), TEXT("[1] Walk away (clean)   [2] Square up (short scuffle, 1-star heat)"), BodegaSouth);
	Add(4, EGTA7StepKind::Waypoint, TEXT("Get Back to the Car"), TEXT("Get back to the red Ridgeback on Main Street without drawing more attention."), CarSpawn);

	Add(5, EGTA7StepKind::Waypoint, TEXT("Pick Up Your Prescription"), TEXT("Go to 706 Pharmacy on the north side."), Pharmacy706);
	Add(5, EGTA7StepKind::Choice, TEXT("Marcus Vega Is Across the Street"), TEXT("[1] Cross the street and talk to Marcus   [2] Stay inside and let him go"), Pharmacy706);
	Add(5, EGTA7StepKind::Waypoint, TEXT("Leave the Area"), TEXT("Marcus left on the bus. Walk back to your car on Main Street."), CarSpawn);

	Add(6, EGTA7StepKind::Waypoint, TEXT("Meet Elena"), TEXT("Meet Elena at Elena's Auto on the south side of Main Street."), ElenasAuto);
	Add(6, EGTA7StepKind::Waypoint, TEXT("Grab Parts for the Brake Job"), TEXT("Pick up brake parts at the 706 Garage."), Garage706);
	Add(6, EGTA7StepKind::Waypoint, TEXT("Test-Drive the Customer's Coupe"), TEXT("Test-drive the coupe east along Main Street to the Barbershop 706 and listen for noise."), Barbershop, true);
	Add(6, EGTA7StepKind::Waypoint, TEXT("Report Back to Elena"), TEXT("Bring the coupe back to Elena's Auto."), ElenasAuto);
	Add(6, EGTA7StepKind::Choice, TEXT("Elena's Night Jobs"), TEXT("[1] \"Send me the clean ones.\"   [2] \"Send me whatever pays.\""), ElenasAuto);

	// ---- ACT II \u2022 AFTER SUNDOWN ----
	Add(7, EGTA7StepKind::Waypoint, TEXT("Ride to the Car Meet"), TEXT("Drive with Malik to the abandoned mill lot car meet on the south side."), MillLot, true);
	Add(7, EGTA7StepKind::Waypoint, TEXT("Talk to Elena and Tavo"), TEXT("Walk the meet and find Elena at Club Sundown after the lot clears."), ClubSundown);
	Add(7, EGTA7StepKind::Waypoint, TEXT("Find Nico"), TEXT("Find Nico outside the Neon Lounge (After Sundown)."), NeonLounge);
	Add(7, EGTA7StepKind::Choice, TEXT("The Envelope"), TEXT("[1] Let it go   [2] Push: \"What kind of job pays in envelopes?\""), NeonLounge);
	Add(7, EGTA7StepKind::Waypoint, TEXT("Leave with Malik"), TEXT("Head back to Malik at 706 Garage."), Garage706);

	Add(8, EGTA7StepKind::Waypoint, TEXT("Race Checkpoint 1"), TEXT("Race Nico and Kiki: hit checkpoint 1 at the east end of Main Street."), EastHighway, true);
	Add(8, EGTA7StepKind::Waypoint, TEXT("Race Checkpoint 2"), TEXT("Checkpoint 2: Gas & Go 706 on the north avenue."), GasAndGo, true);
	Add(8, EGTA7StepKind::Waypoint, TEXT("Race Checkpoint 3"), TEXT("Checkpoint 3: the west end of Main Street."), WestHighway, true);
	Add(8, EGTA7StepKind::Waypoint, TEXT("Reach the Ridge Overlook"), TEXT("Finish the race at the Ridge overlook above Little Mexico."), RidgeOverlook, true);
	Add(8, EGTA7StepKind::Choice, TEXT("Nico's Money Trouble"), TEXT("[1] Offer help: \"Whatever it is, we handle it together.\"   [2] Joke it off"), RidgeOverlook);

	Add(9, EGTA7StepKind::Waypoint, TEXT("Go to Cruz Holdings"), TEXT("Drive to the Cruz Holdings office on Main Street."), CruzHoldings);
	Add(9, EGTA7StepKind::Waypoint, TEXT("See the Redevelopment Model"), TEXT("Look over Dante's plans at Plaza Tower 706."), PlazaTower);
	Add(9, EGTA7StepKind::Waypoint, TEXT("Return to Dante"), TEXT("Go back to Cruz Holdings and give Dante an answer."), CruzHoldings);
	Add(9, EGTA7StepKind::Choice, TEXT("Dante's Offer"), TEXT("[1] Refuse outright   [2] Say you'll think about it"), CruzHoldings);

	Add(10, EGTA7StepKind::Waypoint, TEXT("Take the Gray Sedan"), TEXT("Pick up Elena's gray sedan at Elena's Auto."), ElenasAuto);
	Add(10, EGTA7StepKind::Waypoint, TEXT("Midnight Delivery"), TEXT("Drive the crate to the warehouse north of town. Keep it quiet."), NorthWarehouse, true);
	Add(10, EGTA7StepKind::Waypoint, TEXT("Return the Sedan"), TEXT("Bring the sedan back to Elena's Auto."), ElenasAuto);
	Add(10, EGTA7StepKind::Choice, TEXT("\"The Other Thing\""), TEXT("[1] Ask Elena directly   [2] Keep the cash and say nothing"), ElenasAuto);

	Add(11, EGTA7StepKind::Waypoint, TEXT("Cruise with Nico"), TEXT("Pick up Nico at 706 Garage and cruise Main Street to the Downtown Diner."), DowntownDiner, true);
	Add(11, EGTA7StepKind::Waypoint, TEXT("Stop Where Nico Asks"), TEXT("Nico wants to stop at the Ridge overlook."), RidgeOverlook, true);
	Add(11, EGTA7StepKind::Choice, TEXT("Would You Still Ride with Me?"), TEXT("[1] \"Always. But don't lie to me.\"   [2] \"Depends on what you did.\""), RidgeOverlook);
	Add(11, EGTA7StepKind::Waypoint, TEXT("Drop Nico Off"), TEXT("Drop Nico at his apartment, Vista Apartments on the north side."), NorthApts, true);

	Add(12, EGTA7StepKind::Waypoint, TEXT("Talk to Avery Cole"), TEXT("Investigator Avery Cole is waiting at 706 Garage."), Garage706);
	Add(12, EGTA7StepKind::Choice, TEXT("How Do You Handle Avery?"), TEXT("[1] Cooperate carefully: \"I'll keep my eyes open.\"   [2] Shut it down: \"I don't talk to investigators.\""), Garage706);
	Add(12, EGTA7StepKind::Waypoint, TEXT("Follow Avery's Unmarked Car"), TEXT("Follow Avery at a distance to the 706 Police Precinct."), PolicePrecinct, true);
	Add(12, EGTA7StepKind::Waypoint, TEXT("Talk to Malik"), TEXT("Head back to Malik at 706 Garage."), Garage706);

	// ---- ACT III \u2022 THE AGREEMENT ----
	Add(13, EGTA7StepKind::Waypoint, TEXT("Meet Avery"), TEXT("Meet Avery Cole at La Plaza Coffee."), PlazaCoffee);
	Add(13, EGTA7StepKind::Waypoint, TEXT("County Records Annex"), TEXT("Go to the records annex at Plaza Tower 706."), PlazaTower);
	Add(13, EGTA7StepKind::Waypoint, TEXT("Search the Property Records"), TEXT("Check the filings at the Little Mexico Bank & Trust."), FVector(-11800.f, -7250.f, 1500.f));
	Add(13, EGTA7StepKind::Choice, TEXT("Nico's Signature"), TEXT("[1] Photograph it and tell Avery   [2] Photograph it and keep it to yourself"), FVector(-11800.f, -7250.f, 1500.f));
	Add(13, EGTA7StepKind::Waypoint, TEXT("Bring the Copies Back"), TEXT("Bring the copies back to Avery at La Plaza Coffee."), PlazaCoffee);

	Add(14, EGTA7StepKind::Waypoint, TEXT("Walk the South Side with Elena"), TEXT("Meet Elena on the residential street by the yard sale."), YardSaleSouth);
	Add(14, EGTA7StepKind::Waypoint, TEXT("Talk to Sr. Ortega"), TEXT("Sr. Ortega is on his porch down the street."), ResidentialSouth);
	Add(14, EGTA7StepKind::Waypoint, TEXT("Help Rosa at the Lunch Rush"), TEXT("Deliver Rosa's lunch orders to El Mercado Fresh."), Mercado, true);
	Add(14, EGTA7StepKind::Waypoint, TEXT("Back to Rosa's Cocina"), TEXT("Return to Panaderia Rosa."), PanaderiaRosa);
	Add(14, EGTA7StepKind::Choice, TEXT("Tell Rosa about Nico?"), TEXT("[1] Tell her gently   [2] Protect her for now"), PanaderiaRosa);

	Add(15, EGTA7StepKind::Waypoint, TEXT("Tail Nico"), TEXT("Pick up Nico's trail at Vista Apartments."), NorthApts, true);
	Add(15, EGTA7StepKind::Waypoint, TEXT("Follow Him Downtown"), TEXT("Stay back and follow Nico's car to the 706 Motel."), Motel706, true);
	Add(15, EGTA7StepKind::Waypoint, TEXT("Cruz Development Rear Entrance"), TEXT("Follow on foot to the back of Cruz Holdings."), CruzHoldings);
	Add(15, EGTA7StepKind::Choice, TEXT("Confront Nico Now?"), TEXT("[1] Confront him   [2] Let him go and wait"), CruzHoldings);
	Add(15, EGTA7StepKind::Waypoint, TEXT("Leave the Area"), TEXT("Leave quietly and head home to 706 Garage."), Garage706);
}

int32 AGTA7GameMode::FirstStepOfMission(int32 MissionNumber) const
{
	for (int32 i = 0; i < StorySteps.Num(); ++i)
	{
		if (StorySteps[i].Mission == MissionNumber) return i;
	}
	return 0;
}

void AGTA7GameMode::QueueMissionIntro(int32 M)
{
	switch (M)
	{
	case 1:
		// Official Canon Opening Dialogue \u2014 Mission 01: "Home Again" (exact 6 lines)
		QueueDialogue(TEXT("MALIK"),  TEXT("Damn, B. You look like you ain't seen the sun in a minute."), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Man, just open the door."), 3.0f);
		QueueDialogue(TEXT("MALIK"),  TEXT("Town's different now, bro."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Yeah? Looks the same to me."), 3.2f);
		QueueDialogue(TEXT("MALIK"),  TEXT("Give it till sundown."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Est\u00e1n en Little Mexico, cabrones."), 4.5f);
		break;
	case 2:
		QueueDialogue(TEXT("MALIK"), TEXT("Morning, sunshine. You snore like a busted compressor."), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You listening to me sleep? That's weird, bro."), 3.4f);
		QueueDialogue(TEXT("MALIK"), TEXT("Walls are thin. Rent's thinner."), 3.4f);
		QueueDialogue(TEXT("BAILEY"), TEXT("How much?"), 2.6f);
		QueueDialogue(TEXT("MALIK"), TEXT("More than what's in the shoebox. Less than what we could make if we hustle."), 4.4f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Clean hustle."), 2.8f);
		QueueDialogue(TEXT("MALIK"), TEXT("Luis at the diner needs a run out to the mill depot. Parts for their loading dock and lunch for the crew."), 5.0f);
		break;
	case 3:
		QueueDialogue(TEXT("ROSA"), TEXT("Dos a\u00f1os. Two years, and you don't call from the bus?"), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("I wanted to show up right, Rosa."), 3.2f);
		QueueDialogue(TEXT("ROSA"), TEXT("You show up fed. That's right. Come in."), 3.4f);
		QueueDialogue(TEXT("ELENA"), TEXT("Well. Look what the county let go."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Missed you too, Elena."), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("I didn't say I missed you."), 3.0f);
		break;
	case 4:
		QueueDialogue(TEXT("MALIK"), TEXT("See? Night shift."), 3.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Looks like a party to me."), 3.0f);
		QueueDialogue(TEXT("MALIK"), TEXT("Party's the front. Watch the back."), 3.4f);
		QueueDialogue(TEXT("DRE"), TEXT("Jones! Yo, that's Bailey Jones!"), 3.2f);
		QueueDialogue(TEXT("DRE"), TEXT("Heard you put a man in the hospital. Heard you did two years for it."), 4.4f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You heard a lot."), 2.8f);
		break;
	case 5:
		QueueDialogue(TEXT("PHARMACIST"), TEXT("Mr. Jones? You're all set."), 3.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Yeah. Thanks."), 2.6f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Marcus Vega. I hadn't said his name out loud in two years."), 4.2f);
		break;
	case 6:
		QueueDialogue(TEXT("ELENA"), TEXT("You're late."), 2.6f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You didn't give me a time."), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("Then you're early for tomorrow. Grab the 14 mil."), 3.6f);
		QueueDialogue(TEXT("ELENA"), TEXT("Welcome to the south side. Try not to touch anything that's painted."), 4.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You always this bossy?"), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("Only when I'm right, which is always."), 3.2f);
		break;
	case 7:
		QueueDialogue(TEXT("MALIK"), TEXT("You ready to see what I meant?"), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("About sundown?"), 2.6f);
		QueueDialogue(TEXT("MALIK"), TEXT("About sundown."), 2.8f);
		QueueDialogue(TEXT("TAVO"), TEXT("Malik! And the man himself. Welcome home, Bailey."), 3.8f);
		QueueDialogue(TEXT("TAVO"), TEXT("Every Friday. Long as nobody calls the cops, and nobody buys the lot."), 4.4f);
		break;
	case 8:
		QueueDialogue(TEXT("NICO"), TEXT("Three checkpoints, overlook finish. No bumping, no excuses."), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You remember who won last time?"), 3.0f);
		QueueDialogue(TEXT("NICO"), TEXT("I remember you cheated."), 2.8f);
		QueueDialogue(TEXT("BAILEY"), TEXT("I remember you cried."), 2.8f);
		QueueDialogue(TEXT("ELENA"), TEXT("I remember you both drove like idiots. Keep it on the road. I don't do cliff rescues."), 4.6f);
		break;
	case 9:
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("Bailey Jones. Thank you for coming."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You kept leaving cards."), 2.8f);
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("And you kept throwing them away. Malik fishes them out of the trash, you know. He's practical."), 5.0f);
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("Little Mexico is sitting on something good. What's missing is investment. I'm bringing it."), 5.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Investment looks a lot like eviction notices from where I'm standing."), 4.4f);
		break;
	case 10:
		QueueDialogue(TEXT("ELENA"), TEXT("Customer needs this at the warehouse up north by one. Engine parts, specialty. He's paying extra for fast and quiet."), 5.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Why quiet?"), 2.6f);
		QueueDialogue(TEXT("ELENA"), TEXT("Because he's paying extra for quiet. You want it or not?"), 3.8f);
		QueueDialogue(TEXT("BAILEY"), TEXT("What's in it?"), 2.6f);
		QueueDialogue(TEXT("ELENA"), TEXT("Parts. I checked. I'm not stupid, Bailey, and I'm not trying to send you back inside."), 4.8f);
		break;
	case 11:
		QueueDialogue(TEXT("NICO"), TEXT("Peace offering. Tamales from Rosa's. She says you don't come by enough."), 4.2f);
		QueueDialogue(TEXT("MALIK"), TEXT("She says that to everybody."), 3.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("What's the peace for? We fighting?"), 3.2f);
		QueueDialogue(TEXT("NICO"), TEXT("Nah. Just been a minute. Let's cruise."), 3.2f);
		QueueDialogue(TEXT("NICO"), TEXT("Remember when we stole your uncle's truck to go get fireworks?"), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Borrowed. We borrowed it."), 2.8f);
		break;
	case 12:
		QueueDialogue(TEXT("MALIK"), TEXT("I told you, he's on parole, he's clean, he's at the diner getting lunch."), 4.2f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("Then we'll wait. I'm good at waiting."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Somebody looking for me?"), 2.8f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("Bailey Jones. Avery Cole, county investigator. Got a minute?"), 4.0f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("Relax. You're not in trouble. Not with me, anyway."), 3.6f);
		break;
	case 13:
		QueueDialogue(TEXT("BAILEY"), TEXT("Didn't say I was coming."), 2.8f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("You came anyway."), 2.6f);
		QueueDialogue(TEXT("BAILEY"), TEXT("I'm curious. That's all."), 2.8f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("Cruz Development is the name on the signs. The names on the deeds are different."), 4.6f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("He's hiding how much he owns before anyone realizes he owns the block."), 4.6f);
		break;
	case 14:
		QueueDialogue(TEXT("ELENA"), TEXT("Three houses on this street in two months. Same buyer, different names."), 4.4f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Marigold Property Group?"), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("How do you know that name?"), 3.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Records annex."), 2.6f);
		QueueDialogue(TEXT("SR. ORTEGA"), TEXT("They offered good money. Then the insurance went up. Then the city found code problems I never had."), 5.2f);
		break;
	case 15:
		QueueDialogue(TEXT("ELENA"), TEXT("If you're gonna follow my brother, at least don't park under a streetlight."), 4.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You asked me to."), 2.6f);
		QueueDialogue(TEXT("ELENA"), TEXT("I asked you to find out. I didn't ask you to be obvious."), 3.8f);
		break;
	default:
		break;
	}
}

void AGTA7GameMode::QueueMissionOutro(int32 M, int32 ChoiceIndex)
{
	switch (M)
	{
	case 1:
		QueueDialogue(TEXT("MALIK"), TEXT("I kept the lights on. Couldn't keep much else on."), 3.8f);
		QueueDialogue(TEXT("BAILEY"), TEXT("It's still standing."), 2.8f);
		QueueDialogue(TEXT("MALIK"), TEXT("Barely. Landlord wants back rent. Parts suppliers want cash up front."), 4.6f);
		QueueDialogue(TEXT("ELENA"), TEXT("Good to have you back, Bailey. We'll get 706 Garage running right."), 4.2f);
		break;
	case 2:
		QueueDialogue(TEXT("DEPOT FOREMAN"), TEXT("On time and nothing spilled. Tell Malik he's got a driver again."), 4.2f);
		QueueDialogue(TEXT("MALIK"), TEXT("That's a dent. Small dent, but a dent."), 3.4f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Dent by dent, then."), 2.8f);
		QueueDialogue(TEXT("MALIK"), TEXT("Dent by dent."), 2.6f);
		break;
	case 3:
		if (ChoiceIndex == 1) QueueDialogue(TEXT("NICO"), TEXT("Whatever you need, I'm here. You know that."), 3.6f);
		else QueueDialogue(TEXT("NICO"), TEXT("Everybody's busy. It's a busy town now."), 3.4f);
		QueueDialogue(TEXT("ROSA"), TEXT("For Malik. And one for you. And you come to church Sunday, or I come find you."), 4.8f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Yes, ma'am."), 2.6f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Something was off. I just didn't know what yet."), 3.8f);
		break;
	case 4:
		QueueDialogue(TEXT("MALIK"), TEXT("You did good. However you played it, you walked away breathing and free. That's the win."), 4.8f);
		QueueDialogue(TEXT("BAILEY"), TEXT("He said it like it was a trophy."), 3.2f);
		QueueDialogue(TEXT("MALIK"), TEXT("To him it is. To you it's a bill you already paid."), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Who's D.C.?"), 2.6f);
		QueueDialogue(TEXT("MALIK"), TEXT("...Dante Cruz."), 3.0f);
		break;
	case 5:
		if (ChoiceIndex == 1)
		{
			QueueDialogue(TEXT("MARCUS VEGA"), TEXT("You can stand there. Bench is long."), 3.2f);
			QueueDialogue(TEXT("MARCUS VEGA"), TEXT("I'm not gonna make a scene, Bailey. I got kids waiting on me. Just... don't give me a reason to think about you."), 5.2f);
		}
		QueueDialogue(TEXT("BAILEY"), TEXT("I told myself I was giving him space. Maybe I was just scared."), 4.2f);
		break;
	case 6:
		QueueDialogue(TEXT("RAY"), TEXT("Elena, you're a miracle."), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("I'm a mechanic. Miracle costs extra."), 3.2f);
		QueueDialogue(TEXT("ELENA"), TEXT("Nico tell you what he's working on?"), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Said meetings. Legit stuff."), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("Mm-hm."), 2.4f);
		break;
	case 7:
		QueueDialogue(TEXT("MALIK"), TEXT("That's the cue. Everybody goes home like they were never here."), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Who's buying the lot?"), 2.8f);
		QueueDialogue(TEXT("MALIK"), TEXT("Who you think?"), 2.6f);
		break;
	case 8:
		QueueDialogue(TEXT("NICO"), TEXT("Used to come up here and talk about getting out. Remember?"), 4.0f);
		QueueDialogue(TEXT("BAILEY"), TEXT("You wanted to open a body shop. I wanted to drive for a living."), 4.0f);
		QueueDialogue(TEXT("NICO"), TEXT("Money stuff. Family stuff. I'll figure it out."), 3.6f);
		QueueDialogue(TEXT("ELENA"), TEXT("You saw that too."), 2.8f);
		break;
	case 9:
		if (ChoiceIndex == 1) QueueDialogue(TEXT("DANTE CRUZ"), TEXT("Offers don't expire as fast as people think. But they do expire."), 4.4f);
		else QueueDialogue(TEXT("DANTE CRUZ"), TEXT("Take your time. I'll be around."), 3.4f);
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("One more thing. How's Nico?"), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Why?"), 2.4f);
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("He's a smart young man. Ambitious. I like ambitious."), 4.0f);
		break;
	case 10:
		QueueDialogue(TEXT("WAREHOUSE RECEIVER"), TEXT("Tell Elena gracias. And tell her the other thing is still on."), 4.2f);
		if (ChoiceIndex == 1) QueueDialogue(TEXT("ELENA"), TEXT("Cruz's people want storage. Off the books. I said no. Now my landlord's \"reviewing\" my lease."), 5.2f);
		QueueDialogue(TEXT("ELENA"), TEXT("He's squeezing the ones who say no. Remember that."), 4.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("Good driving. Same time next week if you want it."), 3.6f);
		break;
	case 11:
		QueueDialogue(TEXT("NICO"), TEXT("If I did something... not bad, just complicated... to keep my mom's house safe. Would you still ride with me?"), 5.4f);
		QueueDialogue(TEXT("NICO"), TEXT("Thanks for the ride, B. For real."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Anytime."), 2.4f);
		break;
	case 12:
		QueueDialogue(TEXT("MALIK"), TEXT("Cops at my door, B. I don't like cops at my door."), 3.6f);
		QueueDialogue(TEXT("BAILEY"), TEXT("She wasn't here for you."), 2.8f);
		QueueDialogue(TEXT("MALIK"), TEXT("She's here for Cruz. That's worse."), 3.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Or maybe he ends up answering for something."), 3.4f);
		QueueDialogue(TEXT("MALIK"), TEXT("Man. Just... be smart."), 3.0f);
		break;
	case 13:
		QueueDialogue(TEXT("BAILEY"), TEXT("Marigold. Rosa's marigolds. Somebody had a sense of humor."), 4.0f);
		QueueDialogue(TEXT("AVERY COLE"), TEXT("I'm not after Nico. I'm after the guy who made Nico useful."), 4.2f);
		QueueDialogue(TEXT("BAILEY"), TEXT("Nico signed something. I needed to hear why from him."), 4.0f);
		break;
	case 14:
		QueueDialogue(TEXT("ROSA"), TEXT("They sent a letter about my house. Marigold something. Nico says he'll handle it."), 4.8f);
		if (ChoiceIndex == 1) QueueDialogue(TEXT("ROSA"), TEXT("Then I'll ask him myself."), 3.0f);
		QueueDialogue(TEXT("ELENA"), TEXT("Whatever Nico did, he did it scared. I know my brother."), 4.0f);
		break;
	case 15:
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("Your mother's going to be fine, Nico. That's what you wanted."), 4.2f);
		QueueDialogue(TEXT("NICO"), TEXT("And the garage?"), 2.6f);
		QueueDialogue(TEXT("DANTE CRUZ"), TEXT("That's up to your friend."), 3.0f);
		if (ChoiceIndex == 1)
		{
			QueueDialogue(TEXT("NICO"), TEXT("You don't understand, B. You weren't here!"), 3.6f);
			QueueDialogue(TEXT("NICO"), TEXT("Then stay out of it."), 2.8f);
		}
		QueueDialogue(TEXT("BAILEY"), TEXT("\"That's up to your friend.\" I heard it clear as day."), 4.0f);
		break;
	default:
		break;
	}
}

void AGTA7GameMode::BeginMission(int32 MissionNumber)
{
	if (StorySteps.Num() == 0) BuildStorySteps();
	CurrentMission = FMath::Clamp(MissionNumber, 1, 15);
	MissionStage = CurrentMission;
	bCampaignComplete = false;
	QueueMissionIntro(CurrentMission);
	BeginStep(FirstStepOfMission(CurrentMission));
}

void AGTA7GameMode::BeginStep(int32 StepIndex)
{
	if (!StorySteps.IsValidIndex(StepIndex)) return;
	CurrentStep = StepIndex;
	const FGTA7StoryStep& S = StorySteps[StepIndex];
	CurrentMission = S.Mission;
	MissionStage = S.Mission;

	ChapterTitle = FString::Printf(TEXT("%s \u2022 M%02d \u2014 %s"), *ActTitle(S.Mission), S.Mission, *MissionTitle(S.Mission).ToUpper());
	ObjectiveTitle = S.Title;
	ObjectiveDesc = S.Desc;
	CurrentWaypoint = S.Waypoint;
	bAwaitingChapter3Choice = (S.Kind == EGTA7StepKind::Choice);
	bHasWaypoint = (S.Kind == EGTA7StepKind::Waypoint) || (S.Kind == EGTA7StepKind::EnterCar);

	if (S.HeatOnArrive > 0)
	{
		WantedStars = FMath::Max(WantedStars, S.HeatOnArrive);
		WantedCooldown = 20.f;
	}

	if (CityActor)
	{
		CityActor->SetMissionBeacon(CurrentWaypoint, bHasWaypoint);
	}
}

void AGTA7GameMode::PassMission(int32 MissionNumber)
{
	const int32 Reward = RewardForMission(MissionNumber);
	Cash += Reward;
	MissionsPassed = FMath::Max(MissionsPassed, MissionNumber);
	MissionPassedTitle = TEXT("MISSION PASSED");
	MissionPassedSub = FString::Printf(TEXT("M%02d \u2022 %s     +$%d"), MissionNumber, *MissionTitle(MissionNumber).ToUpper(), Reward);
	MissionPassedTimer = 6.0f;
}

void AGTA7GameMode::CompleteStep()
{
	if (!StorySteps.IsValidIndex(CurrentStep)) return;
	const int32 DoneMission = StorySteps[CurrentStep].Mission;
	const int32 Next = CurrentStep + 1;
	const bool bMissionEnds = (Next >= StorySteps.Num()) || (StorySteps[Next].Mission != DoneMission);

	if (bMissionEnds)
	{
		if (DoneMission == 4 && WantedStars > 1) WantedStars = 1;
		QueueMissionOutro(DoneMission, 0);
		PassMission(DoneMission);
		if (Next >= StorySteps.Num())
		{
			bCampaignComplete = true;
			bStoryMode = false;
			MissionStage = 0;
			ChapterTitle = TEXT("LITTLE MEXICO \u2022 706 FREE ROAM");
			ObjectiveTitle = TEXT("Campaign Complete");
			ObjectiveDesc = TEXT("All 15 missions passed. Explore Little Mexico, shop, drive and enjoy the neighborhood.");
			bHasWaypoint = false;
			bAwaitingChapter3Choice = false;
			MissionPassedTitle = TEXT("CAMPAIGN COMPLETE");
			MissionPassedSub = TEXT("ACTS I\u2013III \u2022 LITTLE MEXICO 706");
			MissionPassedTimer = 9.f;
			if (CityActor) CityActor->SetMissionBeacon(CurrentWaypoint, false);
			return;
		}
		CurrentMission = StorySteps[Next].Mission;
		QueueMissionIntro(CurrentMission);
		BeginStep(Next);
		return;
	}
	BeginStep(Next);
}

void AGTA7GameMode::StartStoryMode()
{
	GameStateMode = EGTA7State::Playing;
	SetActorTickEnabled(true);
	bShowControlsOverlay = false;
	Cash = 1500;
	WantedStars = 0;
	bAwaitingChapter3Choice = false;
	DialogueQueue.Empty();
	DialogueTimer = 0.f;
	ActiveDialogue.Empty();
	ActiveSpeaker.Empty();
	MissionPassedTimer = 0.f;
	bStoryMode = true;
	bCampaignComplete = false;
	MissionsPassed = 0;

	BeginMission(1);
	UpdateInputMode();
}

void AGTA7GameMode::StartFreeRoam()
{
	GameStateMode = EGTA7State::Playing;
	SetActorTickEnabled(true);
	bShowControlsOverlay = false;
	DialogueQueue.Empty();
	DialogueTimer = 0.f;
	Cash = 1500;
	WantedStars = 0;
	bStoryMode = false;
	bAwaitingChapter3Choice = false;
	AdvanceMissionStage(7);
	QueueDialogue(TEXT("LITTLE MEXICO"), TEXT("Free Roam \u2014 steal any car (F/E), aim & fire (Right/Left Click), jump (Space), shop with E, or run gold 706 beacons for cash."), 5.5f);
	UpdateInputMode();
}

void AGTA7GameMode::RestartCurrentMission()
{
	if (!bStoryMode || bCampaignComplete)
	{
		StartStoryMode();
		return;
	}
	GameStateMode = EGTA7State::Playing;
	SetActorTickEnabled(true);
	bShowControlsOverlay = false;
	DialogueQueue.Empty();
	DialogueTimer = 0.f;
	ActiveDialogue.Empty();
	ActiveSpeaker.Empty();
	WantedStars = 0;
	MissionPassedTimer = 0.f;
	BeginMission(CurrentMission);
	UpdateInputMode();
}

void AGTA7GameMode::SkipStoryStep()
{
	if (!IsStoryActive() || GameStateMode != EGTA7State::Playing) return;
	if (!StorySteps.IsValidIndex(CurrentStep)) return;
	if (StorySteps[CurrentStep].Kind == EGTA7StepKind::Choice) return; // choices must be answered with [1] / [2]
	CompleteStep();
}

void AGTA7GameMode::TogglePause()
{
	if (GameStateMode == EGTA7State::Playing)
	{
		GameStateMode = EGTA7State::Paused;
		bShowControlsOverlay = false;
	}
	else if (GameStateMode == EGTA7State::Paused)
	{
		GameStateMode = EGTA7State::Playing;
	SetActorTickEnabled(true);
		bShowControlsOverlay = false;
	}
	UpdateInputMode();
}

void AGTA7GameMode::QuitGame()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, true);
}

void AGTA7GameMode::ReturnToTitle()
{
	GameStateMode = EGTA7State::TitleScreen;
	bShowControlsOverlay = false;
	UpdateInputMode();
}

void AGTA7GameMode::AdvanceMissionStage(int32 NewStage)
{
	// Free-roam beacon loop (story missions use BeginStep / CompleteStep)
	MissionStage = NewStage;
	bAwaitingChapter3Choice = false;
	ChapterTitle = TEXT("LITTLE MEXICO \u2022 706 FREE ROAM");
	ObjectiveTitle = TEXT("706 Garage Hustle");
	ObjectiveDesc = TEXT("Hit the gold beacon across Little Mexico for +$600 cash per drop, or explore & steal any ride.");
	CurrentWaypoint = FVector(FMath::RandRange(-6500.f, 6500.f), (FMath::RandBool() ? -800.f : 800.f), CityDeckZ);
	bHasWaypoint = true;

	if (CityActor)
	{
		CityActor->SetMissionBeacon(CurrentWaypoint, bHasWaypoint);
	}
}

void AGTA7GameMode::SelectChapter3Choice(int32 ChoiceIndex)
{
	if (!bAwaitingChapter3Choice) return;
	if (!bStoryMode || !StorySteps.IsValidIndex(CurrentStep) || StorySteps[CurrentStep].Kind != EGTA7StepKind::Choice) return;
	bAwaitingChapter3Choice = false;

	const int32 M = StorySteps[CurrentStep].Mission;
	ChoiceFlashText = FString::Printf(TEXT("CHOICE [%d]"), ChoiceIndex);
	ChoiceFlashTimer = 2.5f;

	// Choice consequences
	if (M == 4 && ChoiceIndex == 2)
	{
		WantedStars = FMath::Max(WantedStars, 1);
		WantedCooldown = 16.f;
	}
	if (M == 6 && ChoiceIndex == 2) Cash += 250;

	const int32 Next = CurrentStep + 1;
	const bool bMissionEnds = (Next >= StorySteps.Num()) || (StorySteps[Next].Mission != M);
	if (bMissionEnds)
	{
		QueueMissionOutro(M, ChoiceIndex);
		PassMission(M);
		if (Next >= StorySteps.Num())
		{
			bCampaignComplete = true;
			bStoryMode = false;
			return;
		}
		CurrentMission = StorySteps[Next].Mission;
		QueueMissionIntro(CurrentMission);
		BeginStep(Next);
		return;
	}
	BeginStep(Next);
}

void AGTA7GameMode::OnPlayerFiredWeapon(const FVector& ShotLoc)
{
	WantedStars = FMath::Clamp(WantedStars + 1, 1, 3);
	WantedCooldown = 18.f;
	if (CityActor)
	{
		CityActor->TriggerPedestriansFlee(ShotLoc);
	}
}

FString AGTA7GameMode::GetMissionCode() const
{
	if (!bStoryMode) return bCampaignComplete ? TEXT("CAMPAIGN COMPLETE") : TEXT("FREE ROAM");
	return FString::Printf(TEXT("M%02d"), CurrentMission);
}

FString AGTA7GameMode::GetMissionDisplayTitle() const
{
	if (!bStoryMode) return bCampaignComplete ? TEXT("Little Mexico 706 \u2014 Story Complete") : TEXT("Free Roam");
	return MissionTitle(CurrentMission);
}

FString AGTA7GameMode::GetActLabel() const
{
	if (!bStoryMode) return TEXT("LITTLE MEXICO \u2022 706");
	return ActTitle(CurrentMission);
}

FString AGTA7GameMode::GetStoryProgressLabel() const
{
	if (!bStoryMode) return FString::Printf(TEXT("%d / 15"), MissionsPassed);
	return FString::Printf(TEXT("M%02d / 15"), CurrentMission);
}

void AGTA7GameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (GameStateMode == EGTA7State::Playing)
	{
		if (APlayerController* FPC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (FPC->bShowMouseCursor) { UpdateInputMode(); }
			// Re-apply capture on the frames right after starting/resuming (after the menu mouse-up),
			// and again whenever the player clicks inside the viewport during gameplay.
			if (PendingCaptureFrames > 0)
			{
				--PendingCaptureFrames;
				ApplyGameplayCapture();
			}
			else if (FPC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || FPC->WasInputKeyJustReleased(EKeys::LeftMouseButton))
			{
				ApplyGameplayCapture();
			}
		}
	}

	if (APlayerController* GPC = GetWorld()->GetFirstPlayerController())
	{
		if (GameStateMode != EGTA7State::TitleScreen && (GPC->WasInputKeyJustPressed(EKeys::Escape) || GPC->WasInputKeyJustPressed(EKeys::Tab) || GPC->WasInputKeyJustPressed(EKeys::P)))
		{
			TogglePause();
			return;
		}
	}
	if (GameStateMode != EGTA7State::Playing) return;

	if (ShopNoticeTimer > 0.f) ShopNoticeTimer -= DeltaTime;
	if (MissionPassedTimer > 0.f) MissionPassedTimer -= DeltaTime;
	if (ChoiceFlashTimer > 0.f) ChoiceFlashTimer -= DeltaTime;

	if (WantedStars > 0)
	{
		WantedCooldown -= DeltaTime;
		if (WantedCooldown <= 0.f)
		{
			WantedStars--;
			WantedCooldown = (WantedStars > 0) ? 14.f : 0.f;
		}
	}

	if (DialogueTimer > 0.f)
	{
		DialogueTimer -= DeltaTime;
		if (DialogueTimer <= 0.f)
		{
			ActiveSpeaker.Empty();
			ActiveDialogue.Empty();
		}
	}
	if (DialogueTimer <= 0.f && DialogueQueue.Num() > 0)
	{
		FGTA7DialogueLine Next = DialogueQueue[0];
		DialogueQueue.RemoveAt(0);
		ActiveSpeaker = Next.Speaker;
		ActiveDialogue = Next.Text;
		DialogueTimer = Next.Duration;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* ActivePawn = PC ? PC->GetPawn() : nullptr;
	if (!ActivePawn) return;

	if (PC && PC->WasInputKeyJustPressed(EKeys::N) && IsStoryActive() && StorySteps.IsValidIndex(CurrentStep) && StorySteps[CurrentStep].Kind != EGTA7StepKind::Choice)
	{
		SkipStoryStep();
		return; // don't also auto-complete the next step on the same frame
	}

	if (bStoryMode && !bCampaignComplete && StorySteps.IsValidIndex(CurrentStep))
	{
		const FGTA7StoryStep& S = StorySteps[CurrentStep];
		const bool bDriving = Cast<AGTA7Vehicle>(ActivePawn) != nullptr;
		switch (S.Kind)
		{
		case EGTA7StepKind::EnterCar:
			if (bDriving) CompleteStep();
			break;
		case EGTA7StepKind::Waypoint:
			if ((!S.bDriveOnly || bDriving) && FVector::Dist2D(ActivePawn->GetActorLocation(), S.Waypoint) < 700.f)
			{
				CompleteStep();
			}
			break;
		case EGTA7StepKind::LoseHeat:
			if (WantedStars <= 0) CompleteStep();
			break;
		case EGTA7StepKind::Choice:
		default:
			break;
		}
		return;
	}

	// Free roam beacon loop
	if (!bStoryMode && bHasWaypoint && MissionStage >= 7 && FVector::Dist2D(ActivePawn->GetActorLocation(), CurrentWaypoint) < 650.f)
	{
		Cash += 600;
		QueueDialogue(TEXT("706 GARAGE"), TEXT("Drop complete! +$600 wired to the garage fund. Next run marked."), 4.0f);
		AdvanceMissionStage(7);
	}
}
