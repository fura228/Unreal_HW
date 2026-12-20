#include "FacilityGameMode.h"
#include "FacilityCharacter.h"
#include "FacilityHUD.h"
#include "InternVitals.h"
#include "StationRoom.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AFacilityGameMode::AFacilityGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    DefaultPawnClass = AFacilityCharacter::StaticClass();
    PlayerControllerClass = AFacilityController::StaticClass();
    HUDClass = AFacilityHUD::StaticClass();
    Balance = ConstructorHelpers::FObjectFinder<UDataTable>(TEXT("/Game/Facility/DT_RunRules")).Object;
    Ping = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Engine/EngineSounds/1kSineTonePing")).Object;
    Laser = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/NetworkPredictionExtras/Audio/SciFiLaserShot_14")).Object;
    Impact = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/NetworkPredictionExtras/Audio/Smash_MetalTowerFall_Spark")).Object;
}

void AFacilityGameMode::StartPlay()
{
    Super::StartPlay();
    NewRun();
}

void AFacilityGameMode::NewRun()
{
    Intern = Cast<AFacilityCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    const FRunRules* Row = Balance ? Balance->FindRow<FRunRules>(TEXT("Standard"), TEXT("NewRun")) : nullptr;
    if (!ensure(Intern && Row)) return;
    UGameplayStatics::SetGamePaused(this, false);
    Rules = *Row;
    Intern->Vitals->Reset(Rules);
    Intern->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    bFinished = bVictory = false;
    Tier = Number = DestroyedCount = Pickups = 0;
    Cooldown = 0.f;
    Seed = FGuid::NewGuid().A & MAX_int32;
    Rooms.Initialize(Seed);
    Mystery.Initialize(Seed ^ 0x134efa);
    const int32 Minimum = FMath::Clamp(Rules.MinRooms, 6, 10);
    Total = Rooms.RandRange(Minimum, FMath::Clamp(Rules.MaxRooms, Minimum, 10));
    EnterRoom(false);
    Notify(TEXT("Стажёр ОЗП   /   Найдите камень и спасите плотину"), 4.f);
}

void AFacilityGameMode::EnterRoom(bool bHealing)
{
    if (Room) Room->Destroy();
    ++Number;
    Tier += bHealing ? 1 : 0;
    const FRunLayout Plan = FRunLayout::Generate(Rooms.GetUnsignedInt(), Tier, bHealing, Rules);
    Length = Plan.Length;
    Room = GetWorld()->SpawnActor<AStationRoom>();
    Room->Build(Plan, Rules, Number, Number == Total);
    Intern->PlaceAtStart(Rules);
    Intern->SetSlowed(Intern->Vitals->Sludge > 0.f);
    Notify(bHealing ? TEXT("Риск повышен   /   У выхода есть аптечка") : TEXT("Уровень риска сохранён"));
    PlayCue(Ping, .52f);
    UE_LOG(LogTemp, Display, TEXT("Sluice: seed=%d room=%d/%d tier=%d healing=%d length=%.0f"),
        Seed, Number, Total, Tier, int32(bHealing), Length);
}

void AFacilityGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Room || bFinished) return;
    Cooldown -= DeltaSeconds;
    NoticeSeconds -= DeltaSeconds;
    UInternVitals& V = *Intern->Vitals;
    V.Advance(DeltaSeconds);
    const float Rate = (Rules.SweepRate + Tier * Rules.SweepRatePerTier) *
        (V.Stasis > 0 ? Rules.StasisMultiplier : 1.f);
    for (AStationItem* Item : Room->Items)
    {
        Item->Advance(DeltaSeconds, Rate);
    }
    CheckContacts();
    if (bFinished) return;
    Intern->SetSlowed(V.Sludge > 0.f);

    // Обновление комнаты откладываем до завершения обхода объектов старой.
    const FVector P = Intern->GetActorLocation();
    if (Number < Total && P.X > Length - Rules.ExitRadius &&
        FMath::Abs(FMath::Abs(P.Y) - Rules.ExitOffset) < Rules.ExitRadius)
    {
        EnterRoom(P.Y > 0);
    }
}

