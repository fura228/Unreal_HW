#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RunLayout.h"
#include "StationRoom.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class AStationItem;

// Один актор окружения на комнату. Копии одинаковых деталей сгруппированы в ISM.
UCLASS()
class AStationRoom : public AActor
{
    GENERATED_BODY()
public:
    AStationRoom();
    void Build(const FRunLayout& Layout, const FRunRules& Rules, int32 Number, bool bLast);
    void TracePulse(FVector From, FVector To);

    virtual void PostRegisterAllComponents() override;

    UPROPERTY()
    TArray<TObjectPtr<AStationItem>> Items;

    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend struct FStationArt;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Shapes;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Surface;

    UPROPERTY(Transient, DuplicateTransient)
    TMap<int32,TObjectPtr<UMaterialInstanceDynamic>> Paint;

    void BuildShell(const FRunLayout& Layout, const FRunRules& Rules, int32 Number, bool bLast);
    void AddBarrier(FVector Center, FVector HalfSize);
};

// Коллизия отделена от оформления. Подвижные и обычные ловушки, аптечки и эффекты
// настраиваются данными размещения без наследников для каждого цвета или уровня.
UCLASS()
class AStationItem : public AActor
{
    GENERATED_BODY()
public:
    AStationItem();
    void Setup(AStationRoom& Room, const FPlacement& Spec, const FRunRules& R);
    void Advance(float Delta, float Rate);
    bool IsTrap() const;
    bool IsTouching(const AActor* Player) const;
    bool Hit(int32 Power);

    FPlacement Placement;

private:
    UPROPERTY()
    TObjectPtr<UBoxComponent> Trigger;
    int32 Durability = 0;
};
