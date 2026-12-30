#include "GTA7HUD.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputCoreTypes.h"
#include "GTA7GameMode.h"
#include "BaileyCharacter.h"
#include "GTA7Vehicle.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "LittleMexicoCity.h"

// ---- Rockstar / GTA VI inspired palette ----
namespace LMUI
{
	static const FLinearColor Obsidian(0.09f, 0.10f, 0.14f, 1.f);     // GTA VI Charcoal-Navy
	static const FLinearColor Gold(0.95f, 0.34f, 0.62f, 1.f);         // GTA VI Vice Pink
	static const FLinearColor Coral(0.76f, 0.60f, 0.98f, 1.f);        // GTA VI Soft Lavender
	static const FLinearColor White(0.96f, 0.96f, 0.97f, 1.f);
	static const FLinearColor Muted(0.66f, 0.67f, 0.71f, 1.f);
	static const FLinearColor Health(0.36f, 0.80f, 0.36f, 1.f);
	static const FLinearColor Armor(0.30f, 0.78f, 0.95f, 1.f);
	static const FLinearColor CashGreen(0.45f, 0.86f, 0.50f, 1.f);

	static FLinearColor A(const FLinearColor& C, float Alpha) { return FLinearColor(C.R, C.G, C.B, Alpha); }
}

bool AGTA7HUD::IsHovered(float X, float Y, float W, float H) const
{
	APlayerController* PC = GetOwningPlayerController();
	float MX = 0.f, MY = 0.f;
	if (PC && PC->GetMousePosition(MX, MY))
	{
		return (MX >= X && MX <= X + W && MY >= Y && MY <= Y + H);
	}
	return false;
}

// Left-aligned editorial menu row: no box, thin 3px gold accent bar on hover
bool AGTA7HUD::DrawMenuRow(float X, float Y, float W, float H, const FString& Label, float Scale)
{
	APlayerController* PC = GetOwningPlayerController();
	const bool bHover = IsHovered(X, Y, W, H);
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;

	DrawRect(LMUI::A(LMUI::Obsidian, bHover ? 0.95f : 0.86f), X, Y, W, H);
	DrawRect(LMUI::A(LMUI::White, bHover ? 0.35f : 0.14f), X, Y + H - 1.f, W, 1.f);
	DrawRect(LMUI::A(LMUI::Obsidian, bHover ? 0.95f : 0.86f), X, Y, W, H);
	DrawRect(LMUI::A(LMUI::White, bHover ? 0.35f : 0.14f), X, Y + H - 1.f, W, 1.f);
	if (bHover)
	{
		DrawRect(LMUI::A(LMUI::Gold, 0.24f), X, Y, W, H);
		DrawRect(LMUI::Gold, X, Y, 5.f, H);
	}
	float TW = 0.f, TH = 0.f;
	GetTextSize(Label, TW, TH, Font, Scale);
	DrawText(Label, bHover ? LMUI::Gold : LMUI::White, X + 24.f, Y + (H - TH) * 0.5f, Font, Scale * 1.2f, false);

	return bHover && PC && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
}

// Small sleek pill button (used for the in-game MENU pill and BACK)
bool AGTA7HUD::DrawMenuButton(float X, float Y, float W, float H, const FString& Label, bool bPrimary)
{
	APlayerController* PC = GetOwningPlayerController();
	const bool bHover = IsHovered(X, Y, W, H);
	DrawRect(LMUI::A(LMUI::Obsidian, bHover ? 0.85f : 0.55f), X, Y, W, H);
	DrawRect(bHover ? LMUI::Gold : LMUI::A(LMUI::Gold, 0.55f), X, Y, 2.f, H);

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	float TW = 0.f, TH = 0.f;
	GetTextSize(Label, TW, TH, Font, 0.9f);
	DrawText(Label, bPrimary ? LMUI::Gold : (bHover ? LMUI::White : LMUI::A(LMUI::White, 0.85f)), X + (W - TW) * 0.5f + 1.f, Y + (H - TH) * 0.5f, Font, 0.9f, false);

	return bHover && PC && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
}

// Left-to-right dark gradient scrim (keeps the live 3D city visible on the right)
void AGTA7HUD::DrawScrim(float W, float H, float MaxAlpha, float FadeEndX)
{
	const int32 Strips = 48;
	const float SW = FadeEndX / Strips;
	for (int32 i = 0; i < Strips; ++i)
	{
		const float T = 1.f - (float)i / (float)Strips;
		const float Alpha = MaxAlpha * T * T;
		DrawRect(LMUI::A(LMUI::Obsidian, Alpha), i * SW, 0.f, SW + 1.f, H);
	}
}

void AGTA7HUD::DrawStar(float CX, float CY, float R, const FLinearColor& Color)
{
	// Five-point star drawn as lines from the center fan (clean at HUD scale)
	const int32 N = 10;
	FVector2D P[10];
	for (int32 i = 0; i < N; ++i)
	{
		const float Ang = -PI * 0.5f + i * PI / 5.f;
		const float Rad = (i % 2 == 0) ? R : R * 0.45f;
		P[i] = FVector2D(CX + FMath::Cos(Ang) * Rad, CY + FMath::Sin(Ang) * Rad);
	}
	for (int32 i = 0; i < N; ++i)
	{
		const FVector2D& A = P[i];
		const FVector2D& B = P[(i + 1) % N];
		DrawLine(CX, CY, A.X, A.Y, Color, 1.5f);
		DrawLine(A.X, A.Y, B.X, B.Y, Color, 1.6f);
	}
	// fill with a small solid core so lit stars read clearly
	DrawRect(Color, CX - R * 0.28f, CY - R * 0.28f, R * 0.56f, R * 0.56f);
}

void AGTA7HUD::DrawControlsCard(float W, float H)
{
	const float CW = 600.f, CH = 470.f;
	const float CX = (W - CW) * 0.5f, CY = (H - CH) * 0.5f;
	DrawRect(LMUI::A(FLinearColor::Black, 0.35f), 0.f, 0.f, W, H);
	DrawRect(LMUI::A(LMUI::Obsidian, 0.94f), CX, CY, CW, CH);
	DrawRect(LMUI::Gold, CX, CY, CW, 2.f);

	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	DrawText(TEXT("CONTROLS"), LMUI::White, CX + 36.f, CY + 26.f, BigFont, 1.35f);
	DrawText(TEXT("MACBOOK NEO  \u2022  KEYBOARD, MOUSE & TRACKPAD"), LMUI::Coral, CX + 36.f, CY + 62.f, Font, 0.85f);

	const TCHAR* Keys[] = {
		TEXT("W A S D"), TEXT("MOUSE"), TEXT("SPACE"), TEXT("LEFT SHIFT"), TEXT("LEFT CLICK"),
		TEXT("RIGHT CLICK"), TEXT("R"), TEXT("F"), TEXT("E"), TEXT("1 / 2"), TEXT("N"), TEXT("TAB / ESC / P")
	};
	const TCHAR* Actions[] = {
		TEXT("Move on foot  \u2022  Drive & steer"),
		TEXT("Look around  \u2022  360\u00b0 camera orbit"),
		TEXT("Jump  \u2022  Handbrake drift while driving"),
		TEXT("Sprint"),
		TEXT("Shoot"),
		TEXT("Aim over the shoulder"),
		TEXT("Reload"),
		TEXT("Enter / exit car"),
		TEXT("Use shop or garage  \u2022  Enter / exit car"),
		TEXT("Answer story choices"),
		TEXT("Skip the current story objective"),
		TEXT("Pause menu")
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Keys); ++i)
	{
		const float RY = CY + 96.f + i * 27.f;
		DrawText(Keys[i], LMUI::Gold, CX + 36.f, RY, Font, 0.95f);
		DrawText(Actions[i], LMUI::A(LMUI::White, 0.9f), CX + 190.f, RY, Font, 0.95f);
	}
}

