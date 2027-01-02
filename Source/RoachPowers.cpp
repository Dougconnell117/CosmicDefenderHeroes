#include "HeroCombat.h"
#include "HeroEquipment.h"
#include "LevelPortal.h"
#include "TrainingEncounter.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
    using PowerId = EHeroAbility;
    using TalentId = ERoachTalent;
    constexpr FRoachPower Powers[] = {
        {TEXT("Empty"),0,0,0,0,0,TEXT("")},
        {TEXT("Basic Punch"),1,10,20,0,0,TEXT("Hold to punch. Generates energy on hit.")},
        {TEXT("Power Punch"),1,15,30,30,0,TEXT("Cleave with a forward shockwave within 1.8 m.")},
        {TEXT("Dash"),1,0,0,0,3,TEXT("Travel 10 m. Three charges, 3 s per charge.")},
        {TEXT("Shield"),2,0,0,0,12,TEXT("Absorb 30% of max health for 5 s. Poison costs half. The breaking hit is absorbed.")},
        {TEXT("Dash Punch"),8,10,45,150,10,TEXT("Hold for up to 1.5 s. Travel 12.5 m, striking each enemy once. Terrain stops the dash.")},
        {TEXT("Energy Recovery"),12,0,0,0,12,TEXT("Instantly restore up to 150 energy.")},
        {TEXT("Pursuit"),4,20,30,0,6,TEXT("Rush to a target within 15 m. Restore 25 energy on hit.")},
        {TEXT("Frenzied Assault"),6,12,18,60,0,TEXT("Hold for 4 hits per second. Gain 150 movement speed and 50% attack speed. Ends on release or at zero energy.")},
        {TEXT("Scurry Run"),10,0,0,0,0,TEXT("Hold E for 0.75 s to double movement speed until release.")},
        {TEXT("Heavy Punch"),15,45,65,60,8,TEXT("Stun one enemy for 2 s. Gain 100 Defense Rating for 5 s.")},
        {TEXT("Challenge"),18,0,0,0,12,TEXT("Taunt enemies within 8 m for 4 s. Boss taunts share a 10 s lockout.")},
        {TEXT("Rebound"),20,25,35,40,6,TEXT("Kick off a melee target and strike a second enemy within 6 m.")},
        {TEXT("Shell Slam"),22,35,50,50,12,TEXT("Knock down enemies within 5 m for 1.5 s. Weaken reduces their damage by 10% for 12 s.")},
        {TEXT("Relentless"),25,0,0,0,25,TEXT("For 10 s, gain +5% critical chance, +5% critical damage and +15% attack speed. All powers cost zero energy.")},
        {TEXT("Payback"),28,40,60,50,15,TEXT("Strike a melee target with damage stored by Shield. Stores up to one shield capacity until combat ends.")},
        {TEXT("Scurry Storm"),30,30,40,50,30,TEXT("Invulnerable for 3.5 s. Run a 6 m circle. The 2–10 m ring hits 3 times per second, up to 11 hits. The center hits once.")},
        {TEXT("After the End"),60,2000,4000,0,300,TEXT("For 6 s, survive at 1 health and suspend healing. Gain 15 percentage points to crit and Brutal chance, plus 10% damage, attack and movement speed. Store all incoming damage. Strike everyone within 10 m and add all stored damage to each attacker. Restore full health and energy.")}
    };
    static_assert(UE_ARRAY_COUNT(Powers) == int32(PowerId::Count));
    constexpr FRoachTalent Talents[] = {
        {TEXT("Slipstream"),TEXT("Dash Punch grants a 10% max health shield for 3 s on hit.")},
        {TEXT("Hardened Shell"),TEXT("Shield breaks crowd control and reduces incoming damage by 20% for 3 s.")},
        {TEXT("Counterattack"),TEXT("When Shield breaks, the next Power Punch is free and deals 50% more damage.")},
        {TEXT("Second Wind"),TEXT("Pursuit restores 30 additional energy on hit.")},
        {TEXT("Reinforced Recovery"),TEXT("Energy Recovery heals 5% max health per second for 5 s. Usable at full energy when hurt.")},
        {TEXT("Kinetic Return"),TEXT("Shield restores 5 energy per 10 damage absorbed, up to 100 energy per activation.")},
        {TEXT("Quickstep"),TEXT("Pursuit restores a Dash charge on hit, once per 6 s.")},
        {TEXT("Lockdown"),TEXT("Shell Slam slows enemies by 30% for 4 s after knockdown. Bosses slow immediately.")},
        {TEXT("Intercept"),TEXT("Dash Punch taunts each enemy hit for 3 s. Shares the boss taunt lockout.")},
        {TEXT("Brutal Storm"),TEXT("Every Scurry Storm hit is a Brutal, including the center hit and Aftershock.")},
        {TEXT("Hard Counter"),TEXT("Heavy Punch deals 50% more damage to Weakened enemies.")},
        {TEXT("Momentum"),TEXT("After Dash or Pursuit, the next Power Punch deals 40% more damage and grants 100 Defense Rating for 3 s.")},
        {TEXT("Full Throttle"),TEXT("Scurry Storm restores all Dash charges and grants 150 movement speed for 5 s.")},
        {TEXT("Shell Guard"),TEXT("Scurry Storm taunts enemies hit for 3 s and grants a 30% max health shield for 5 s.")},
        {TEXT("Aftershock"),TEXT("Scurry Storm ends with a separate hit within 10 m and applies Weaken for 12 s.")}
    };
    constexpr int32 TalentLevels[] = {32,38,44,50,56};
}

