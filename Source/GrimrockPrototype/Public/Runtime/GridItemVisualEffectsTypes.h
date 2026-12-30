#pragma once

#include "CoreMinimal.h"
#include "Runtime/Items/GridItemLevel.h"
#include "GridItemVisualEffectsTypes.generated.h"

class UNiagaraSystem;

/** ITEM-VFX01.1: per-effect visibility policy. */
UENUM(BlueprintType)
enum class EGridItemVfxActivationMode : uint8
{
    Always UMETA(DisplayName = "Always (while visually present)"),
    WhenLightEnabled UMETA(DisplayName = "When item light is enabled")
};

/** Data-driven Niagara effect attached in the physical mesh's local coordinate space. */
USTRUCT(BlueprintType)
struct GRIMROCKPROTOTYPE_API FGridItemNiagaraEffectConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Effects")
    FName EffectId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Effects")
    TSoftObjectPtr<UNiagaraSystem> NiagaraSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Effects")
    FTransform RelativeTransform = FTransform::Identity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Effects")
    EGridItemVfxActivationMode ActivationMode = EGridItemVfxActivationMode::Always;

    /** Reserved for the physical-quality layer; existing effects retain zero. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual Effects")
    float PrestigeStrength = 0.f;

    static FName PrestigeId() { return TEXT("PhysicalPrestige"); }
    static FName PrestigeParameter() { return TEXT("User.PrestigeStrength"); }
    bool IsPhysicalPrestige() const { return EffectId == PrestigeId(); }

    bool IsValid() const
    {
        return !NiagaraSystem.IsNull() && !RelativeTransform.ContainsNaN() &&
            (IsPhysicalPrestige()
                ? FMath::IsFinite(PrestigeStrength) && PrestigeStrength > 0.f && PrestigeStrength <= 1.f &&
                    RelativeTransform.Equals(FTransform::Identity) && ActivationMode == EGridItemVfxActivationMode::Always
                : PrestigeStrength == 0.f) &&
            (ActivationMode == EGridItemVfxActivationMode::Always ||
             ActivationMode == EGridItemVfxActivationMode::WhenLightEnabled);
    }
};

/** Item definition owns the visual effects; item instances do not serialize components. */
USTRUCT(BlueprintType)
struct GRIMROCKPROTOTYPE_API FGridItemVisualEffectsConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Effects")
    TArray<FGridItemNiagaraEffectConfig> Effects;

    bool IsValid() const
    {
        TSet<FName> EffectIds;
        for (const FGridItemNiagaraEffectConfig& Effect : Effects)
        {
            if (!Effect.IsValid())
            {
                return false;
            }
            if (!Effect.EffectId.IsNone())
            {
                if (EffectIds.Contains(Effect.EffectId))
                {
                    return false;
                }
                EffectIds.Add(Effect.EffectId);
            }
        }
        return true;
    }
};

/** Optional physical-quality layer, independent of persistent VFX thresholds and rarity.
 * A configured system with zero N5 strength is a neutral, authorable candidate. */
USTRUCT(BlueprintType)
struct GRIMROCKPROTOTYPE_API FGridWeaponPrestige
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prestige")
    TSoftObjectPtr<UNiagaraSystem> System;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prestige", meta = (ClampMin = "0", ClampMax = "1"))
    float StrengthN5 = 0.f;

    bool IsValid() const
    {
        return FMath::IsFinite(StrengthN5) && StrengthN5 >= 0.f && StrengthN5 <= 1.f &&
            (StrengthN5 == 0.f || !System.IsNull());
    }

    float ResolveStrength(int32 Level) const
    {
        return IsValid() && !System.IsNull() && GridItemLevel::IsArmament(Level)
            ? StrengthN5 * GridItemLevel::Progress(Level) : 0.f;
    }

    /** Replace only our reserved derived effect. N1 and zero never allocate one. */
    void Project(int32 Level, FGridItemVisualEffectsConfig& Config) const
    {
        Config.Effects.RemoveAll([](const FGridItemNiagaraEffectConfig& Effect) { return Effect.IsPhysicalPrestige(); });
        const float Strength = ResolveStrength(Level);
        if (Strength > 0.f)
        {
            FGridItemNiagaraEffectConfig& Effect = Config.Effects.AddDefaulted_GetRef();
            Effect.EffectId = FGridItemNiagaraEffectConfig::PrestigeId();
            Effect.NiagaraSystem = System;
            Effect.PrestigeStrength = Strength;
        }
    }
};