void AGTA7HUD::DrawTitleScreen(float W, float H)
{
	AGTA7GameMode* GM = Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode());
	if (!GM) return;

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : Font;

	// Exact same GTA VI dark charcoal-navy Pause Menu design on launch!
	DrawRect(FLinearColor(0.07f, 0.08f, 0.12f, 0.72f), 0.f, 0.f, W, H);
	const float SideW = FMath::Clamp(W * 0.28f, 290.f, 380.f);
	DrawRect(FLinearColor(0.09f, 0.10f, 0.14f, 0.97f), 0.f, 0.f, SideW, H);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.08f), SideW, 0.f, 1.f, H);

	const FLinearColor VicePink(0.95f, 0.34f, 0.62f, 1.f);
	DrawText(TEXT("VII"), VicePink, 32.f, 28.f, BigFont, 2.4f);

	float MouseX = 0.f, MouseY = 0.f;
	APlayerController* PC = GetOwningPlayerController();
	bool bClicked = false;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
		int32 VPX = 0, VPY = 0;
		PC->GetViewportSize(VPX, VPY);
		if (VPX > 0 && VPY > 0)
		{
			MouseX *= (W / (float)VPX);
			MouseY *= (H / (float)VPY);
		}
		bClicked = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}

	// Mouse hover only takes over after the cursor actually moves, so a cursor left resting
	// over "Quit Game" at launch never highlights it and a stray click can never quit.
	if (!bTitleMouseInit) { bTitleMouseInit = true; TitleMouseStartX = MouseX; TitleMouseStartY = MouseY; }
	if (FMath::Abs(MouseX - TitleMouseStartX) > 3.f || FMath::Abs(MouseY - TitleMouseStartY) > 3.f) bTitleMouseMoved = true;
	if (PC && !GM->bShowControlsOverlay)
	{
		if (PC->WasInputKeyJustPressed(EKeys::Down) || PC->WasInputKeyJustPressed(EKeys::S)) TitleSelectedIndex = (TitleSelectedIndex + 1) % 4;
		if (PC->WasInputKeyJustPressed(EKeys::Up) || PC->WasInputKeyJustPressed(EKeys::W)) TitleSelectedIndex = (TitleSelectedIndex + 3) % 4;
	}
	int32 TitleItemIndex = 0;
	int32 TitleActivate = -1;

	auto DrawVIItem = [&](float Y, const FString& Label) -> bool {
		const float X = 16.f;
		const float IW = SideW - 32.f;
		const float IH = 44.f;
		const int32 MyIndex = TitleItemIndex++;
		const bool bMouseHov = bTitleMouseMoved && (MouseX >= X && MouseX <= X + IW && MouseY >= Y && MouseY <= Y + IH);
		if (bMouseHov) TitleSelectedIndex = MyIndex;
		const bool bHov = bMouseHov || (!bTitleMouseMoved && TitleSelectedIndex == MyIndex) || (bTitleMouseMoved && TitleSelectedIndex == MyIndex && !(MouseX >= X && MouseX <= SideW));
		if (bHov)
		{
			for (int32 s = 0; s < 8; ++s)
			{
				float a = 0.96f * (1.f - (float)s / 9.f);
				DrawRect(FLinearColor(1.f, 1.f, 1.f, a), X + s * (IW / 8.f), Y, (IW / 8.f) + 1.f, IH);
			}
			DrawRect(VicePink, X, Y, 4.f, IH);
		}
		DrawText(Label, bHov ? FLinearColor(0.06f, 0.07f, 0.11f, 1.f) : FLinearColor(0.92f, 0.94f, 0.98f, 1.f), X + 22.f, Y + 12.f, Font, 1.15f);
		if (bMouseHov && bClicked) TitleActivate = MyIndex;
		return false;
	};

	float Y = 148.f;
	const float Step = 50.f;
	DrawVIItem(Y, TEXT("Play Story")); Y += Step;
	DrawVIItem(Y, TEXT("Free Roam")); Y += Step;
	DrawVIItem(Y, TEXT("Controls")); Y += Step;
	DrawVIItem(Y, TEXT("Quit Game"));

	// Right-aligned GTA VI Title / Edition column (matches Pause Menu right side!)
	const float RightEdge = W - 48.f;
	const float ColW = 300.f;
	const float ColX = RightEdge - ColW;
	FString TopTag = TEXT("GRAND THEFT AUTO");
	FString MainTitle = TEXT("LITTLE MEXICO");
	float TW = 0.f, TH = 0.f, MW = 0.f, MH = 0.f;
	GetTextSize(TopTag, TW, TH, Font, 0.95f);
	GetTextSize(MainTitle, MW, MH, BigFont, 1.45f);
	DrawText(TopTag, FLinearColor(0.85f, 0.87f, 0.92f, 1.f), RightEdge - TW, 108.f, Font, 0.95f);
	DrawText(MainTitle, VicePink, RightEdge - MW, 134.f, BigFont, 1.45f);

	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), ColX, 188.f, ColW, 1.f);
	DrawText(TEXT("706 Studios  •  Beta 1.0"), FLinearColor(0.88f, 0.90f, 0.95f, 1.f), ColX + 8.f, 202.f, Font, 1.0f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), ColX, 238.f, ColW, 1.f);
	DrawText(TEXT("15 Story Missions  •  54 Buildings"), FLinearColor(0.88f, 0.90f, 0.95f, 1.f), ColX + 8.f, 252.f, Font, 1.0f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), ColX, 288.f, ColW, 1.f);
	DrawText(TEXT("MacBook Neo  •  Native UE 5.9"), FLinearColor(0.42f, 0.92f, 0.52f, 1.f), ColX + 8.f, 302.f, Font, 0.95f);

	DrawText(TEXT("ENTER  PLAY STORY     CLICK  SELECT"), FLinearColor(0.82f, 0.84f, 0.90f, 0.9f), W - 360.f, H - 36.f, Font, 0.88f);

	if (GM->bShowControlsOverlay)
	{
		DrawControlsCard(W, H);
	}

	if (PC && !GM->bShowControlsOverlay && PC->WasInputKeyJustPressed(EKeys::Enter))
	{
		TitleActivate = TitleSelectedIndex;
	}
	switch (TitleActivate)
	{
	case 0: GM->bShowControlsOverlay = false; GM->StartStoryMode(); break;
	case 1: GM->bShowControlsOverlay = false; GM->StartFreeRoam(); break;
	case 2: GM->bShowControlsOverlay = !GM->bShowControlsOverlay; break;
	case 3: GM->QuitGame(); break;
	default: break;
	}
}

