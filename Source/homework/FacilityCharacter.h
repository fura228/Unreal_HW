#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "FacilityCharacter.generated.h"

class UAnimSequence;
class USpringArmComponent;
struct FRunRules;

UCLASS()
class AFacilityCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AFacilityCharacter();

    void PlaceAtStart(const FRunRules& Rules);
    void SetSlowed(bool bSlow);
    void ShowDefeat();

    UPROPERTY(VisibleAnywhere, Category="Player")
    TObjectPtr<class UInternVitals> Vitals;

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Landed(const FHitResult& Hit) override;

private:
    void MoveForward(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void Look(float Value);
    void PlayClip(UAnimSequence* Clip, bool bLoop);

    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<USpringArmComponent> Boom;

    UPROPERTY() TObjectPtr<UAnimSequence> IdleClip;
    UPROPERTY() TObjectPtr<UAnimSequence> RunClip;
    UPROPERTY() TObjectPtr<UAnimSequence> JumpClip;
    UPROPERTY() TObjectPtr<UAnimSequence> FallClip;
    UPROPERTY() TObjectPtr<class USoundBase> LandingSound;
    UPROPERTY() TObjectPtr<UAnimSequence> DefeatClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> CurrentClip;

    float RunSpeed = 0.f;
    float SlowSpeed = 0.f;
    uint64 LookEnabledAt = 0;
    float Sensitivity = 1.f;
    bool bDefeated = false;
};

// Команды сеанса работают независимо от состояния и анимации персонажа.
UCLASS()
class AFacilityController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void SetupInputComponent() override;

private:
    void Pulse();
    void PauseRun();
    void RestartRun();
};
