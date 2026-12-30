#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GTA7HUD.generated.h"

UCLASS()
class GTA7_API AGTA7HUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	bool IsWeaponWheelOpen() const { return bShowWeaponWheel; }

private:
	bool bShowFullMap = false;
	bool bShowControls = false;
	bool bShowMissionLog = false;
	bool bShowWeaponWheel = false;
	int32 WheelSelectedSlot = 0;
	int32 TitleSelectedIndex = 0;      // Play Story highlighted by default
	bool bTitleMouseMoved = false;     // hover only counts after the mouse actually moves
	bool bTitleMouseInit = false;
	float TitleMouseStartX = 0.f;
	float TitleMouseStartY = 0.f;

	bool IsHovered(float X, float Y, float W, float H) const;
	bool DrawMenuRow(float X, float Y, float W, float H, const FString& Label, float Scale);
	bool DrawMenuButton(float X, float Y, float W, float H, const FString& Label, bool bPrimary);
	void DrawScrim(float W, float H, float MaxAlpha, float FadeEndX);
	void DrawTitleScreen(float W, float H);
	void DrawPauseMenu(float W, float H);
	void DrawFullScreenMap(float W, float H);
	void DrawControlsCard(float W, float H);
	void DrawMissionLog(float W, float H);
	void DrawGameplayHUD(float W, float H);
	void DrawMinimap(float W, float H);
	void DrawWeaponWheel(float W, float H);
	void DrawStar(float CX, float CY, float R, const FLinearColor& Color);
};
