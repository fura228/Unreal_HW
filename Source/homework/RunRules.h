#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "RunRules.generated.h"

UENUM(BlueprintType)
enum class EFacilityItem : uint8
{
    Plate, Sweeper, Stasis, Phase, Sludge, Mystery, Heal, Stone
};

// Строка DT_RunRules. Все расстояния в см, интервалы в секундах, SweepRate в рад/с.
USTRUCT(BlueprintType)
struct FRunRules : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Session")
    int32 MinRooms = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Session")
    int32 MaxRooms = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Session")
    float MaxHealth = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Session")
    float HealAmount = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Session")
    float HitImmunity = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float RunSpeed = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float JumpVelocity = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float GravityScale = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float Acceleration = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float Braking = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float AirControl = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float TurnRate = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float CameraDistance = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float CameraHeight = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float CameraPitch = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
    float MouseSensitivity = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    int32 MinRows = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    int32 MaxRows = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    int32 MinLanes = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    int32 MaxLanes = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float FirstRowX = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float LaneSpacing = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float RowSpacing = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float EndMargin = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float StartX = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float ExitOffset = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float ExitRadius = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float ExitHintDistance = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout")
    float StoneOffset = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 BasePlates = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 ExtraPlatesPerTier = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 BaseSweepers = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 TiersPerSweeper = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 BaseBuffs = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 BaseSludge = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 TiersPerSludge = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    int32 BaseMystery = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Population")
    float ArmorChance = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float PlateDamage = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float SweeperDamage = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float SweepRate = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float SweepRatePerTier = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float PlateHalfWidth = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float PlateHalfDepth = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float PlateHeight = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float SweeperRadius = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traps")
    float SweeperHeight = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float PickupRadius = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float PickupHeight = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float StasisDuration = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float PhaseDuration = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float SludgeDuration = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float StasisMultiplier = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float SludgeMultiplier = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Items")
    float MysteryBuffChance = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    float ShotCooldown = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    float ShotRange = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    float AimHalfAngle = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    int32 ShotPower = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    int32 PlateDurability = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    int32 SweeperDurability = 0;
};