void AGTA7HUD::DrawMissionLog(float W, float H)
{
	AGTA7GameMode* GM = Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode());
	if (!GM) return;
	const float CW = 620.f, CH = 300.f;
	const float CX = (W - CW) * 0.5f, CY = (H - CH) * 0.5f;
	DrawRect(LMUI::A(LMUI::Obsidian, 0.94f), CX, CY, CW, CH);
	DrawRect(LMUI::Gold, CX, CY, CW, 2.f);

	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	DrawText(TEXT("MISSION LOG"), LMUI::White, CX + 36.f, CY + 26.f, BigFont, 1.35f);
	DrawText(GM->GetStoryProgressLabel(), LMUI::Gold, CX + CW - 120.f, CY + 32.f, BigFont, 1.0f);

	DrawText(GM->GetActLabel(), LMUI::Coral, CX + 36.f, CY + 84.f, Font, 0.9f);
	DrawText(GM->GetMissionCode() + TEXT("  \u2014  ") + GM->GetMissionDisplayTitle().ToUpper(), LMUI::White, CX + 36.f, CY + 108.f, BigFont, 1.15f);

	DrawText(TEXT("CURRENT OBJECTIVE"), LMUI::Muted, CX + 36.f, CY + 160.f, Font, 0.8f);
	DrawText(GM->ObjectiveTitle, LMUI::Gold, CX + 36.f, CY + 180.f, Font, 1.05f);
	DrawText(GM->ObjectiveDesc, LMUI::A(LMUI::White, 0.88f), CX + 36.f, CY + 206.f, Font, 0.9f);

	DrawRect(LMUI::A(LMUI::White, 0.12f), CX + 36.f, CY + 244.f, CW - 72.f, 1.f);
	DrawText(FString::Printf(TEXT("MISSIONS PASSED   %d / 15"), GM->MissionsPassed), LMUI::Muted, CX + 36.f, CY + 258.f, Font, 0.85f);
}

void AGTA7HUD::DrawFullScreenMap(float W, float H)
{
	AGTA7GameMode* GM = GetWorld() ? Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	APawn* Pawn = GetOwningPawn();
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : Font;

	// Cool pale-slate GTA VI map backdrop
	DrawRect(FLinearColor(0.76f, 0.78f, 0.82f, 0.98f), 0.f, 0.f, W, H);
	// Subtle water / park edges
	DrawRect(FLinearColor(0.45f, 0.68f, 0.50f, 0.85f), W * 0.78f, 58.f, W * 0.22f, H - 58.f);
	DrawRect(FLinearColor(0.24f, 0.56f, 0.72f, 0.92f), W * 0.86f, 58.f, W * 0.14f, H - 58.f);

	// Top GTA VI dark header bar
	DrawRect(FLinearColor(0.08f, 0.09f, 0.13f, 0.96f), 0.f, 0.f, W, 56.f);
	DrawText(TEXT("BAILEY"), FLinearColor(0.65f, 0.68f, 0.75f, 1.f), W * 0.34f, 18.f, Font, 1.05f);
	DrawText(TEXT("MAP"), FLinearColor(0.95f, 0.32f, 0.62f, 1.f), W * 0.45f, 18.f, BigFont, 1.15f);
	DrawRect(FLinearColor(0.95f, 0.32f, 0.62f, 1.f), W * 0.445f, 52.f, 54.f, 3.f);
	DrawText(TEXT("BRIEF"), FLinearColor(0.65f, 0.68f, 0.75f, 1.f), W * 0.53f, 18.f, Font, 1.05f);
	DrawText(TEXT("PROGRESS"), FLinearColor(0.65f, 0.68f, 0.75f, 1.f), W * 0.62f, 18.f, Font, 1.05f);
	if (GM)
	{
		DrawText(FString::Printf(TEXT("$%d"), GM->Cash), FLinearColor(0.42f, 0.92f, 0.52f, 1.f), W - 140.f, 16.f, BigFont, 1.2f);
	}

	// Left dark vertical icon bar
	DrawRect(FLinearColor(0.08f, 0.09f, 0.13f, 0.95f), 14.f, 72.f, 44.f, 320.f);
	DrawText(TEXT("G"), FLinearColor(1.f, 0.80f, 0.15f, 1.f), 28.f, 92.f, Font, 1.1f);
	DrawText(TEXT("C"), FLinearColor(0.25f, 0.88f, 1.f, 1.f), 28.f, 138.f, Font, 1.1f);
	DrawText(TEXT("W"), FLinearColor(1.f, 0.52f, 0.12f, 1.f), 28.f, 184.f, Font, 1.1f);
	DrawText(TEXT("H"), FLinearColor(0.32f, 0.92f, 0.45f, 1.f), 28.f, 230.f, Font, 1.1f);
	DrawText(TEXT("M"), FLinearColor(1.f, 0.88f, 0.10f, 1.f), 28.f, 276.f, Font, 1.1f);

	// Map coordinate projection
	const float MapCX = W * 0.48f;
	const float MapCY = H * 0.53f;
	const float Scale = FMath::Min(W, H) / 26000.f;
	auto ToMap = [&](const FVector& Pos) -> FVector2D {
		return FVector2D(MapCX + Pos.X * Scale, MapCY + Pos.Y * Scale);
	};

	// Roads
	const float AveYs[5] = { -8200.f, -3000.f, 0.f, 3000.f, 8200.f };
	for (float AY : AveYs)
	{
		FVector2D A = ToMap(FVector(-12000.f, AY, 0.f));
		FVector2D B = ToMap(FVector(12000.f, AY, 0.f));
		DrawRect(FLinearColor(0.92f, 0.93f, 0.95f, 1.f), A.X, A.Y - 6.f, B.X - A.X, 12.f);
	}
	const float StXs[4] = { -8800.f, -5000.f, 5000.f, 8800.f };
	for (float SX : StXs)
	{
		FVector2D A = ToMap(FVector(SX, -11000.f, 0.f));
		FVector2D B = ToMap(FVector(SX, 11000.f, 0.f));
		DrawRect(FLinearColor(0.92f, 0.93f, 0.95f, 1.f), A.X - 6.f, A.Y, 12.f, B.Y - A.Y);
	}

	// Buildings & Shops
	ALittleMexicoCity* City = nullptr;
	{ TActorIterator<ALittleMexicoCity> It(GetWorld()); if (It) { City = *It; } }
	if (City)
	{
		for (const FBuildingFootprint& B : City->BuildingFootprints)
		{
			FVector2D P = ToMap(B.Location);
			float BW = FMath::Max(6.f, B.Size.X * Scale);
			float BH = FMath::Max(6.f, B.Size.Y * Scale);
			DrawRect(FLinearColor(0.55f, 0.62f, 0.72f, 0.95f), P.X - BW * 0.5f, P.Y - BH * 0.5f, BW, BH);
		}
		for (const FShopZone& S : City->ShopZones)
		{
			FVector2D P = ToMap(S.Location);
			DrawRect(FLinearColor(0.08f, 0.09f, 0.13f, 0.95f), P.X - 10.f, P.Y - 10.f, 20.f, 20.f);
			DrawRect(S.Color, P.X - 8.f, P.Y - 8.f, 16.f, 16.f);
			DrawText(S.Name, FLinearColor(0.1f, 0.12f, 0.18f, 1.f), P.X + 12.f, P.Y - 7.f, Font, 0.78f);
		}
	}

	// Mission Waypoint
	if (GM && GM->bHasWaypoint)
	{
		FVector2D WP = ToMap(GM->CurrentWaypoint);
		DrawRect(FLinearColor(1.f, 0.85f, 0.1f, 1.f), WP.X - 9.f, WP.Y - 9.f, 18.f, 18.f);
		DrawText(TEXT("MISSION"), FLinearColor(0.08f, 0.09f, 0.13f, 1.f), WP.X + 12.f, WP.Y - 7.f, Font, 0.85f);
	}

	// Player blip
	if (Pawn)
	{
		FVector2D PP = ToMap(Pawn->GetActorLocation());
		DrawRect(FLinearColor(0.95f, 0.25f, 0.55f, 1.f), PP.X - 8.f, PP.Y - 8.f, 16.f, 16.f);
		DrawRect(FLinearColor::White, PP.X - 4.f, PP.Y - 4.f, 8.f, 8.f);
	}

	// Bottom-left district badge (exact green GTA VI style!)
	DrawRect(FLinearColor(0.09f, 0.52f, 0.34f, 0.96f), 16.f, H - 48.f, 220.f, 32.f);
	DrawText(TEXT("Little Mexico  •  706"), FLinearColor::White, 28.f, H - 41.f, Font, 0.95f);

	// Back button bottom-right
	if (DrawMenuRow(W - 210.f, H - 56.f, 190.f, 40.f, TEXT("BACK TO MENU"), 0.95f))
	{
		bShowFullMap = false;
	}
}

