#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RunRules.h"
#include "FacilityGameMode.generated.h"

class AFacilityCharacter;
class AStationRoom;
class USoundBase;
struct FFacilityDisplay;

UCLASS()
class AFacilityGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFacilityGameMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void TogglePause();
    void NewRun();
    void Shoot();
    FFacilityDisplay GetDisplay() const;
    float GetRoomLength() const { return Length; }

private:
    void EnterRoom(bool bHealing);
    void Finish(bool bSuccess);
    void Notify(const FString& Text, float Seconds = 1.8f);
    void CheckContacts();
    void PlayCue(USoundBase* Cue, float Pitch = 1.f, float Volume = .3f);

    UPROPERTY()
    TObjectPtr<UDataTable> Balance;
    UPROPERTY()
    TObjectPtr<AFacilityCharacter> Intern;
    UPROPERTY()
    TObjectPtr<AStationRoom> Room;

    UPROPERTY()
    TObjectPtr<USoundBase> Ping;
    UPROPERTY()
    TObjectPtr<USoundBase> Laser;
    UPROPERTY()
    TObjectPtr<USoundBase> Impact;

    FRunRules Rules;
    FRandomStream Rooms;
    FRandomStream Mystery;
    int32 Seed = 0;
    int32 Total = 0;
    int32 Number = 0;
    int32 Tier = 0;
    int32 DestroyedCount = 0;
    int32 Pickups = 0;
    float Length = 0;
    float Cooldown = 0;
    float NoticeSeconds = 0;
    FString Notice;
    bool bFinished = false;
    bool bVictory = false;
};
