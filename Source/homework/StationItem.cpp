#include "StationRoom.h"
#include "StationArt.h"
#include "Components/BoxComponent.h"

using namespace Station;

AStationItem::AStationItem()
{
    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Contact"));
    SetRootComponent(Trigger);
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionObjectType(ECC_WorldDynamic);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->SetGenerateOverlapEvents(true);
    Trigger->SetCanEverAffectNavigation(false);
}

bool AStationItem::IsTrap() const
{
    return Placement.Kind == EFacilityItem::Plate || Placement.Kind == EFacilityItem::Sweeper;
}

bool AStationItem::IsTouching(const AActor* Player) const
{
    return Trigger->IsOverlappingActor(Player);
}

bool AStationItem::Hit(int32 Power)
{
    if (!IsTrap() || Placement.bArmored) return false;
    Durability -= Power;
    return Durability <= 0;
}

void AStationItem::Advance(float Delta, float Rate)
{
    if (Placement.Kind != EFacilityItem::Sweeper) return;
    // Интегрируем фазу, чтобы изменение скорости не вызывало скачка положения.
    Placement.Phase = FMath::Fmod(Placement.Phase + Delta * Rate, UE_TWO_PI);
    FVector Next = GetActorLocation();
    Next.Y = Placement.Location.Y + Placement.Travel * FMath::Sin(Placement.Phase);
    SetActorLocation(Next);
}

void AStationItem::Setup(AStationRoom& Room, const FPlacement& Spec, const FRunRules& R)
{
    using E = EFacilityItem;
    Placement = Spec;
    const bool bPlate = Spec.Kind == E::Plate;
    const bool bMover = Spec.Kind == E::Sweeper;
    const bool bStone = Spec.Kind == E::Stone;
    Durability = bPlate ? R.PlateDurability : R.SweeperDurability;
    FVector Extent(R.PickupRadius, R.PickupRadius, R.PickupHeight/2);
    if (bPlate) Extent = {R.PlateHalfDepth, R.PlateHalfWidth, R.PlateHeight/2};
    if (bMover) Extent = {R.SweeperRadius, R.SweeperRadius, R.SweeperHeight/2};
    if (bStone) Extent = {R.PickupRadius*1.6, R.PickupRadius*1.6, R.PickupHeight};
    Trigger->SetBoxExtent(Extent);
    SetActorLocation(Spec.Location + FVector(0,0,Extent.Z));
    Advance(0,0);

    const float Ground = -Extent.Z;
    const EFinish Shell = Spec.bArmored ? Iron : Orange;
    const EFinish Stripe = Spec.bArmored ? White : Gold;
    FStationArt A(Room, *this);
    if (bPlate)
    {
        const double X=Extent.X, Y=Extent.Y;
        A.Put(Bevel, Shell, {0,0,-1}, {2*X,2*Y,Extent.Z*2-2});
        A.Box(Graphite, {0,0,Extent.Z-1}, {1.7*X,1.56*Y,3});
        for (int I=-2; I<=2; ++I)
            A.Box(Alarm, {I*X*.32,0,Extent.Z+1}, {X*.15,1.47*Y,3}, {0,10,0});
        for (int Side : {-1,1})
            A.Box(Stripe, {0,Side*.89*Y,Extent.Z}, {1.86*X,.12*Y,4});
        A.Light({0,0,Ground+60},Alarm,238,12);
    }
    else if (bMover)
    {
        const float D = R.SweeperRadius*2;
        const float H = R.SweeperHeight;
        A.Put(Drum, Shell, {0,0,0}, {D*.87,D*.87,H});
        A.Put(Drum, Graphite, {0,0,0}, {D,D,H*.43});
        A.Put(Drum, Alarm, {0,0,0}, {D+2,D+2,H*.20});
        for (int Side : {-1,1})
            A.Put(Drum, Stripe, {0,0,Side*.36*H}, {D*.9,D*.9,H*.08});
        A.Put(Ring, Stripe, {0,0,H*.5}, {D*.82,D*.82,4});
        A.Put(Drum, Graphite, {0,0,H*.5}, {D*.55,D*.55,4});
        for (int Side : {-1,1})
            A.Box(Alarm, {0,0,H*.5+3}, {D*.42,9,3}, {0,45.*Side,0});
        A.Light({0,0,0},Alarm,278,17);
    }
    else if (bStone)
    {
        A.Put(Drum, Graphite, {0,0,Ground+20}, {222,222,40});
        A.Put(Ring, Gold, {0,0,Ground+41}, {211,211,8});
        A.Put(Boulder, Brass, {0,0,Ground+118}, {134,137,156}, {8,26,-11});
        A.Put(Ring, Sun, {55,0,Ground+131}, {288,288,13}, {90,0,0});
        A.Put(Ring, Gold, {58,0,Ground+131}, {357,357,9}, {90,0,0});
        A.Light({-93,0,110},Sun,710,52);
    }
    else
    {
        const EFinish Glow = Spec.Kind==E::Sludge ? Purple : Spec.Kind==E::Stasis ? Ice :
            Spec.Kind==E::Heal ? Green : Spec.Kind==E::Phase ? Mint : Gold;
        A.Put(Drum, Graphite, {0,0,Ground+4}, {94,94,8});
        A.Put(Ring, Glow, {0,0,Ground+8}, {106,106,5});
        A.Put(Drum, Graphite, {0,0,12}, {82,82,12}, {90,0,0});
        A.Put(Ring, Glow, {0,0,12}, {90,90,18}, {90,0,0});
        A.Light({0,0,0},Glow,220,10);
        switch (Spec.Kind)
        {
        case E::Sludge:
            for (int S : {-1,1}) A.Box(Glow,{0,0,12},{15,52,10},{0,0,45.*S});
            break;
        case E::Stasis:
            for (int S : {-1,1}) A.Box(Glow,{0,11.*S,12},{15,11,45});
            break;
        case E::Phase:
            A.Box(Glow,{0,0,31},{15,41,7});
            for (int S : {-1,1})
            {
                A.Box(Glow,{0,S*18.,18},{15,7,26});
                A.Box(Glow,{0,S*9.,0},{15,7,27},{0,0,S*49.});
            }
            break;
        case E::Heal:
            A.Box(Glow,{0,0,12},{16,51,14});
            A.Box(Glow,{0,0,12},{16,14,51});
            break;
        default:
            A.Label({-8,0,12},TEXT("?"),68);
            A.Label({8,0,12},TEXT("?"),68,0);
        }
    }
    A.Commit();
}