void AGTA7HUD::DrawPauseMenu(float W, float H)
{
	if (bShowFullMap)
	{
		DrawFullScreenMap(W, H);
		return;
	}

	AGTA7GameMode* GM = GetWorld() ? Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : Font;

	// Dimmed translucent right canvas over live game
	DrawRect(FLinearColor(0.07f, 0.08f, 0.12f, 0.72f), 0.f, 0.f, W, H);

	// Exact GTA VI solid charcoal-navy left sidebar (28% width)
	const float SideW = FMath::Clamp(W * 0.28f, 290.f, 380.f);
	DrawRect(FLinearColor(0.09f, 0.10f, 0.14f, 0.97f), 0.f, 0.f, SideW, H);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.08f), SideW, 0.f, 1.f, H);

	// Top-left pink/magenta VII emblem (matches reference!)
	const FLinearColor VicePink(0.95f, 0.34f, 0.62f, 1.f);
	DrawText(TEXT("VII"), VicePink, 32.f, 28.f, BigFont, 2.4f);

	// Left sidebar navigation with sleek GTA VI white-gradient hover bar
	float MouseX = 0.f, MouseY = 0.f;
	APlayerController* PC = GetOwningPlayerController();
	bool bClicked = false;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
		int32 VPX = 0, VPY = 0;
		PC->GetViewportSize(VPX, VPY);
		if (VPX > 0 && VPY > 0)
		{
			MouseX *= (W / (float)VPX);
			MouseY *= (H / (float)VPY);
		}
		bClicked = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}

	auto DrawVIItem = [&](float Y, const FString& Label) -> bool {
		const float X = 16.f;
		const float IW = SideW - 32.f;
		const float IH = 44.f;
		const bool bHov = (MouseX >= X && MouseX <= X + IW && MouseY >= Y && MouseY <= Y + IH);
		if (bHov)
		{
			// White-to-transparent horizontal gradient bar (exact GTA VI Settings hover!)
			for (int32 s = 0; s < 8; ++s)
			{
				float a = 0.96f * (1.f - (float)s / 9.f);
				DrawRect(FLinearColor(1.f, 1.f, 1.f, a), X + s * (IW / 8.f), Y, (IW / 8.f) + 1.f, IH);
			}
			DrawRect(VicePink, X, Y, 4.f, IH);
		}
		DrawText(Label, bHov ? FLinearColor(0.06f, 0.07f, 0.11f, 1.f) : FLinearColor(0.92f, 0.94f, 0.98f, 1.f), X + 22.f, Y + 12.f, Font, 1.15f);
		return bHov && bClicked;
	};

	float Y = 148.f;
	const float Step = 50.f;
	if (DrawVIItem(Y, TEXT("Map")))             { bShowFullMap = true; bShowControls = false; bShowMissionLog = false; } Y += Step;
	if (DrawVIItem(Y, TEXT("Resume Game")))     { bShowControls = false; bShowMissionLog = false; if (GM) GM->TogglePause(); } Y += Step;
	if (DrawVIItem(Y, TEXT("Mission Log")))     { bShowMissionLog = !bShowMissionLog; bShowControls = false; } Y += Step;
	if (DrawVIItem(Y, TEXT("Controls")))        { bShowControls = !bShowControls; bShowMissionLog = false; } Y += Step;
	if (DrawVIItem(Y, TEXT("Restart Mission"))) { bShowControls = false; bShowMissionLog = false; if (GM) { GM->RestartCurrentMission(); GM->TogglePause(); } } Y += Step;
	if (DrawVIItem(Y, TEXT("Return to Title"))) { bShowControls = false; bShowMissionLog = false; if (GM) GM->ReturnToTitle(); } Y += Step;
	if (DrawVIItem(Y, TEXT("Quit Game")))       { UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false); }

	// Right-aligned GTA VI Chapter / Mission quick-actions column (matches Image 1 right side!)
	const float RightEdge = W - 48.f;
	const float ColW = 280.f;
	const float ColX = RightEdge - ColW;
	if (GM)
	{
		FString Act = GM->GetActLabel().ToUpper();
		FString MTitle = GM->GetMissionDisplayTitle().ToUpper();
		float AW = 0.f, AH = 0.f, MW = 0.f, MH = 0.f;
		GetTextSize(Act, AW, AH, Font, 0.95f);
		GetTextSize(MTitle, MW, MH, BigFont, 1.25f);
		DrawText(Act, FLinearColor(0.85f, 0.87f, 0.92f, 1.f), RightEdge - AW, 108.f, Font, 0.95f);
		DrawText(MTitle, VicePink, RightEdge - MW, 134.f, BigFont, 1.25f);

		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), ColX, 182.f, ColW, 1.f);
		DrawText(FString::Printf(TEXT("Cash  $%d"), GM->Cash), FLinearColor(0.42f, 0.92f, 0.52f, 1.f), ColX + 8.f, 196.f, Font, 1.0f);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), ColX, 232.f, ColW, 1.f);
		DrawText(FString::Printf(TEXT("Story Progress  %d / 15"), GM->MissionsPassed), FLinearColor(0.88f, 0.90f, 0.95f, 1.f), ColX + 8.f, 246.f, Font, 1.0f);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), ColX, 282.f, ColW, 1.f);
		DrawText(GM->ObjectiveTitle, FLinearColor(1.f, 0.82f, 0.25f, 1.f), ColX + 8.f, 298.f, Font, 0.95f);
	}

	// Bottom-right subtle GTA VI key hints
	DrawText(TEXT("TAB / ESC  RESUME     CLICK  SELECT"), FLinearColor(0.82f, 0.84f, 0.90f, 0.9f), W - 360.f, H - 36.f, Font, 0.88f);

	if (bShowControls)   { DrawControlsCard(W, H); }
	if (bShowMissionLog) { DrawMissionLog(W, H); }
}

