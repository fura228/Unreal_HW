#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RunRules.h"
#include "InternVitals.generated.h"

// Состояние стажёра переживает переходы между шлюзами. У каждого эффекта свой таймер.
UCLASS()
class UInternVitals : public UActorComponent
{
    GENERATED_BODY()

public:
    void Reset(const FRunRules& Settings);
    void Advance(float Delta);
    bool Hurt(EFacilityItem Trap);
    FString Absorb(EFacilityItem Item, FRandomStream& Random);

    float Health = 0;
    float Stasis = 0;
    float Phase = 0;
    float Sludge = 0;
    float Immunity = 0;

private:
    FRunRules Rules;
};