void AFacilityGameMode::CheckContacts()
{
    UInternVitals& V = *Intern->Vitals;
    for (int32 I = Room->Items.Num() - 1; I >= 0; --I)
    {
        AStationItem* Item = Room->Items[I];
        if (!Item->IsTouching(Intern)) continue;
        const EFacilityItem Kind = Item->Placement.Kind;
        if (Item->IsTrap())
        {
            if (V.Hurt(Kind))
            {
                PlayCue(Impact, .75f);
                Notify(Kind == EFacilityItem::Plate ? TEXT("Урон от плиты") : TEXT("Удар ротора"), .9f);
                if (V.Health <= 0.f)
                {
                    Finish(false);
                    return;
                }
            }
        }
        else if (Kind == EFacilityItem::Stone)
        {
            Finish(true);
            return;
        }
        else
        {
            Notify(V.Absorb(Kind, Mystery));
            ++Pickups;
            PlayCue(Ping, Kind == EFacilityItem::Sludge ? .31f : .91f);
            Room->Items.RemoveAtSwap(I);
            Item->Destroy();
        }
    }
}

void AFacilityGameMode::Shoot()
{
    if (bFinished || !Room || Cooldown > 0 || UGameplayStatics::IsGamePaused(this)) return;
    Cooldown = Rules.ShotCooldown;
    const FVector Origin = Intern->GetActorLocation();
    const FVector Facing = Intern->GetControlRotation().Vector().GetSafeNormal2D();
    const float Threshold = FMath::Cos(FMath::DegreesToRadians(Rules.AimHalfAngle));
    float Range = Rules.ShotRange;
    AStationItem* Target = nullptr;
    // Импульс наводится на ближайшую угрозу в секторе камеры. Броня тоже перехватывает выстрел.
    for (AStationItem* Item : Room->Items)
    {
        if (!Item->IsTrap()) continue;
        const FVector Offset = Item->GetActorLocation() - Origin;
        const float Distance = Offset.Size2D();
        if (Distance < Range && (Distance < 1.f || (Offset.GetSafeNormal2D() | Facing) >= Threshold))
        {
            Target = Item;
            Range = Distance;
        }
    }
    const FVector Hand = Intern->GetMesh()->GetSocketLocation(TEXT("hand_r"));
    Room->TracePulse(Hand, Target ? Target->GetActorLocation() : Origin + Facing * Range);
    PlayCue(Laser, 1.f, .19f);
    if (!Target) return;
    if (Target->Placement.bArmored)
    {
        Notify(TEXT("Стальная броня   /   Обойдите ловушку"), 1.3f);
    }
    else if (Target->Hit(Rules.ShotPower))
    {
        Room->Items.RemoveSingleSwap(Target);
        Target->Destroy();
        ++DestroyedCount;
        Notify(TEXT("Ловушка уничтожена"), 1.f);
        PlayCue(Impact, 1.2f, .18f);
    }
    else
    {
        Notify(TEXT("Корпус повреждён"), .9f);
    }
}

void AFacilityGameMode::Finish(bool bSuccess)
{
    bFinished = true;
    bVictory = bSuccess;
    Intern->GetCharacterMovement()->DisableMovement();
    if (!bSuccess) Intern->ShowDefeat();
    PlayCue(Ping, bSuccess ? 1.26f : .20f);
}

void AFacilityGameMode::TogglePause()
{
    if (!bFinished) UGameplayStatics::SetGamePaused(this, !UGameplayStatics::IsGamePaused(this));
}

void AFacilityGameMode::Notify(const FString& Text, float Seconds)
{
    Notice = Text;
    NoticeSeconds = Seconds;
}

void AFacilityGameMode::PlayCue(USoundBase* Cue, float Pitch, float Volume)
{
    if (Cue) UGameplayStatics::PlaySound2D(this, Cue, Volume, Pitch);
}

FFacilityDisplay AFacilityGameMode::GetDisplay() const
{
    FFacilityDisplay D;
    if (!Intern) return D;
    const UInternVitals& V = *Intern->Vitals;
    D.Health = V.Health;
    D.MaxHealth = Rules.MaxHealth;
    D.HealAmount = Rules.HealAmount;
    D.PhaseSeconds = V.Phase;
    D.StasisSeconds = V.Stasis;
    D.SludgeSeconds = V.Sludge;
    D.HitFlash = FMath::Clamp(1.f - (Rules.HitImmunity - V.Immunity) * 3.f, 0.f, 1.f);
    D.Room = Number;
    D.TotalRooms = Total;
    D.Tier = Tier;
    D.Destroyed = DestroyedCount;
    D.Collected = Pickups;
    D.Seed = Seed;
    D.bAtExits = Intern->GetActorLocation().X > Length - Rules.ExitHintDistance;
    D.bPaused = UGameplayStatics::IsGamePaused(this);
    D.bWon = bVictory;
    D.bLost = bFinished && !bVictory;
    if (NoticeSeconds > 0.f) D.Notice = Notice;
    return D;
}