const FRoachPower& UHeroCombat::Power(EHeroAbility Ability)
{
    return Powers[int32(Ability)];
}

const FRoachTalent& UHeroCombat::Talent(ERoachTalent Choice)
{
    return Talents[int32(Choice)];
}

int32 UHeroCombat::TalentLevel(int32 Tier)
{
    return TalentLevels[Tier];
}

bool UHeroCombat::HasTalent(ERoachTalent Choice) const
{
    return IsRoach() && HasChoice(int32(Choice));
}

bool UHeroCombat::HasChoice(int32 Index) const
{
    const int32 Tier = Index / 3;
    return Level >= TalentLevel(Tier) && Equipment->TalentChoices[Tier] == Index % 3 + 1;
}

void UHeroCombat::SelectTalent(ERoachTalent Choice)
{
    const int32 Tier = int32(Choice) / 3;
    if (!CanEditPowers() || Level < TalentLevel(Tier)) return;
    Equipment->TalentChoices[Tier] = int32(Choice) % 3 + 1;
    Equipment->SaveProgress();
}

bool UHeroCombat::IsUnlocked(EHeroAbility Ability) const
{
    if (!IsRoach()) return Ability != PowerId::Empty && (bInPractice || Level >= HeroPower(Ability).Level);
    return Ability != PowerId::Empty && (bInPractice || Level >= Power(Ability).Level ||
        (bCombatPreview && (Ability == PowerId::DashPunch || Ability == PowerId::EnergyRecovery)));
}

void UHeroCombat::UpgradeUltimate()
{
    if (Level < 60 || !CanEditPowers() || Equipment->UltimateRank >= 20 || Equipment->UltimateUpgrades <= 0) return;
    --Equipment->UltimateUpgrades;
    ++Equipment->UltimateRank;
    Equipment->SaveProgress();
}

float UHeroCombat::RankScale(int32 Rank) const
{
    return FMath::Pow(1.15f, float(Rank - 1));
}

bool UHeroCombat::IsUltimateActive() const
{
    return UltimateEnd > 0;
}

float UHeroCombat::GetStormElapsed() const
{
    return IsStormActive() ? GetWorld()->TimeSeconds - StormStart : 0.f;
}

float UHeroCombat::GetRelentlessRemaining() const
{
    return FMath::Max(0.f, RelentlessExpires - GetWorld()->TimeSeconds);
}

float UHeroCombat::GetAttackSpeed() const
{
    float Speed = Equipment->GetTotal()[EHeroStat::AttackSpeed];
    if (IsHyper()) return 4.f * Speed / Equipment->GetBase()[EHeroStat::AttackSpeed] * (GetWorld()->TimeSeconds < OverclockEnd || IsUltimateActive() ? 1.5f : 1.f);
    if (IsRose()) return Speed * (GetWorld()->TimeSeconds < FeedbackEnd ? 1.15f : 1.f);
    if (bFrenzy) Speed *= 1.5f;
    if (GetRelentlessRemaining() > 0.f) Speed *= 1.15f;
    return Speed * (IsRoach() && IsUltimateActive() ? 1.1f : 1.f);
}

