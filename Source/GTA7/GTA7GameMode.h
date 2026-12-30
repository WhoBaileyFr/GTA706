#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GTA7GameMode.generated.h"

class ALittleMexicoCity;

UENUM(BlueprintType)
enum class EGTA7State : uint8
{
	TitleScreen,
	Playing,
	Paused
};

USTRUCT()
struct FGTA7DialogueLine
{
	GENERATED_BODY()
	FString Speaker;
	FString Text;
	float Duration = 4.2f;
};

// One playable objective inside a story mission (M01-M15)
UENUM()
enum class EGTA7StepKind : uint8
{
	EnterCar,   // complete when Bailey gets behind the wheel
	Waypoint,   // complete when the player reaches CurrentWaypoint
	Choice,     // complete when the player presses [1] or [2]
	LoseHeat    // complete when the wanted level drops back to 0
};

USTRUCT()
struct FGTA7StoryStep
{
	GENERATED_BODY()
	int32 Mission = 1;
	EGTA7StepKind Kind = EGTA7StepKind::Waypoint;
	FString Title;
	FString Desc;
	FVector Waypoint = FVector::ZeroVector;
	bool bDriveOnly = false; // waypoint only counts while driving
	int32 HeatOnArrive = 0;  // wanted stars raised when this step begins
};

UCLASS()
class GTA7_API AGTA7GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGTA7GameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void StartStoryMode();
	void StartFreeRoam();
	void TogglePause();
	void ReturnToTitle();
	void QuitGame();
	void OnPlayerFiredWeapon(const FVector& ShotLoc);
	void SelectChapter3Choice(int32 ChoiceIndex);
	void ShowShopNotice(const FString& Title, const FString& Text, float Duration = 3.5f);
	void QueueDialogue(const FString& Speaker, const FString& Text, float Duration = 4.2f);

	// Story campaign helpers (pause menu + N key)
	void RestartCurrentMission();
	void SkipStoryStep();
	bool IsStoryActive() const { return bStoryMode && !bCampaignComplete; }
	FString GetMissionCode() const;
	FString GetMissionDisplayTitle() const;
	FString GetActLabel() const;
	FString GetStoryProgressLabel() const;

	EGTA7State GameStateMode = EGTA7State::TitleScreen;
	bool bShowControlsOverlay = false;
	float MouseSensitivity = 1.0f;

	// Story & Progression
	int32 MissionStage = 0; // current mission number 1-15 while in story, 0 in free roam
	int32 Cash = 1500; // Starting cash so every gun & outfit can be tested right away
	int32 WantedStars = 0;
	float WantedCooldown = 0.f;
	bool bAwaitingChapter3Choice = false;
	FString ChapterTitle = TEXT("ACT I \u2022 M01 \u2014 HOME AGAIN");
	FString ObjectiveTitle = TEXT("Home Again");
	FString ObjectiveDesc = TEXT("Hop in the red Ridgeback 441 or black Charger (F / E).");
	FVector CurrentWaypoint = FVector(1800.f, -920.f, 1500.f);
	bool bHasWaypoint = true;

	bool bStoryMode = false;
	bool bCampaignComplete = false;
	int32 CurrentMission = 1;     // 1-15
	int32 CurrentStep = 0;        // index into StorySteps
	int32 MissionsPassed = 0;     // 0-15
	FString MissionPassedTitle;
	FString MissionPassedSub;
	float MissionPassedTimer = 0.f;
	float ChoiceFlashTimer = 0.f;
	FString ChoiceFlashText;

	UPROPERTY()
	TArray<FGTA7StoryStep> StorySteps;

	// Active Subtitle
	TArray<FGTA7DialogueLine> DialogueQueue;
	FString ActiveSpeaker;
	FString ActiveDialogue;
	float DialogueTimer = 0.f;

	// Shop feedback banner
	FString ShopNoticeTitle;
	FString ShopNoticeText;
	float ShopNoticeTimer = 0.f;

	UPROPERTY()
	ALittleMexicoCity* CityActor = nullptr;

	static constexpr float CityDeckZ = 1500.f;

private:
	void AdvanceMissionStage(int32 NewStage);
	void UpdateInputMode();
	// macOS: a menu click's mouse-up can drop capture right after we resume, so re-apply
	// game-only capture for a few frames after every transition into Playing.
	int32 PendingCaptureFrames = 0;
	void ApplyGameplayCapture();

	void BuildStorySteps();
	void BeginMission(int32 MissionNumber);
	void BeginStep(int32 StepIndex);
	void CompleteStep();
	void PassMission(int32 MissionNumber);
	void QueueMissionIntro(int32 MissionNumber);
	void QueueMissionOutro(int32 MissionNumber, int32 ChoiceIndex);
	int32 FirstStepOfMission(int32 MissionNumber) const;
	int32 RewardForMission(int32 MissionNumber) const;
	FString MissionTitle(int32 MissionNumber) const;
	FString ActTitle(int32 MissionNumber) const;
};
