#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FacilityHUD.generated.h"

// Снимок на один кадр. Интерфейс не меняет ни состояние забега, ни таймеры.
struct FFacilityDisplay
{
    float Health = 0.f;
    float MaxHealth = 0.f;
    float StasisSeconds = 0.f;
    float PhaseSeconds = 0.f;
    float SludgeSeconds = 0.f;
    float HitFlash = 0.f;
    float HealAmount = 0.f;

    int32 Room = 0;
    int32 TotalRooms = 0;
    int32 Tier = 0;
    int32 Destroyed = 0;
    int32 Collected = 0;
    int32 Seed = 0;

    bool bAtExits = false;
    bool bPaused = false;
    bool bWon = false;
    bool bLost = false;
    FString Notice;
};

UCLASS()
class HOMEWORK_API AFacilityHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
