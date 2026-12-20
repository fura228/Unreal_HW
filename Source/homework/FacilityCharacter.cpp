#include "FacilityCharacter.h"
#include "FacilityGameMode.h"
#include "InternVitals.h"
#include "RunRules.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AFacilityCharacter::AFacilityCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    Vitals = CreateDefaultSubobject<UInternVitals>(TEXT("Vitals"));
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;

    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    Boom->SetupAttachment(GetRootComponent());
    Boom->bUsePawnControlRotation = true;
    UCameraComponent* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;

    // Берём только стандартные ресурсы Manny. За движение отвечает CharacterMovement.
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Manny(
        TEXT("/MoverExamples/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    GetMesh()->SetSkeletalMesh(Manny.Object);
    GetMesh()->SetRelativeLocationAndRotation(
        FVector(0, 0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()), FRotator(0, -90, 0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    const auto FindClip = [](const TCHAR* Name) -> UAnimSequence*
    {
        const FString Path = FString::Printf(
            TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/%s.%s"), Name, Name);
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*Path);
        return Clip.Object;
    };
    IdleClip = FindClip(TEXT("MM_Idle"));
    RunClip = FindClip(TEXT("MM_Run_Fwd"));
    JumpClip = FindClip(TEXT("MM_Jump"));
    FallClip = FindClip(TEXT("MM_Fall_Loop"));
    LandingSound = ConstructorHelpers::FObjectFinder<USoundBase>(
        TEXT("/NetworkPredictionExtras/Audio/Footstep_Metal_Catwalk_Land01")).Object;
    DefeatClip = FindClip(TEXT("MM_Death_Front_03_ExtractedRM"));
}

void AFacilityCharacter::PlaceAtStart(const FRunRules& Rules)
{
    bDefeated = false;
    StopJumping();
    ConsumeMovementInputVector();

    UCharacterMovementComponent* Move = GetCharacterMovement();
    Move->StopMovementImmediately();
    Move->SetMovementMode(MOVE_Walking);
    RunSpeed = Rules.RunSpeed;
    SlowSpeed = RunSpeed * Rules.SludgeMultiplier;
    SetSlowed(false);
    Move->JumpZVelocity = Rules.JumpVelocity;
    Move->GravityScale = Rules.GravityScale;
    Move->MaxAcceleration = Rules.Acceleration;
    Move->BrakingDecelerationWalking = Rules.Braking;
    Move->AirControl = Rules.AirControl;
    Move->RotationRate = FRotator(0, Rules.TurnRate, 0);

    const FVector Start(Rules.StartX, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f);
    SetActorLocationAndRotation(Start, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);

    // При захвате мыши ОС может передать смещение курсора из координат рабочего стола.
    LookEnabledAt = GFrameCounter + 4;
    Sensitivity = Rules.MouseSensitivity;
    Boom->TargetArmLength = Rules.CameraDistance;
    Boom->TargetOffset.Z = Rules.CameraHeight;
    if (APlayerController* PC = GetController<APlayerController>())
    {
        if (PC->PlayerCameraManager)
        {
            PC->PlayerCameraManager->ViewPitchMin = -70.f;
            PC->PlayerCameraManager->ViewPitchMax = 15.f;
        }
        PC->SetControlRotation(FRotator(Rules.CameraPitch, 0, 0));
    }
    PlayClip(IdleClip, true);
}

void AFacilityCharacter::SetSlowed(bool bSlow)
{
    GetCharacterMovement()->MaxWalkSpeed = bSlow ? SlowSpeed : RunSpeed;
}

void AFacilityCharacter::ShowDefeat()
{
    bDefeated = true;
    StopJumping();
    GetCharacterMovement()->DisableMovement();
    PlayClip(DefeatClip, false);
}

void AFacilityCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("Forward"), this, &AFacilityCharacter::MoveForward);
    Input->BindAxis(TEXT("Strafe"), this, &AFacilityCharacter::Strafe);
    Input->BindAxis(TEXT("Turn"), this, &AFacilityCharacter::Turn);
    Input->BindAxis(TEXT("Look"), this, &AFacilityCharacter::Look);
    Input->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    Input->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
}

// Наклон камеры не влияет на направление и скорость бега по полу.
void AFacilityCharacter::MoveForward(float Value)
{
    AddMovementInput(FRotator(0, GetControlRotation().Yaw, 0).Vector(), Value);
}

void AFacilityCharacter::Strafe(float Value)
{
    AddMovementInput(FRotator(0, GetControlRotation().Yaw + 90, 0).Vector(), Value);
}

void AFacilityCharacter::Turn(float Value)
{
    if (GFrameCounter >= LookEnabledAt) AddControllerYawInput(Value * Sensitivity);
}

void AFacilityCharacter::Look(float Value)
{
    if (GFrameCounter >= LookEnabledAt) AddControllerPitchInput(Value * Sensitivity);
}

void AFacilityCharacter::PlayClip(UAnimSequence* Clip, bool bLoop)
{
    if (Clip && Clip != CurrentClip)
    {
        CurrentClip = Clip;
        GetMesh()->PlayAnimation(Clip, bLoop);
        GetMesh()->SetPlayRate(1.f);
    }
}

void AFacilityCharacter::Landed(const FHitResult& Hit)
{
    Super::Landed(Hit);
    if (LandingSound) UGameplayStatics::PlaySound2D(this, LandingSound, .35f);
}

void AFacilityCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bDefeated)
    {
        return;
    }

    const FVector VelocityNow = GetVelocity();
    if (GetCharacterMovement()->IsFalling())
    {
        const bool bRising = VelocityNow.Z > 0;
        PlayClip(bRising ? JumpClip : FallClip, !bRising);
    }
    else if (VelocityNow.SizeSquared2D() > 1.)
    {
        PlayClip(RunClip, true);
        const float Speed = VelocityNow.Size2D();
        GetMesh()->SetPlayRate(FMath::Clamp(Speed / FMath::Max(RunSpeed, 1.f), 0.45f, 1.3f));
    }
    else
    {
        PlayClip(IdleClip, true);
    }
}

void AFacilityController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction(TEXT("Pulse"), IE_Pressed, this, &AFacilityController::Pulse);
    InputComponent->BindAction(TEXT("PauseRun"), IE_Pressed, this, &AFacilityController::PauseRun).bExecuteWhenPaused = true;
    InputComponent->BindAction(TEXT("Restart"), IE_Pressed, this, &AFacilityController::RestartRun).bExecuteWhenPaused = true;
}

void AFacilityController::Pulse()
{
    if (AFacilityGameMode* Mode = GetWorld()->GetAuthGameMode<AFacilityGameMode>())
    {
        Mode->Shoot();
    }
}

void AFacilityController::PauseRun()
{
    if (AFacilityGameMode* Mode = GetWorld()->GetAuthGameMode<AFacilityGameMode>())
    {
        Mode->TogglePause();
    }
}

void AFacilityController::RestartRun()
{
    if (AFacilityGameMode* Mode = GetWorld()->GetAuthGameMode<AFacilityGameMode>())
    {
        Mode->NewRun();
    }
}