float UHeroCombat::GetMovementSpeed() const
{
    float Speed = Equipment->GetTotal()[EHeroStat::MovementSpeed];
    const float Now = GetWorld()->TimeSeconds;
    if (bFrenzy) Speed += 150;
    if (Now < ThrottleEnd || Now < OverclockEnd) Speed += 150;
    if (RunStart >= 0 && Now - RunStart >= .75f) Speed *= 2;
    return Speed * (IsRoach() && IsUltimateActive() ? 1.1f : 1.f);
}

float UHeroCombat::GetDefenseBonus() const
{
    const float Now = GetWorld()->TimeSeconds;
    return (Now < DefenseEnd ? 100.f : 0.f) + (Now < MomentumDefenseEnd ? 100.f : 0.f);
}

float UHeroCombat::DamageModifier(EHeroAbility Ability, AActor* Enemy) const
{
    if (!IsRoach()) return GetHeroModifier(Ability, Enemy);
    float Modifier = IsUltimateActive() ? 1.1f : 1.f;
    if (Ability == PowerId::PowerPunch)
        Modifier *= Swing == PowerId::PowerPunch ? PunchMultiplier : bCounterattack ? 1.5f : bMomentum ? 1.4f : 1.f;
    if (Ability == PowerId::Heavy && HasTalent(TalentId::HardCounter))
        if (auto* Knight = Cast<ATrainingKnight>(Enemy); Knight && Knight->IsWeakened()) Modifier *= 1.5f;
    return Modifier;
}

FString UHeroCombat::DamageRange(EHeroAbility Ability, int32 Rank, bool bAftershock) const
{
    const auto& Data = HeroPower(Ability);
    if (Data.Maximum <= 0) return TEXT("—");
    const float Scale = Ability == PowerId::Storm || Ability == PowerId::Ultimate ? RankScale(Rank) : 1.f;
    const float Extra = Ability == PowerId::Payback ? PaybackDamage : 0.f;
    const float Modifier = DamageModifier(Ability, Target.Get());
    const bool bGuaranteed = Ability == PowerId::Storm && HasTalent(TalentId::BrutalStorm);
    const float Critical = bGuaranteed ? Equipment->GetTotal()[EHeroStat::BrutalDamage] / 100.f : 1.f;
    const auto Damage = [&](float Value)
    {
        return FMath::RoundToInt((Equipment->GetAttackDamage(Value * Scale) + Extra) * Modifier * Critical);
    };
    return FString::Printf(TEXT("%d–%d"), Damage(bAftershock ? 60.f : Data.Minimum), Damage(bAftershock ? 80.f : Data.Maximum));
}

TArray<AActor*> UHeroCombat::NearbyEnemies(FVector Center, float Radius) const
{
    TArray<AActor*> Result;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Enemy")) || It->IsHidden()) continue;
        if (FVector::DistSquared2D(Center, It->GetActorLocation()) <= FMath::Square(Radius)) Result.Add(*It);
    }
    return Result;
}

bool UHeroCombat::RushTo(AActor* Enemy)
{
    auto* Hero = Controller->GetCharacter();
    const FVector Offset = Enemy->GetActorLocation() - Hero->GetActorLocation();
    if (Offset.Size2D() <= 100) return true;
    Controller->StopMovement();
    FHitResult Hit;
    Hero->SetActorRotation(Offset.GetSafeNormal2D().Rotation());
    Hero->GetCharacterMovement()->SafeMoveUpdatedComponent(Offset.GetSafeNormal2D() * (Offset.Size2D() - 100),
        Hero->GetActorQuat(), true, Hit);
    return FVector::Dist2D(Hero->GetActorLocation(), Enemy->GetActorLocation()) <= AttackRange;
}

