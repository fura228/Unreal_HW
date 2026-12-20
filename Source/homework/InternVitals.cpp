#include "InternVitals.h"

void UInternVitals::Reset(const FRunRules& Settings)
{
    Rules = Settings;
    Health = Rules.MaxHealth;
    Stasis = Phase = Sludge = Immunity = 0.f;
}

void UInternVitals::Advance(float Delta)
{
    for (float* Timer : {&Stasis, &Phase, &Sludge, &Immunity})
    {
        *Timer = FMath::Max(0.f, *Timer - Delta);
    }
}

bool UInternVitals::Hurt(EFacilityItem Trap)
{
    if (Immunity > 0.f || (Trap == EFacilityItem::Plate && Phase > 0.f))
    {
        return false;
    }
    const float Damage = Trap == EFacilityItem::Plate ? Rules.PlateDamage : Rules.SweeperDamage;
    Health = FMath::Max(0.f, Health - Damage);
    Immunity = Rules.HitImmunity;
    return true;
}

FString UInternVitals::Absorb(EFacilityItem Item, FRandomStream& Random)
{
    using E = EFacilityItem;
    FString Prefix;
    if (Item == E::Mystery)
    {
        // Бросок происходит именно в момент контакта. Геометрия следующих комнат от него не зависит.
        Prefix = TEXT("?   /   ");
        Item = Random.FRand() >= Rules.MysteryBuffChance ? E::Sludge :
            (Random.RandRange(0, 1) ? E::Phase : E::Stasis);
    }
    switch (Item)
    {
    case E::Phase:
        Phase = Rules.PhaseDuration;
        return Prefix + TEXT("Защита от статичных плит");
    case E::Stasis:
        Stasis = Rules.StasisDuration;
        return Prefix + TEXT("Ловушки замедлены");
    case E::Sludge:
        Sludge = Rules.SludgeDuration;
        return Prefix + TEXT("Вязкость замедляет движение");
    case E::Heal:
    {
        const float Old = Health;
        Health = FMath::Min(Rules.MaxHealth, Old + Rules.HealAmount);
        return Old == Health ? TEXT("Полное здоровье") :
            FString::Printf(TEXT("Восстановлено здоровья   +%.0f"), Health - Old);
    }
    default:
        return FString();
    }
}