void AGTA7HUD::DrawMinimap(float W, float H)
{
	(void)W;
	AGTA7GameMode* GM = Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode());
	APlayerController* PC = GetOwningPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P) return;

	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;

	// Exact GTA VI bottom-left frosted-glass GPS minimap
	const float MW = 216.f;
	const float MH = 132.f;
	const float MX = 24.f;
	const float MY = H - MH - 24.f;

	// Soft translucent glass backdrop + subtle 1px light edge
	DrawRect(FLinearColor(0.14f, 0.19f, 0.28f, 0.68f), MX, MY, MW, MH);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.18f), MX, MY, MW, 1.f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.18f), MX, MY + MH - 1.f, MW, 1.f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.18f), MX, MY, 1.f, MH);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.18f), MX + MW - 1.f, MY, 1.f, MH);

	const FVector PLoc = P->GetActorLocation();
	const float Scale = 1.f / 55.f;
	const float CX = MX + MW * 0.5f;
	const float CY = MY + MH * 0.55f;

	auto SX = [&](float WX) { return CX + (WX - PLoc.X) * Scale; };
	auto SY = [&](float WY) { return CY + (WY - PLoc.Y) * Scale; };
	auto ClipX = [&](float X) { return FMath::Clamp(X, MX + 2.f, MX + MW - 2.f); };
	auto ClipY = [&](float Y) { return FMath::Clamp(Y, MY + 2.f, MY + MH - 2.f); };
	auto Inside = [&](float X, float Y) { return X >= MX + 4.f && X <= MX + MW - 4.f && Y >= MY + 4.f && Y <= MY + MH - 4.f; };

	// Clean road grid
	const FLinearColor RoadCol(0.46f, 0.54f, 0.66f, 0.55f);
	const float AveY[5] = { -8200.f, -3000.f, 0.f, 3000.f, 8200.f };
	const float StX[4] = { -8800.f, -5000.f, 5000.f, 8800.f };
	for (int32 i = 0; i < 5; ++i)
	{
		const float Y = SY(AveY[i]);
		if (Y < MY + 2.f || Y > MY + MH - 2.f) continue;
		const float X0 = ClipX(SX(-16000.f));
		const float X1 = ClipX(SX(16000.f));
		if (X1 > X0) DrawRect(RoadCol, X0, Y - 2.f, X1 - X0, 4.f);
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const float X = SX(StX[i]);
		if (X < MX + 2.f || X > MX + MW - 2.f) continue;
		const float Y0 = ClipY(SY(-13000.f));
		const float Y1 = ClipY(SY(13000.f));
		if (Y1 > Y0) DrawRect(RoadCol, X - 2.f, Y0, 4.f, Y1 - Y0);
	}

	ALittleMexicoCity* City = nullptr;
	{
		TActorIterator<ALittleMexicoCity> It(GetWorld());
		if (It) { City = *It; }
	}

	// Subtle building silhouettes
	if (City)
	{
		for (const FBuildingFootprint& B : City->BuildingFootprints)
		{
			const float X0 = ClipX(SX(B.Location.X - B.Size.X * 0.5f));
			const float X1 = ClipX(SX(B.Location.X + B.Size.X * 0.5f));
			const float Y0 = ClipY(SY(B.Location.Y - B.Size.Y * 0.5f));
			const float Y1 = ClipY(SY(B.Location.Y + B.Size.Y * 0.5f));
			if (X1 - X0 < 0.5f || Y1 - Y0 < 0.5f) continue;
			DrawRect(FLinearColor(0.24f, 0.30f, 0.42f, 0.58f), X0, Y0, X1 - X0, Y1 - Y0);
		}
	}

	// Shop blips (minimal clean dots)
	if (City)
	{
		for (const FShopZone& S : City->ShopZones)
		{
			FLinearColor Col(0.42f, 0.94f, 0.62f, 0.95f);
			if (S.Type == TEXT("Gun"))           Col = FLinearColor(0.95f, 0.34f, 0.62f, 0.95f);
			else if (S.Type == TEXT("Clothing")) Col = FLinearColor(0.38f, 0.92f, 0.88f, 0.95f);
			else if (S.Type == TEXT("Garage"))   Col = FLinearColor(0.75f, 0.58f, 1.00f, 0.95f);
			const float BX = FMath::Clamp(SX(S.Location.X), MX + 6.f, MX + MW - 6.f);
			const float BY = FMath::Clamp(SY(S.Location.Y), MY + 6.f, MY + MH - 6.f);
			DrawRect(Col, BX - 3.f, BY - 3.f, 6.f, 6.f);
		}
	}

	// Glowing Vice-Pink GPS route line + waypoint + top-left distance (exact GTA VI reference!)
	if (GM && GM->bHasWaypoint)
	{
		const FLinearColor VicePink(0.95f, 0.34f, 0.62f, 0.96f);
		const float BX = FMath::Clamp(SX(GM->CurrentWaypoint.X), MX + 6.f, MX + MW - 6.f);
		const float BY = FMath::Clamp(SY(GM->CurrentWaypoint.Y), MY + 6.f, MY + MH - 6.f);
		// L-shaped street GPS route in glowing Vice Pink
		const float MidX = BX;
		const float MidY = CY;
		DrawLine(CX, CY, MidX, MidY, VicePink, 3.2f);
		DrawLine(MidX, MidY, BX, BY, VicePink, 3.2f);
		DrawRect(VicePink, BX - 4.5f, BY - 4.5f, 9.f, 9.f);
		DrawRect(FLinearColor::White, BX - 2.f, BY - 2.f, 4.f, 4.f);

		const float DistM = FVector::Dist2D(PLoc, GM->CurrentWaypoint) / 100.f;
		const FString DistStr = (DistM >= 400.f) ? FString::Printf(TEXT("%.2f mi"), DistM / 1609.34f) : FString::Printf(TEXT("%d m"), FMath::RoundToInt(DistM));
		DrawText(DistStr, FLinearColor(0.f, 0.f, 0.f, 0.75f), MX + 9.5f, MY + 7.5f, SmallFont, 0.95f);
		DrawText(DistStr, FLinearColor(0.96f, 0.97f, 1.f, 0.92f), MX + 8.f, MY + 6.f, SmallFont, 0.95f);
	}

	// Crisp white player GPS arrow
	{
		const float YawRad = FMath::DegreesToRadians(P->GetActorRotation().Yaw);
		const FVector2D Fwd(FMath::Cos(YawRad), FMath::Sin(YawRad));
		const FVector2D Side(-Fwd.Y, Fwd.X);
		const FVector2D Tip = FVector2D(CX, CY) + Fwd * 7.f;
		const FVector2D L = FVector2D(CX, CY) - Fwd * 5.f + Side * 4.5f;
		const FVector2D R = FVector2D(CX, CY) - Fwd * 5.f - Side * 4.5f;
		DrawLine(Tip.X, Tip.Y, L.X, L.Y, FLinearColor::White, 2.4f);
		DrawLine(Tip.X, Tip.Y, R.X, R.Y, FLinearColor::White, 2.4f);
		DrawLine(L.X, L.Y, R.X, R.Y, FLinearColor::White, 1.8f);
	}
}

