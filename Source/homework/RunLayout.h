#pragma once

#include "CoreMinimal.h"
#include "RunRules.h"

struct FPlacement
{
    EFacilityItem Kind;
    FVector Location;       // Центр траектории на уровне пола
    float Travel = 0.f;     // Амплитуда по Y в сантиметрах
    float Phase = 0.f;      // Начальная фаза в радианах
    bool bArmored = false;
};

// План комнаты не зависит от мира и акторов. По одному seed его можно повторить в тесте.
struct FRunLayout
{
    float Length = 0.f;
    float HalfWidth = 0.f;
    TArray<FPlacement> Placements;
    TArray<int32> SafeLanes; // Номер свободной полосы в каждом ряду, начиная с нуля

    static FRunLayout Generate(int32 Seed, int32 Tier, bool bHealing, const FRunRules& Rules);
};
