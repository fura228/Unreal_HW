#include "FacilityGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FacilityCharacter.h"
#include "FacilityHUD.h"
#include "InternVitals.h"
#include "StationRoom.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFacilityGameplayTest, "Homework.Gameplay",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

// Запускать в -game. Переносим капсулу к объекту, сам контакт обрабатывает обычный игровой Tick.
class FPlayFacility final : public IAutomationLatentCommand
{
    enum class EStep
    {
        Prepare, Start, Paused, Resumed, Jump, Land, Plate, Sweeper, Phase, Protected, Expired,
        Stasis, Sludge, Running, Mystery,
        Defeat, Armor, Breakable, SeekPlate, Injury, HardRoom, Heal, RegularRoom, Victory, Restart
    };
    using E = EFacilityItem;

    FAutomationTestBase& Test;
    FRunRules Rules;
    EStep Step = EStep::Prepare;
    uint64 NextFrame = 0;
    double NextShot = 0;
    double TimedFrom = 0;
    double StartedRunning = 0;
    double Distance = 0;
    double PreviousY = 0;
    float Direction = 1.f;
    float InitialPhase = 0;
    bool bSlow = false;
    bool bRotorChecked = false;
    int32 Shots = 0;
    int32 ExpectedRoom = 0;
    float Health = 0;

public:
    explicit FPlayFacility(FAutomationTestBase& InTest) : Test(InTest) {}