void AGTA7HUD::DrawWeaponWheel(float W, float H)
{
	APlayerController* PC = GetOwningPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	ABaileyCharacter* Bailey = Cast<ABaileyCharacter>(P);
	if (!Bailey)
	{
		if (AGTA7Vehicle* Car = Cast<AGTA7Vehicle>(P)) Bailey = Car->CurrentDriver;
	}
	AGTA7GameMode* GM = Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode());
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : Font;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : Font;

	// Frosted dark vignette backdrop
	DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 0.70f), 0.f, 0.f, W, H);

	const FLinearColor VicePink(0.95f, 0.34f, 0.62f, 1.f);
	const float CX = W * 0.5f;
	const float CY = H * 0.5f;

	// Top WEAPONS | ITEMS pill header (matches reference Image 3!)
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.92f), CX - 86.f, CY - 235.f, 84.f, 24.f);
	DrawText(TEXT("WEAPONS"), FLinearColor(0.06f, 0.07f, 0.11f, 1.f), CX - 76.f, CY - 230.f, SmallFont, 0.9f);
	DrawRect(FLinearColor(0.12f, 0.14f, 0.20f, 0.72f), CX + 2.f, CY - 235.f, 72.f, 24.f);
	DrawText(TEXT("ITEMS"), FLinearColor(0.88f, 0.90f, 0.96f, 0.9f), CX + 18.f, CY - 230.f, SmallFont, 0.9f);

	struct FWheelSlot { const TCHAR* Name; const TCHAR* Cat; const TCHAR* KeyHint; int32 WeaponIdx; };
	const FWheelSlot Slots[8] = {
		{ TEXT("GLOCK 19"),         TEXT("SIDEARM"),    TEXT("1"), 0 }, // Top
		{ TEXT("MICRO SMG"),        TEXT("SUBMACHINE"), TEXT("2"), 1 }, // Top-Right
		{ TEXT("UNARMED"),          TEXT("MELEE"),      TEXT("5"), -1 }, // Right
		{ TEXT("BODY ARMOR"),       TEXT("GEAR"),       TEXT("6"), -2 }, // Bottom-Right
		{ TEXT("MEDKIT"),           TEXT("HEALTH"),     TEXT("7"), -3 }, // Bottom
		{ TEXT("COMBAT KNIFE"),     TEXT("MELEE"),      TEXT("8"), -4 }, // Bottom-Left
		{ TEXT("TACTICAL SHOTGUN"), TEXT("SHOTGUN"),    TEXT("4"), 3 }, // Left
		{ TEXT("CARBINE RIFLE"),    TEXT("ASSAULT"),    TEXT("3"), 2 }, // Top-Left
	};

	float MouseX = 0.f, MouseY = 0.f;
	bool bClicked = false;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
		int32 VPX = 0, VPY = 0;
		PC->GetViewportSize(VPX, VPY);
		if (VPX > 0 && VPY > 0)
		{
			MouseX *= (W / (float)VPX);
			MouseY *= (H / (float)VPY);
		}
		bClicked = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}

	const float RadiusX = 195.f;
	const float RadiusY = 148.f;
	const float SlotW = 112.f;
	const float SlotH = 66.f;

	for (int32 i = 0; i < 8; ++i)
	{
		const float Angle = FMath::DegreesToRadians(-90.f + i * 45.f);
		const float SX = CX + FMath::Cos(Angle) * RadiusX - SlotW * 0.5f;
		const float SY = CY + FMath::Sin(Angle) * RadiusY - SlotH * 0.5f;
		const bool bHov = (MouseX >= SX && MouseX <= SX + SlotW && MouseY >= SY && MouseY <= SY + SlotH);
		if (bHov) WheelSelectedSlot = i;
		const bool bSel = (WheelSelectedSlot == i);

		// Solid dark frosted-glass card (high opacity for legibility) + crisp white/pink active highlight
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), SX + 3.f, SY + 3.f, SlotW, SlotH);
		DrawRect(bSel ? FLinearColor(0.30f, 0.32f, 0.40f, 0.96f) : FLinearColor(0.07f, 0.08f, 0.12f, 0.92f), SX, SY, SlotW, SlotH);
		const FLinearColor Border = bSel ? FLinearColor::White : FLinearColor(1.f, 1.f, 1.f, 0.22f);
		DrawRect(Border, SX, SY, SlotW, bSel ? 2.f : 1.f);
		DrawRect(Border, SX, SY + SlotH - (bSel ? 2.f : 1.f), SlotW, bSel ? 2.f : 1.f);
		DrawRect(Border, SX, SY, bSel ? 2.f : 1.f, SlotH);
		DrawRect(Border, SX + SlotW - (bSel ? 2.f : 1.f), SY, bSel ? 2.f : 1.f, SlotH);
		if (bSel) DrawRect(VicePink, SX + 18.f, SY + 2.f, SlotW - 36.f, 3.f);

		{
			DrawText(Slots[i].Name, FLinearColor::Black, SX + 9.f, SY + 19.f, SmallFont, 0.85f);
			DrawText(Slots[i].Name, FLinearColor::White, SX + 8.f, SY + 18.f, SmallFont, 0.85f);
			if (Slots[i].KeyHint[0] != 0)
			{
				DrawText(FString::Printf(TEXT("[%s]"), Slots[i].KeyHint), VicePink, SX + 8.f, SY + 42.f, SmallFont, 0.78f);
			}
		}

		// Equip on click or number key
		bool bActivate = (bHov && bClicked);
		if (PC && Slots[i].WeaponIdx == 0 && PC->WasInputKeyJustPressed(EKeys::One)) bActivate = true;
		if (PC && Slots[i].WeaponIdx == 1 && PC->WasInputKeyJustPressed(EKeys::Two)) bActivate = true;
		if (PC && Slots[i].WeaponIdx == 2 && PC->WasInputKeyJustPressed(EKeys::Three)) bActivate = true;
		if (PC && Slots[i].WeaponIdx == 3 && PC->WasInputKeyJustPressed(EKeys::Four)) bActivate = true;
		if (bActivate && Bailey)
		{
			WheelSelectedSlot = i;
			if (Slots[i].WeaponIdx >= 0)
			{
				// Store the ammo of the weapon being put away before switching
				if (Bailey->CurrentWeapon >= 0 && Bailey->CurrentWeapon < 4)
				{
					Bailey->WeaponMag[Bailey->CurrentWeapon] = Bailey->MagAmmo;
					Bailey->WeaponReserve[Bailey->CurrentWeapon] = Bailey->ReserveAmmo;
				}
				Bailey->CurrentWeapon = Slots[i].WeaponIdx;
				Bailey->bWeaponOwned[Slots[i].WeaponIdx] = true;
				Bailey->MagAmmo = Bailey->WeaponMag[Slots[i].WeaponIdx];
				Bailey->ReserveAmmo = Bailey->WeaponReserve[Slots[i].WeaponIdx];
				if (GM) GM->ShowShopNotice(TEXT("EQUIPPED"), Slots[i].Name);
			}
			else if (Slots[i].WeaponIdx == -2 || Slots[i].WeaponIdx == -3)
			{
				Bailey->RestoreVitals();
				if (GM) GM->ShowShopNotice(TEXT("ITEM USED"), TEXT("Health & Armor restored to 100%"));
			}
			bShowWeaponWheel = false;
		}
	}

	// Center readout (exact GTA VI center label!)
	const FWheelSlot& Cur = Slots[FMath::Clamp(WheelSelectedSlot, 0, 7)];
	float NW = 0.f, NH = 0.f, CW = 0.f, CH = 0.f;
	GetTextSize(Cur.Name, NW, NH, BigFont, 1.15f);
	GetTextSize(Cur.Cat, CW, CH, SmallFont, 0.95f);
	DrawText(Cur.Name, FLinearColor::White, CX - NW * 0.5f, CY - 18.f, BigFont, 1.15f);
	DrawText(Cur.Cat, FLinearColor(0.76f, 0.80f, 0.88f, 0.9f), CX - CW * 0.5f, CY + 12.f, SmallFont, 0.95f);
	DrawText(TEXT("Q CLOSE   •   1-4 QUICK EQUIP"), FLinearColor(0.82f, 0.85f, 0.92f, 0.85f), CX - 108.f, CY + 218.f, SmallFont, 0.85f);
}