bool UHeroCombat::IsTargetedPower(EHeroAbility Ability) const
{
    if (IsHyper()) return Ability == PowerId::EnergyRecovery || Ability == PowerId::Heavy;
    if (IsRose()) return Ability == PowerId::Shield || Ability == PowerId::Pursuit;
    return Ability == PowerId::Pursuit || Ability == PowerId::Frenzy || Ability == PowerId::Heavy
        || Ability == PowerId::Rebound || Ability == PowerId::Payback;
}

float UHeroCombat::PowerRange(EHeroAbility Ability) const
{
    if (IsHyper() || (IsRose() && Ability == PowerId::Pursuit)) return 1000.f;
    if (Ability == PowerId::Pursuit) return 1500.f;
    if (Ability == PowerId::Challenge) return 800.f;
    if (Ability == PowerId::Slam) return 500.f;
    return AttackRange;
}

bool UHeroCombat::CastPower(EHeroAbility Ability, AActor* Enemy)
{
    if (!IsRoach()) return CastHeroPower(Ability, Enemy);
    if (!IsUnlocked(Ability) || Health <= 0 || IsCharging() || IsDashing() || (IsStormActive() && Ability != PowerId::Ultimate)
        || GetCooldownSeconds(Ability) > 0 || !HasResources(Ability)) return false;
    const auto& Data = Power(Ability);
    const float Now = GetWorld()->TimeSeconds;
    const FVector Origin = Controller->GetPawn()->GetActorLocation();
    const bool bTargeted = IsTargetedPower(Ability);
    const bool bAimedArea = (Ability == PowerId::Challenge || Ability == PowerId::Slam)
        && IsValid(Enemy) && Enemy->ActorHasTag(TEXT("Enemy"));
    if (bTargeted || bAimedArea)
    {
        if (!IsValid(Enemy) || !Enemy->ActorHasTag(TEXT("Enemy")) || Enemy->IsHidden()) return false;
        const float Range = PowerRange(Ability);
        CancelAttack();
        Controller->StopMovement();
        if (FVector::Dist2D(Origin,Enemy->GetActorLocation()) > Range)
        {
            if (!ApproachTarget(Enemy, Range)) return false;
            PowerTarget = Enemy;
            PendingPower = Ability;
            return true;
        }
        Controller->GetPawn()->SetActorRotation((Enemy->GetActorLocation() - Origin).GetSafeNormal2D().Rotation());
    }
    if (Ability == PowerId::Run)
    {
        RunStart = Now;
        return true;
    }
    if (Ability == PowerId::Ultimate)
    {
        UltimateEnd = Now + 6.f;
        StoredDamage = 0;
        Attackers.Reset();
        ReadyTimes[int32(Ability)] = Now + Data.Cooldown;
        return true;
    }
    if (Ability == PowerId::Frenzy)
    {
        if (bFrenzy) return false;
        bFrenzy = true;
        PowerTarget = Enemy;
        FrenzyTick = Now;
        return true;
    }
    if (Ability == PowerId::Pursuit && !RushTo(Enemy)) return false;
    if (Ability == PowerId::Relentless)
    {
        RelentlessExpires = Now + RelentlessDuration;
    }
    else if (Ability == PowerId::Storm)
    {
        Controller->StopMovement();
        CancelAttack();
        StormCenter = Origin;
        StormStart = Now;
        Controller->GetCharacter()->GetMesh()->SetVisibility(false, true);
        if (ShieldShell) ShieldShell->SetVisibility(false);
        StormTicks = 0;
        StormHits.Reset();
        CenterHits.Reset();
    }
    else if (Ability == PowerId::Challenge || Ability == PowerId::Slam)
    {
        for (AActor* Victim : NearbyEnemies(Origin, PowerRange(Ability)))
        {
            auto* Knight = Cast<ATrainingKnight>(Victim);
            if (Ability == PowerId::Challenge)
            {
                if (Knight) Knight->Taunt(4.f);
            }
            else if (HitEnemy(Victim, FMath::FRandRange(Data.Minimum,Data.Maximum), Ability) && Knight)
                Knight->Control(1.5f, true, HasTalent(TalentId::Lockdown));
        }
        if (Ability == PowerId::Slam) PlayAnimation(PunchClip,.45f);
    }
    else if (bTargeted)
    {
        const float Extra = Ability == PowerId::Payback ? PaybackDamage : 0.f;
        if (!HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability,Extra)) return false;
        PlayAnimation(PunchClip,.4f);
        if (Ability == PowerId::Pursuit)
        {
            Energy = FMath::Min(GetMaxEnergy(), Energy + (HasTalent(TalentId::SecondWind) ? 55.f : 25.f));
            if (HasTalent(TalentId::Quickstep) && Now >= QuickstepReady && DashCharges < MaxDashCharges)
            {
                ++DashCharges;
                QuickstepReady = Now + 6.f;
            }
            bMomentum = HasTalent(TalentId::Momentum);
        }
        if (Ability == PowerId::Heavy)
        {
            DefenseEnd = Now + 5.f;
            if (auto* Knight = Cast<ATrainingKnight>(Enemy)) Knight->Control(2.f,false,false);
        }
        if (Ability == PowerId::Payback) PaybackDamage = 0;
        if (Ability == PowerId::Rebound)
        {
            AActor* Second = nullptr;
            float Best = 600.f;
            for (auto* Candidate : NearbyEnemies(Enemy->GetActorLocation(),600.f))
            {
                const float Distance = FVector::Dist2D(Candidate->GetActorLocation(),Enemy->GetActorLocation());
                if (Candidate != Enemy && Distance < Best) { Second = Candidate; Best = Distance; }
            }
            if (Second && RushTo(Second)) HitEnemy(Second,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability);
        }
    }
    else return false;
    if (GetRelentlessRemaining() <= 0.f) Energy -= Data.Energy;
    ReadyTimes[int32(Ability)] = Now + Data.Cooldown;
    return true;
}