    virtual bool Update() override
    {
        if (Test.HasAnyErrors()) return true;
        if (GetCurrentRunTime() > 45.)
        {
            Test.AddError(FString::Printf(TEXT("Gameplay timeout at step %d"), int32(Step)));
            return true;
        }
        if (GFrameCounter < NextFrame) return false;
        NextFrame = GFrameCounter + 3;

        UWorld* World = nullptr;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::Game && Context.World())
            {
                World = Context.World();
                break;
            }
        }
        if (!World || !World->HasBegunPlay()) return false;
        auto* Mode = World->GetAuthGameMode<AFacilityGameMode>();
        auto* Player = Cast<AFacilityCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
        AStationRoom* Room = nullptr;
        for (TActorIterator<AStationRoom> It(World); It; ++It)
        {
            if (!It->Items.IsEmpty()) { Room = *It; break; }
        }
        if (!Mode || !Room || !Player || !Player->GetController()) return false;

        const double Now = World->GetTimeSeconds();
        const FFacilityDisplay D = Mode->GetDisplay();
        auto* Movement = Player->GetCharacterMovement();
        UInternVitals& V = *Player->Vitals;
        auto Find = [Room](E Kind) -> AStationItem*
        {
            for (AStationItem* Item : Room->Items)
                if (Item->Placement.Kind == Kind) return Item;
            return nullptr;
        };
        auto Move = [Player](FVector Point)
        {
            Point.Z = 98.;
            Player->SetActorLocation(Point, false, nullptr, ETeleportType::TeleportPhysics);
        };
        auto Touch = [&](E Kind, EStep Next)
        {
            AStationItem* Item = Find(Kind);
            if (!Test.TestNotNull(FString::Printf(TEXT("Item %d in room %d"), int32(Kind), D.Room), Item))
                return true;
            if (Kind == E::Phase || Kind == E::Stasis || Kind == E::Sludge) TimedFrom = Now;
            Move(Item->GetActorLocation());
            Step = Next;
            return false;
        };
        auto Gate = [&](bool bHard)
        {
            Move(FVector(Mode->GetRoomLength() - 80.f, bHard ? Rules.ExitOffset : -Rules.ExitOffset, 98));
            ExpectedRoom = D.Room + 1;
            Step = bHard ? EStep::HardRoom : EStep::RegularRoom;
            return false;
        };

        auto CheckTimer = [&](const TCHAR* Effect, float Duration, double Travel)
        {
            const double Elapsed = Now - TimedFrom;
            Test.AddInfo(FString::Printf(TEXT("%s: %.3f game seconds, %.0f cm travelled"), Effect, Elapsed, Travel));
            // Между установкой капсулы и чтением результата проходит несколько тиков.
            Test.TestTrue(Effect, Elapsed >= Duration - .01 && Elapsed <= Duration + .25);
        };

        switch (Step)
        {
        case EStep::Prepare:
        {
            const auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Facility/DT_RunRules.DT_RunRules"));
            const auto* Row = Table ? Table->FindRow<FRunRules>(TEXT("Standard"), TEXT("GameplayTest")) : nullptr;
            if (!Test.TestNotNull(TEXT("DT_RunRules.Standard"), Row)) return true;
            Rules = *Row;
            Mode->NewRun();
            Step = EStep::Start;
            return false;
        }
        case EStep::Start:
            Test.TestTrue(TEXT("Run length"), D.TotalRooms >= 6 && D.TotalRooms <= 10);
            Test.TestTrue(TEXT("Start"), D.Room == 1 && D.Tier == 0 && !Find(E::Heal));
            TimedFrom = Now;
            Mode->TogglePause();
            Step = EStep::Paused;
            return false;
        case EStep::Paused:
            Test.TestTrue(TEXT("Pause freezes game time"), D.bPaused && Now == TimedFrom);
            Mode->TogglePause();
            Step = EStep::Resumed;
            return false;
        case EStep::Resumed:
            Test.TestTrue(TEXT("Resume"), !D.bPaused && Now > TimedFrom);
            Player->Jump();
            Step = EStep::Jump;
            return false;
        case EStep::Jump:
            Test.TestTrue(TEXT("Jump"), Movement->IsFalling() && Player->GetVelocity().Z > 0);
            Player->StopJumping();
            Step = EStep::Land;
            return false;
        case EStep::Land:
            if (!Movement->IsMovingOnGround()) return false;
            return Touch(E::Plate, EStep::Plate);
        case EStep::Plate:
            Test.TestEqual(TEXT("Plate damage"), D.Health, Rules.MaxHealth - Rules.PlateDamage);
            Health = D.Health;
            V.Advance(Rules.HitImmunity);
            return Touch(E::Sweeper, EStep::Sweeper);
        case EStep::Sweeper:
            Test.TestEqual(TEXT("Sweeper damage"), D.Health, Health - Rules.SweeperDamage);
            Health = D.Health;
            V.Advance(Rules.HitImmunity);
            return Touch(E::Phase, EStep::Phase);
        case EStep::Phase:
            Test.TestTrue(TEXT("Phase pickup"), D.PhaseSeconds > 0 && D.Collected == 1);
            return Touch(E::Plate, EStep::Protected);
        case EStep::Protected:
            Test.TestEqual(TEXT("Phase protects"), D.Health, Health);
            Step = EStep::Expired;
            return false;
        case EStep::Expired:
            if (D.PhaseSeconds > 0) return false;
            CheckTimer(TEXT("Phase standing on a plate"), Rules.PhaseDuration, 0);
            Test.TestEqual(TEXT("Phase expired on plate"), D.Health, Health - Rules.PlateDamage);
            return Touch(E::Stasis, EStep::Stasis);
        case EStep::Stasis:
        case EStep::Sludge:
            bSlow = Step == EStep::Sludge;
            Test.TestTrue(TEXT("Pickup active"), (bSlow ? D.SludgeSeconds : D.StasisSeconds) > 0);
            Test.TestEqual(TEXT("Run speed"), Movement->MaxWalkSpeed, Rules.RunSpeed * (bSlow ? Rules.SludgeMultiplier : 1.f));
            InitialPhase = Find(E::Sweeper)->Placement.Phase;
            StartedRunning = Now;
            Distance = 0;
            PreviousY = -500;
            Direction = 1.f;
            Move({Rules.StartX, PreviousY, 98});
            Step = EStep::Running;
            return false;
        case EStep::Running:
        {
            // Челночный бег в зоне старта: движение идёт через CharacterMovement на каждом кадре.
            const double Y = Player->GetActorLocation().Y;
            Distance += FMath::Abs(Y - PreviousY);
            PreviousY = Y;
            if ((bSlow ? D.SludgeSeconds : D.StasisSeconds) > 0)
            {
                if (!bSlow && !bRotorChecked && Now - StartedRunning > .25)
                {
                    const float Expected = InitialPhase + float(Now - StartedRunning) * Rules.SweepRate * Rules.StasisMultiplier;
                    const float Actual = Find(E::Sweeper)->Placement.Phase;
                    Test.TestTrue(TEXT("Slower rotor"), FMath::Abs(FMath::FindDeltaAngleRadians(Expected, Actual)) < .001f);
                    bRotorChecked = true;
                }
                if (Y * Direction >= 500) Direction *= -1.f;
                Player->AddMovementInput(FVector::RightVector, Direction);
                NextFrame = GFrameCounter + 1;
                return false;
            }
            const float Duration = bSlow ? Rules.SludgeDuration : Rules.StasisDuration;
            CheckTimer(bSlow ? TEXT("Sludge") : TEXT("Stasis"), Duration, Distance);
            const float MaxDistance = Duration * Rules.RunSpeed * (bSlow ? Rules.SludgeMultiplier : 1.f);
            Test.TestTrue(TEXT("Travel with acceleration and turns"), Distance > MaxDistance * .6 && Distance <= MaxDistance * 1.05);
            Test.TestTrue(TEXT("Rotor speed measured"), bRotorChecked);
            Movement->StopMovementImmediately();
            if (!bSlow) return Touch(E::Sludge, EStep::Sludge);
            Test.TestEqual(TEXT("Speed restored"), Movement->MaxWalkSpeed, Rules.RunSpeed);
            return Touch(E::Mystery, EStep::Mystery);
        }
        case EStep::Mystery:
            Test.TestEqual(TEXT("Pickups consumed once"), D.Collected, 4);
            Test.TestTrue(TEXT("Single random effect"),
                int32(V.Phase > 0) + int32(V.Stasis > 0) + int32(V.Sludge > 0) == 1);
            V.Advance(Rules.PhaseDuration + Rules.StasisDuration + Rules.SludgeDuration + Rules.HitImmunity);
            Health = D.Health;
            return Touch(E::Plate, EStep::Defeat);
        case EStep::Defeat:
            Test.TestTrue(TEXT("Repeated damage"), D.Health < Health);
            Health = D.Health;
            if (!D.bLost)
            {
                V.Advance(Rules.HitImmunity);
                return false;
            }
            Test.TestTrue(TEXT("Defeat"), !D.bWon && D.Health == 0);
            Mode->NewRun();
            Step = EStep::Armor;
            return false;
        case EStep::Armor:
        case EStep::Breakable:
        {
            Test.TestTrue(TEXT("Restart after defeat"), !D.bLost && D.Health == Rules.MaxHealth && D.Collected == 0);
            if (Now < NextShot) return false;
            const bool bArmored = Step == EStep::Armor;
            AStationItem* Target = nullptr;
            for (AStationItem* Item : Room->Items)
            {
                if (Item->IsTrap() && Item->Placement.bArmored == bArmored) { Target = Item; break; }
            }
            if (!Test.TestNotNull(TEXT("Gun target"), Target)) return true;
            const int32 HP = Target->Placement.Kind == E::Plate ? Rules.PlateDurability : Rules.SweeperDurability;
            // Стреляем вдоль X перед выбранной ловушкой, не касаясь её.
            Move(Target->GetActorLocation() - FVector(150, 0, 0));
            Player->GetController()->SetControlRotation(FRotator::ZeroRotator);
            Mode->Shoot();
            NextShot = Now + Rules.ShotCooldown + .05;
            if (!bArmored) ++Shots;
            const bool bDestroyed = Shots * Rules.ShotPower >= HP;
            Test.TestEqual(TEXT("Shot result"), Mode->GetDisplay().Destroyed, int32(bDestroyed));
            Test.TestTrue(TEXT("Target in room"), Room->Items.Contains(Target) != bDestroyed);
            if (bArmored)
            {
                Test.TestTrue(TEXT("Armor intercepts shot"), Mode->GetDisplay().Notice.Contains(TEXT("брон")));
                Step = EStep::Breakable;
            }
            if (bDestroyed) Step = EStep::SeekPlate;
            return false;
        }
        case EStep::SeekPlate:
            return Touch(E::Plate, EStep::Injury);
        case EStep::Injury:
            Test.TestTrue(TEXT("Missing health before hard gate"), D.Health < Rules.MaxHealth);
            Health = D.Health;
            return Gate(true);
        case EStep::HardRoom:
            Test.TestTrue(TEXT("Higher risk"), D.Room == ExpectedRoom && D.Tier == 1);
            Test.TestEqual(TEXT("Persistent health"), D.Health, Health);
            return Touch(E::Heal, EStep::Heal);
        case EStep::Heal:
            Test.TestEqual(TEXT("Heal capped"), D.Health, FMath::Min(Rules.MaxHealth, Health + Rules.HealAmount));
            Test.TestTrue(TEXT("Heal removed"), !Find(E::Heal));
            return Gate(false);
        case EStep::RegularRoom:
            Test.TestTrue(TEXT("Same risk, no heal"), D.Room == ExpectedRoom && D.Tier == 1 && !Find(E::Heal));
            if (D.Room == D.TotalRooms) return Touch(E::Stone, EStep::Victory);
            Test.TestTrue(TEXT("No early stone"), !Find(E::Stone));
            return Gate(false);
        case EStep::Victory:
            Test.TestTrue(TEXT("Stone wins"), D.bWon && !D.bLost);
            Mode->NewRun();
            Step = EStep::Restart;
            return false;
        case EStep::Restart:
            Test.TestTrue(TEXT("Fresh run after win"), !D.bWon && !D.bLost && D.Room == 1 && D.Tier == 0 &&
                D.Health == Rules.MaxHealth && D.Collected == 0 && D.Destroyed == 0);
            return true;
        }
        return false;
    }
};

bool FFacilityGameplayTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FPlayFacility(*this));
    return true;
}
#endif