void AGTA7HUD::DrawGameplayHUD(float W, float H)
{
	AGTA7GameMode* GM = Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode());
	APlayerController* PC = GetOwningPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!GM || !P) return;

	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;

	// ---- Top-Left: sleek GTA VI 3-bar vitals stack (Pink Health, Cyan Armor, Purple Stamina) ----
	{
		ABaileyCharacter* BaileyV = Cast<ABaileyCharacter>(P);
		if (!BaileyV)
		{
			if (AGTA7Vehicle* CarV = Cast<AGTA7Vehicle>(P)) BaileyV = CarV->CurrentDriver;
		}
		const float HP = BaileyV ? FMath::Clamp(BaileyV->Health / 100.f, 0.f, 1.f) : 1.f;
		const float AR = BaileyV ? FMath::Clamp(BaileyV->Armor / 100.f, 0.f, 1.f) : 0.f;
		const float BX = 26.f;
		const float BW = 128.f;
		DrawRect(FLinearColor(0.05f, 0.06f, 0.10f, 0.52f), 18.f, 14.f, 148.f, 48.f);
		// Health (Vice Pink)
		DrawRect(FLinearColor(0.08f, 0.10f, 0.15f, 0.62f), BX, 22.f, BW, 7.f);
		DrawRect(FLinearColor(0.95f, 0.44f, 0.68f, 0.96f), BX, 22.f, BW * HP, 7.f);
		// Armor (Vice Cyan)
		DrawRect(FLinearColor(0.08f, 0.10f, 0.15f, 0.62f), BX, 34.f, BW * 0.82f, 7.f);
		DrawRect(FLinearColor(0.38f, 0.92f, 0.88f, 0.96f), BX, 34.f, BW * 0.82f * FMath::Max(AR, 0.15f), 7.f);
		// Stamina / Focus (Vice Purple)
		DrawRect(FLinearColor(0.08f, 0.10f, 0.15f, 0.62f), BX, 46.f, BW * 0.68f, 7.f);
		DrawRect(FLinearColor(0.60f, 0.50f, 0.98f, 0.96f), BX, 46.f, BW * 0.68f, 7.f);
	}

	// Compact Story Objective below vitals
	if (GM->bStoryMode && !GM->bCampaignComplete)
	{
		const float BX = 26.f;
		const float BY = 66.f;
		DrawRect(FLinearColor(0.95f, 0.34f, 0.62f, 1.f), BX, BY + 2.f, 2.f, 34.f);
		DrawText(GM->GetMissionCode() + TEXT("  \u2022  ") + GM->GetMissionDisplayTitle().ToUpper(), FLinearColor(0.f, 0.f, 0.f, 0.75f), BX + 10.f + 1.5f, BY + 1.5f, MedFont, 0.90f);
		DrawText(GM->GetMissionCode() + TEXT("  \u2022  ") + GM->GetMissionDisplayTitle().ToUpper(), LMUI::White, BX + 10.f, BY, MedFont, 0.90f);
		DrawText(GM->ObjectiveTitle, FLinearColor(0.f, 0.f, 0.f, 0.75f), BX + 10.f + 1.5f, BY + 18.f + 1.5f, SmallFont, 0.90f);
		DrawText(GM->ObjectiveTitle, FLinearColor(0.88f, 0.90f, 0.96f, 0.88f), BX + 10.f, BY + 18.f, SmallFont, 0.90f);
	}

	// Toggle GTA VI Weapon Wheel with Q
	if (PC && PC->WasInputKeyJustPressed(EKeys::Q))
	{
		bShowWeaponWheel = !bShowWeaponWheel;
	}

	// ---- Top-Right: cash, weapon + ammo, wanted stars ----
	{
		FString CashStr = FString::Printf(TEXT("%d"), FMath::Abs(GM->Cash));
		FString Grouped;
		for (int32 i = 0; i < CashStr.Len(); ++i)
		{
			Grouped += CashStr.Mid(i, 1);
			const int32 Remaining = CashStr.Len() - 1 - i;
			if (Remaining > 0 && Remaining % 3 == 0) Grouped += TEXT(",");
		}
		const FString CashText = (GM->Cash < 0 ? TEXT("-$") : TEXT("$")) + Grouped;
		float TW = 0.f, TH = 0.f;
		GetTextSize(CashText, TW, TH, BigFont, 1.45f);
		DrawText(CashText, LMUI::A(FLinearColor::Black, 0.55f), W - 30.f - TW + 1.5f, 19.5f, BigFont, 1.45f);
		DrawText(CashText, FLinearColor(0.f, 0.f, 0.f, 0.75f), W - 30.f - TW + 1.5f, 18.f + 1.5f, BigFont, 1.45f);
		DrawText(CashText, LMUI::CashGreen, W - 30.f - TW, 18.f, BigFont, 1.45f);

		ABaileyCharacter* Bailey = Cast<ABaileyCharacter>(P);
		if (!Bailey)
		{
			if (AGTA7Vehicle* Car = Cast<AGTA7Vehicle>(P)) Bailey = Car->CurrentDriver;
		}
		if (Bailey)
		{
			const FString Wpn = FString::Printf(TEXT("%s     %d / %d"), *Bailey->GetWeaponName().ToUpper(), Bailey->MagAmmo, Bailey->ReserveAmmo);
			float WW = 0.f, WH = 0.f;
			GetTextSize(Wpn, WW, WH, MedFont, 0.95f);
			DrawText(Wpn, LMUI::A(FLinearColor::Black, 0.55f), W - 30.f - WW + 1.f, 55.f, MedFont, 0.95f);
			DrawText(Wpn, FLinearColor(0.f, 0.f, 0.f, 0.75f), W - 31.f - WW + 1.5f, 54.f + 1.5f, MedFont, 0.95f);
			DrawText(Wpn, LMUI::A(LMUI::White, 0.92f), W - 31.f - WW, 54.f, MedFont, 0.95f);
		}

		// 5-star wanted display
		for (int32 i = 0; i < 5; ++i)
		{
			const float SX = W - 38.f - (4 - i) * 22.f;
			const bool bLit = i < GM->WantedStars;
			if (GM->WantedStars > 0) DrawStar(SX, 88.f, 8.f, bLit ? FLinearColor(0.95f, 0.34f, 0.62f, 1.f) : FLinearColor(0.08f, 0.10f, 0.14f, 0.45f));
		}

		if (ABaileyCharacter* OnFoot = Cast<ABaileyCharacter>(P))
		{
			// Aim crosshair
			if (OnFoot->bIsAiming)
			{
				DrawRect(LMUI::White, W * 0.5f - 1.5f, H * 0.5f - 1.5f, 3.f, 3.f);
				DrawLine(W * 0.5f - 12.f, H * 0.5f, W * 0.5f - 5.f, H * 0.5f, LMUI::A(LMUI::White, 0.85f), 1.5f);
				DrawLine(W * 0.5f + 5.f, H * 0.5f, W * 0.5f + 12.f, H * 0.5f, LMUI::A(LMUI::White, 0.85f), 1.5f);
			}
			if (OnFoot->NearbyVehicle)
			{
				const FString Prompt = FString::Printf(TEXT("[F]  Enter %s"), *OnFoot->NearbyVehicle->GetVehicleName());
				float PW = 0.f, PH = 0.f;
				GetTextSize(Prompt, PW, PH, MedFont, 0.9f);
				DrawRect(LMUI::A(LMUI::Obsidian, 0.65f), W - PW - 54.f, H - 58.f, PW + 28.f, 30.f);
				DrawText(Prompt, FLinearColor(0.f, 0.f, 0.f, 0.75f), W - PW - 40.f + 1.5f, H - 51.f + 1.5f, MedFont, 0.9f);
				DrawText(Prompt, LMUI::A(LMUI::White, 0.92f), W - PW - 40.f, H - 51.f, MedFont, 0.9f);
			}
		}
		else if (AGTA7Vehicle* Car = Cast<AGTA7Vehicle>(P))
		{
			const FString Spd = FString::Printf(TEXT("%d"), FMath::RoundToInt(Car->GetSpeedMPH()));
			float SW = 0.f, SH = 0.f;
			GetTextSize(Spd, SW, SH, BigFont, 1.6f);
			DrawText(Spd, FLinearColor(0.f, 0.f, 0.f, 0.75f), W - 78.f - SW + 1.5f, H - 70.f + 1.5f, BigFont, 1.6f);
			DrawText(Spd, LMUI::White, W - 78.f - SW, H - 70.f, BigFont, 1.6f);
			DrawText(TEXT("MPH"), FLinearColor(0.f, 0.f, 0.f, 0.75f), W - 70.f + 1.5f, H - 56.f + 1.5f, MedFont, 0.8f);
			DrawText(TEXT("MPH"), LMUI::Muted, W - 70.f, H - 56.f, MedFont, 0.8f);
			const FString CarLine = Car->GetVehicleName() + TEXT("   \u2022   F / E Exit");
			float CW = 0.f, CH = 0.f;
			GetTextSize(CarLine, CW, CH, SmallFont, 1.0f);
			DrawText(CarLine, FLinearColor(0.f, 0.f, 0.f, 0.75f), W - 30.f - CW + 1.5f, H - 32.f + 1.5f, SmallFont, 1.0f);
			DrawText(CarLine, LMUI::A(LMUI::White, 0.75f), W - 30.f - CW, H - 32.f, SmallFont, 1.0f);
		}
	}

	// ---- MISSION PASSED celebration banner (center) ----
	if (GM->MissionPassedTimer > 0.f)
	{
		const float Fade = FMath::Clamp(GM->MissionPassedTimer / 0.8f, 0.f, 1.f);
		const float CY = H * 0.30f;
		float TW = 0.f, TH = 0.f;
		GetTextSize(GM->MissionPassedTitle, TW, TH, BigFont, 2.2f);
		DrawRect(LMUI::A(LMUI::Obsidian, 0.55f * Fade), (W - TW) * 0.5f - 60.f, CY - 14.f, TW + 120.f, 96.f);
		DrawRect(LMUI::A(LMUI::Gold, Fade), (W - TW) * 0.5f - 60.f, CY - 14.f, TW + 120.f, 2.f);
		DrawText(GM->MissionPassedTitle, FLinearColor(0.f, 0.f, 0.f, 0.75f), (W - TW) * 0.5f + 1.5f, CY + 1.5f, BigFont, 2.2f);
		DrawText(GM->MissionPassedTitle, LMUI::A(LMUI::Gold, Fade), (W - TW) * 0.5f, CY, BigFont, 2.2f);
		float SW = 0.f, SH = 0.f;
		GetTextSize(GM->MissionPassedSub, SW, SH, MedFont, 1.05f);
		DrawText(GM->MissionPassedSub, FLinearColor(0.f, 0.f, 0.f, 0.75f), (W - SW) * 0.5f + 1.5f, CY + 52.f + 1.5f, MedFont, 1.05f);
		DrawText(GM->MissionPassedSub, LMUI::A(LMUI::White, Fade), (W - SW) * 0.5f, CY + 52.f, MedFont, 1.05f);
	}

	// ---- Bottom-center stack: shop notice, interaction prompt, subtitles ----
	float StackBottom = H - 34.f;

	if (!GM->ActiveDialogue.IsEmpty())
	{
		const FString Line = GM->ActiveSpeaker.IsEmpty() ? GM->ActiveDialogue : (GM->ActiveSpeaker + TEXT(":  ") + GM->ActiveDialogue);
		float TW = 0.f, TH = 0.f;
		GetTextSize(Line, TW, TH, MedFont, 1.0f);
		const float MaxW = W - 560.f; // never reaches the radar block on the left
		const float PW = FMath::Min(TW + 36.f, FMath::Max(MaxW, 300.f));
		const float PY = StackBottom - 34.f;
		DrawRect(LMUI::A(FLinearColor::Black, 0.65f), (W - PW) * 0.5f, PY, PW, 34.f);
		DrawText(Line, FLinearColor(0.f, 0.f, 0.f, 0.75f), (W - FMath::Min(TW, PW - 20.f)) * 0.5f + 1.5f, PY + 8.f + 1.5f, MedFont, 1.0f);
		DrawText(Line, LMUI::White, (W - FMath::Min(TW, PW - 20.f)) * 0.5f, PY + 8.f, MedFont, 1.0f);
		StackBottom = PY - 10.f;
	}

	// Shop interaction prompt
	{
		ALittleMexicoCity* City = nullptr;
		{
			TActorIterator<ALittleMexicoCity> It(GetWorld());
			if (It) { City = *It; }
		}
		FString Prompt;
		if (City)
		{
			if (ABaileyCharacter* OnFoot = Cast<ABaileyCharacter>(P))
			{
				const int32 Idx = City->FindNearbyShop(OnFoot->GetActorLocation(), ALittleMexicoCity::ShopRadius);
				if (Idx >= 0) Prompt = City->GetShopPrompt(Idx, false);
			}
			else if (AGTA7Vehicle* Car = Cast<AGTA7Vehicle>(P))
			{
				for (int32 i = 0; i < City->ShopZones.Num(); ++i)
				{
					if (City->ShopZones[i].Type == TEXT("Garage") && FVector::Dist2D(Car->GetActorLocation(), City->ShopZones[i].Location) < ALittleMexicoCity::GarageDriveRadius)
					{
						Prompt = City->GetShopPrompt(i, true);
						break;
					}
				}
			}
		}
		if (!Prompt.IsEmpty())
		{
			float TW = 0.f, TH = 0.f;
			GetTextSize(Prompt, TW, TH, MedFont, 0.95f);
			const float PW = TW + 36.f;
			const float PY = StackBottom - 32.f;
			DrawRect(LMUI::A(LMUI::Obsidian, 0.72f), (W - PW) * 0.5f, PY, PW, 32.f);
			DrawRect(LMUI::Gold, (W - PW) * 0.5f, PY, 2.f, 32.f);
			DrawText(Prompt, FLinearColor(0.f, 0.f, 0.f, 0.75f), (W - TW) * 0.5f + 1.5f, PY + 8.f + 1.5f, MedFont, 0.95f);
			DrawText(Prompt, LMUI::A(LMUI::White, 0.95f), (W - TW) * 0.5f, PY + 8.f, MedFont, 0.95f);
			StackBottom = PY - 8.f;
		}
		if (GM->ShopNoticeTimer > 0.f && !GM->ShopNoticeText.IsEmpty())
		{
			const FString Line = GM->ShopNoticeTitle + TEXT("   \u2022   ") + GM->ShopNoticeText;
			float TW = 0.f, TH = 0.f;
			GetTextSize(Line, TW, TH, MedFont, 0.95f);
			const float PW = TW + 36.f;
			const float PY = StackBottom - 30.f;
			DrawRect(LMUI::A(LMUI::Obsidian, 0.72f), (W - PW) * 0.5f, PY, PW, 30.f);
			DrawText(Line, FLinearColor(0.f, 0.f, 0.f, 0.75f), (W - TW) * 0.5f + 1.5f, PY + 7.f + 1.5f, MedFont, 0.95f);
			DrawText(Line, LMUI::CashGreen, (W - TW) * 0.5f, PY + 7.f, MedFont, 0.95f);
		}
	}

	DrawMinimap(W, H);
	if (bShowWeaponWheel)
	{
		DrawWeaponWheel(W, H);
	}
}

void AGTA7HUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	AGTA7GameMode* GM = GetWorld() ? Cast<AGTA7GameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	if (!GM) return;

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	if (GM->GameStateMode == EGTA7State::TitleScreen)      DrawTitleScreen(W, H);
	else
	{
		bTitleMouseMoved = false;
		bTitleMouseInit = false;
		TitleSelectedIndex = 0;
		if (GM->GameStateMode == EGTA7State::Paused) DrawPauseMenu(W, H);
		else                                         DrawGameplayHUD(W, H);
	}
}