void UHeroCombat::ResetPowers()
{
    if (IsStormActive() && Controller && Controller->GetCharacter())
        Controller->GetCharacter()->GetMesh()->SetVisibility(true, true);
    ResetHeroPowers();
    RunStart = StormStart = -1.f;
    bFrenzy = bCounterattack = bMomentum = false;
    StopPowerChase();
    UltimateEnd = StoredDamage = PaybackDamage = 0;
    DefenseEnd = MomentumDefenseEnd = HardenedEnd = ThrottleEnd = QuickstepReady = 0;
    RelentlessExpires = 0.f;
    RecoveryHeals = 0;
    Attackers.Reset();
    StormHits.Reset();
    CenterHits.Reset();
    FMemory::Memzero(ReadyTimes, sizeof(ReadyTimes));
}

void UHeroCombat::TickStorm()
{
    const float Elapsed = GetStormElapsed();
    const float Angle = 2.f * PI * FMath::Min(Elapsed / 3.5f, 1.f);
    auto* Hero = Controller->GetCharacter();
    const FVector Orbit = StormCenter + FVector(600 * FMath::Cos(Angle), 600 * FMath::Sin(Angle), 0);
    const FVector Position = Elapsed >= 3.5f ? StormCenter : Orbit;
    Hero->SetActorLocation(Position, true);
    Hero->SetActorRotation(FRotator(0, FMath::RadiansToDegrees(Angle) + 90, 0));
    while (StormTicks < 11 && Elapsed >= StormTicks / 3.f)
    {
        ++StormTicks;
        for (auto* Enemy : NearbyEnemies(StormCenter,1000))
        {
            const bool bCenter = FVector::Dist2D(StormCenter,Enemy->GetActorLocation()) < 200;
            if (bCenter && CenterHits.Contains(Enemy)) continue;
            if (bCenter) CenterHits.Add(Enemy);
            if (HitEnemy(Enemy,FMath::FRandRange(30.f,40.f) * RankScale(Equipment->UltimateRank),PowerId::Storm))
                ++StormHits.FindOrAdd(Enemy);
        }
    }
    if (Elapsed < 3.5f) return;
    StormStart = -1;
    Hero->GetMesh()->SetVisibility(true, true);
    if (ShieldShell && ShieldPoints > 0 && ShieldExpires > GetWorld()->TimeSeconds)
        ShieldShell->SetVisibility(true);
    if (HasTalent(TalentId::FullThrottle))
    {
        DashCharges = MaxDashCharges;
        ThrottleEnd = GetWorld()->TimeSeconds + 5.f;
    }
    if (HasTalent(TalentId::ShellGuard))
    {
        ApplyShield(GetShieldCapacity(),5.f);
        for (const auto& Entry : StormHits)
            if (auto* Knight = Cast<ATrainingKnight>(Entry.Key.Get())) Knight->Taunt(3.f);
    }
    if (HasTalent(TalentId::Aftershock))
    {
        for (auto* Enemy : NearbyEnemies(StormCenter,1000))
        {
            if (HitEnemy(Enemy,FMath::FRandRange(60.f,80.f) * RankScale(Equipment->UltimateRank),PowerId::Storm))
                if (auto* Knight = Cast<ATrainingKnight>(Enemy)) Knight->Control(0,true,false);
        }
    }
    StormHits.Reset();
    CenterHits.Reset();
}

void UHeroCombat::FinishUltimate()
{
    const auto& Data = Power(PowerId::Ultimate);
    for (auto* Enemy : NearbyEnemies(Controller->GetPawn()->GetActorLocation(),1000))
    {
        const float Extra = Attackers.Contains(Enemy) ? StoredDamage : 0.f;
        HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum) * RankScale(Equipment->UltimateRank),PowerId::Ultimate,Extra);
    }
    UltimateEnd = StoredDamage = 0;
    Attackers.Reset();
    Health = GetMaxHealth();
    Energy = GetMaxEnergy();
}

void UHeroCombat::UpdatePowers(float DeltaTime)
{
    const float Now = GetWorld()->TimeSeconds;
    if (!IsRoach()) UpdateHeroPowers(DeltaTime);
    else
    {
        if (IsUltimateActive() && Now >= UltimateEnd) FinishUltimate();
        if (IsStormActive()) TickStorm();
    }
    while (RecoveryHeals > 0 && Now >= RecoveryHealTick)
    {
        if (!IsUltimateActive()) Health = FMath::Min(GetMaxHealth(),Health + .05f * GetMaxHealth());
        --RecoveryHeals;
        RecoveryHealTick += 1.f;
    }
    if (!IsRoach() && PendingPower == PowerId::Empty) return;
    if (PaybackDamage > 0 && CanEditPowers() && GetShieldPoints() <= 0) PaybackDamage = 0;
    if (!bFrenzy && PendingPower == PowerId::Empty) return;
    auto* Enemy = PowerTarget.Get();
    if (!IsValid(Enemy) || !Enemy->ActorHasTag(TEXT("Enemy")) || Enemy->IsHidden() || IsOrbiting() || IsDashing()
        || IsCharging() || (bFrenzy && !HasResources(PowerId::Frenzy)))
    {
        StopPowerChase();
        return;
    }
    const FVector Offset = Enemy->GetActorLocation() - Controller->GetPawn()->GetActorLocation();
    const float Range = PowerRange(PendingPower);
    if (Offset.Size2D() > Range)
    {
        if (!ApproachTarget(Enemy, Range)) StopPowerChase();
        FrenzyTick = Now;
        return;
    }
    if (bChasing)
    {
        Controller->StopMovement();
        bChasing = false;
        FrenzyTick = Now;
    }
    if (PendingPower != PowerId::Empty)
    {
        const auto Ability = PendingPower;
        StopPowerChase();
        if (!CastPower(Ability, Enemy)) return;
        if (!bFrenzy) return;
    }
    Controller->GetPawn()->SetActorRotation(Offset.GetSafeNormal2D().Rotation());
    const float PaidTime = FMath::Clamp(Now - RelentlessExpires, 0.f, DeltaTime);
    const float UntilEmpty = Energy / 60.f;
    Energy = FMath::Max(0.f, Energy - PaidTime * 60.f);
    const float End = Now - PaidTime + FMath::Min(PaidTime, UntilEmpty);
    while (FrenzyTick <= End && Enemy->ActorHasTag(TEXT("Enemy")))
    {
        HitEnemy(Enemy,FMath::FRandRange(12.f,18.f),PowerId::Frenzy);
        PlayAnimation(Attacks[ComboIndex],.25f);
        ComboIndex = (ComboIndex + 1) % Attacks.Num();
        FrenzyTick += .25f;
    }
    if (Energy <= 0 && GetRelentlessRemaining() <= 0.f) StopPowerChase();
}
