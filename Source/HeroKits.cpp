#include "HeroCombat.h"
#include "HeroEquipment.h"
#include "LevelPortal.h"
#include "TrainingEncounter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/StaticMeshComponent.h"


void UHeroCombat::RunKitChecks()
{
    using P = EHeroAbility;
    auto* Hero = Controller->GetCharacter();
    const FVector Base = Hero->GetActorLocation();
    auto* Dummy = GetWorld()->SpawnActor<ATrainingTarget>(Base+FVector(100,0,0), FRotator::ZeroRotator);
    if (!Dummy) return;
    int32 Failed = 0, Checked = 0;
    const auto Check = [&](bool Passed, const TCHAR* Name)
    {
        ++Checked;
        if (!Passed) ++Failed;
        UE_LOG(LogTemp,Display,TEXT("KIT %s %s %s"),*Equipment->HeroName().ToString(),Passed ? TEXT("PASS") : TEXT("FAIL"),Name);
    };
    for (EHeroId Id : {EHeroId::Hyper,EHeroId::Rose})
    {
        if (Equipment->GetHero() != Id) SwitchHero(Id);
        LandingTime = 0;
        SetTestLevel(60);
        Equipment->UltimateRank = 1;
        FMemory::Memzero(Equipment->TalentChoices,sizeof(Equipment->TalentChoices));
        for (int32 i=0; i<15; ++i)
        {
            SelectTalent(ERoachTalent(i));
            Check(HasChoice(i) && !HasTalent(ERoachTalent(i)),HeroTalent(i).Name);
        }
        const auto Reset = [&]()
        {
            CancelAttack();
            ResetPowers();
            Hero->SetActorLocation(Base);
            Hero->SetActorRotation(FRotator::ZeroRotator);
            Dummy->SetActorLocation(Base+FVector(100,0,0));
            AimPoint = Base+FVector(500,0,0);
            Health = GetMaxHealth();
            Energy = GetMaxEnergy();
            DashCharges = MaxDashCharges;
            DashRemaining = 0;
            DashMontage = nullptr;
            ShieldPoints = 0;
            FMemory::Memzero(Equipment->TalentChoices,sizeof(Equipment->TalentChoices));
        };
        for (int32 i=1; i<int32(P::Count); ++i)
        {
            Reset();
            const P Ability = P(i);
            const float Before = Dummy->GetHealth();
            bool Passed = IsUnlocked(Ability);
            if (Ability == P::Basic || Ability == P::PowerPunch)
            {
                Energy = 200;
                SelectTarget(Dummy,Ability);
                StartAttack();
                Passed &= Dummy->GetHealth() < Before;
                if (IsRose()) Passed &= FMath::IsNearlyEqual(Energy,200+GetMaxEnergy()*(Ability==P::Basic ? .05f : .08f));
            }
            else if (Ability == P::Dash)
            {
                Dash(FVector::ForwardVector);
                Passed &= DashCharges == MaxDashCharges-1;
            }
            else
            {
                if (Ability == P::EnergyRecovery || Ability == P::Frenzy) Energy = 200;
                Passed &= CastPower(Ability,Dummy);
                if (IsRose() && Ability == P::Payback)
                {
                    OnHeroDamaged(Hero,1.f,nullptr,nullptr,Dummy);
                    const float AfterPulse = Dummy->GetHealth();
                    OnHeroDamaged(Hero,1.f,nullptr,nullptr,Dummy);
                    Passed &= Dummy->GetHealth() == AfterPulse;
                }
                if (IsCharging()) { ChargeStart -= 1.5f; ReleaseAbility(Ability); }
                if (MovePower != P::Empty) { MoveEnd -= 1; TickHeroMove(.35f); }
                if (IsStormActive()) { StormStart -= GetStormDuration()+.01f; TickHeroStorm(); }
                if (UltimateBlast > 0) { UltimateBlast = GetWorld()->TimeSeconds-.01f; UpdateHeroPowers(0); }
                if (bFrenzy) UpdateHeroPowers(.25f);
                for (auto& Hit : TimedHits) Hit.Next -= 6;
                TickTimedHits();
                if (HeroPower(Ability).Maximum > 0 && !(IsHyper() && Ability == P::Pursuit))
                    Passed &= Dummy->GetHealth() < Before;
                if (HeroPower(Ability).Cooldown > 0) Passed &= GetCooldownSeconds(Ability) > 0;
            }
            Check(Passed,HeroPower(Ability).Name);
        }
        Reset();
        if (IsRose())
        {
            SetRoseStance(false);
            const float BaseHealth = GetMaxHealth();
            const float BaseDR = GetDamageReduction();
            SetRoseStance(true);
            Check(FMath::IsNearlyEqual(GetMaxHealth(),BaseHealth*1.1f) && FMath::IsNearlyEqual(GetDamageReduction(),BaseDR+.05f),TEXT("Living Fortress"));
            Health = .2f*GetMaxHealth();
            SelectTalent(ERoachTalent(5));
            UseMedkit();
            Check(FMath::IsNearlyEqual(Health,.6f*GetMaxHealth(),.1f) && GetMedkitCooldown() > 9.9f && GetDamageReduction() > BaseDR+.14f,TEXT("Field Medic"));
            Reset();
            Health = 1000;
            CastPower(P::Storm,nullptr);
            StormStart -= 6.1f;
            TickHeroStorm();
            Check(FMath::IsNearlyEqual(Health,3400.f) && StormTicks == 12,TEXT("Signature healing and ticks"));
            Reset();
            Equipment->UltimateRank = 20;
            SelectTalent(ERoachTalent(14));
            CastPower(P::Storm,nullptr);
            StormStart -= 6.1f;
            TickHeroStorm();
            Check(FMath::IsNearlyEqual(GetShieldPoints(),.2f*GetMaxHealth(),.1f) && ShieldDurationActive == 5.f,TEXT("Overflow"));
            Reset();
            CastPower(P::Frenzy,nullptr);
            Check(TimedHits.Num() == 1 && TimedHits[0].Remaining == 10,TEXT("Twin Nova ticks"));
        }
        else
        {
            SelectTalent(ERoachTalent(14));
            Energy = 200;
            CastPower(P::Storm,nullptr);
            OnHeroDamaged(Hero,100,nullptr,nullptr,Dummy);
            Check(Health == GetMaxHealth(),TEXT("Arrowstorm immunity"));
            StormStart -= 3.1f;
            TickHeroStorm();
            Check(StormTicks == 9 && FMath::IsNearlyEqual(Energy,200-100+.3f*GetMaxEnergy()),TEXT("Reversal"));
            Reset();
            SelectTalent(ERoachTalent(1));
            Check(CanShootMoving(),TEXT("Run and Gun"));
            Reset();
            CastPower(P::DashPunch,nullptr);
            Check(CanShootMoving() && GetAttackSpeed() >= 6.f,TEXT("Overclock"));
        }
        Reset();
    }
    UE_LOG(LogTemp,Display,TEXT("KIT RESULT %d checks %d failures"),Checked,Failed);
    FPlatformMisc::RequestExit(false);
}

namespace
{
    using P = EHeroAbility;
    constexpr float UppercutDelay = 6.f;
}

void UHeroCombat::RestoreLoadout()
{
    Slots = GetDefault<UHeroCombat>()->Slots;
    ApplyBindings(false);
    if (FParse::Param(FCommandLine::Get(), TEXT("RosterLevel60")))
    {
        SetTestLevel(60);
        return;
    }
    if (Equipment->Loadout.Num() == Slots.Num())
    {
        for (int32 i = 0; i < Slots.Num(); ++i)
            Slots[i].Ability = P(Equipment->Loadout[i]);
        if (!IsRose() || Slots.ContainsByPredicate([](const FHeroSlot& Slot){ return Slot.Ability != P::Empty; })) return;
    }
    if (!IsRoach()) FillHeroSlots(Slots);
    else if (Level >= 2) UnlockShield();
}

void UHeroCombat::FillHeroSlots(TArray<FHeroSlot>& Bar)
{
    constexpr P Defaults[] = {P::Basic,P::PowerPunch,P::Shield,P::Pursuit,P::Frenzy,P::DashPunch,P::Storm,P::Dash};
    for (int32 i = 0; i < Bar.Num() && i < UE_ARRAY_COUNT(Defaults); ++i)
        Bar[i].Ability = &Bar == &PracticeSlots || IsUnlocked(Defaults[i]) ? Defaults[i] : P::Empty;
}

void UHeroCombat::SetRoseStance(bool bTank)
{
    if (!IsRose() || Level < 4 || !CanEditPowers()) return;
    const float Fraction = Health / GetMaxHealth();
    Equipment->bLivingFortress = bTank;
    Health = GetMaxHealth() * Fraction;
    Equipment->SaveProgress();
}

bool UHeroCombat::CanShootMoving() const
{
    return IsHyper() && (HasChoice(1) || GetWorld()->TimeSeconds < OverclockEnd || IsUltimateActive());
}

float UHeroCombat::GetAttackRange() const
{
    return IsHyper() || (IsRose() && (Queued == P::Basic || Swing == P::Basic || bBasicHeld)) ? DashDistance : AttackRange;
}

float UHeroCombat::GetDamageReduction() const
{
    const float Now = GetWorld()->TimeSeconds;
    float Reduction = Equipment->RatingFraction(EHeroStat::DefenseRating, GetDefenseBonus());
    if (Equipment->IsTank()) Reduction += .05f;
    if (Now < GuardEnd) Reduction += IsRose() ? .2f : .15f;
    if (Now < MedkitGuardEnd) Reduction += .1f;
    if (IsRose() && IsStormActive() && HasChoice(2)) Reduction += .15f;
    return FMath::Clamp(Reduction,0.f,.95f);
}

float UHeroCombat::GetDodgeChance() const
{
    return FMath::Min(1.f, Equipment->RatingFraction(EHeroStat::DodgeRating) + (GetWorld()->TimeSeconds < DodgeEnd ? .2f : 0.f));
}

float UHeroCombat::GetPowerCost(P Ability) const
{
    if (IsUltimateActive() && !IsRoach()) return 0;
    if (IsRose() && Ability == P::Shield && bFollowThrough) return 20;
    return HeroPower(Ability).Energy;
}

float UHeroCombat::GetSignatureHealing(int32 Rank) const
{
    return 400.f * RankScale(Rank);
}

float UHeroCombat::GetStormDuration() const
{
    return IsRose() ? 6.f : IsHyper() ? 3.f : 3.5f;
}

float UHeroCombat::GetShieldCapacity() const
{
    return GetMaxHealth() * (bOverflowShield ? .2f : .3f);
}

float UHeroCombat::GetBlastFade() const
{
    return FMath::Clamp((BlastEndTime-GetWorld()->TimeSeconds)/.22f,0.f,1.f);
}

bool UHeroCombat::HasDecoy() const
{
    return IsHyper() && GetWorld()->TimeSeconds < DecoyEnd;
}

int32 UHeroCombat::GetUppercutCharges() const
{
    if (!IsRose() || !HasChoice(4)) return 0;
    const float Now = GetWorld()->TimeSeconds;
    return 2 - FMath::Max(0, UppercutSpent - (Now >= UppercutRecharge ? 1 + FMath::FloorToInt((Now-UppercutRecharge)/UppercutDelay) : 0));
}

bool UHeroCombat::HasNova(AActor* Enemy) const
{
    return Enemy && TimedHits.ContainsByPredicate([Enemy](const FTimedHit& Hit){ return Hit.Ability == P::Frenzy && Hit.Enemy.Get() == Enemy; });
}

float UHeroCombat::GetHeroModifier(P Ability, AActor* Enemy) const
{
    float Modifier = 1.f;
    if (IsHyper())
    {
        if (Ability == P::PowerPunch && HasChoice(0)) Modifier *= 1.2f;
        if (Ability == P::Relentless && bFullCharge && HasChoice(6)) Modifier *= 1.25f;
        if (bRedlineShot) Modifier *= 1.5f;
    }
    if (IsRose())
    {
        if (IsUltimateActive() && UltimateBlast <= 0 && Ability != P::Ultimate) Modifier *= 1.2f;
        if (!Equipment->IsTank() && Level >= 4 && (Ability == P::PowerPunch || Ability == P::Shield || Ability == P::Pursuit)) Modifier *= 1.1f;
        if (Ability == P::Shield && HasChoice(10))
            if (auto* Knight = Cast<ATrainingKnight>(Enemy); Knight && Knight->IsKnockedDown()) Modifier *= 1.4f;
        if (HasNova(Enemy) && (Ability == P::Relentless || (Ability == P::Rebound && HasChoice(3)))) Modifier *= Ability == P::Relentless ? 1.25f : 1.2f;
    }
    return Modifier;
}

FString UHeroCombat::GetCastTotal(P Ability, int32 Rank) const
{
    const auto& Data = HeroPower(Ability);
    const auto Total = [&](float Amount, float Tick)
    {
        float Value = Equipment->GetAttackDamage(Amount) * GetHeroModifier(Ability,Target.Get());
        if (IsRose() && Ability == P::Frenzy) Value += 10 * Equipment->GetAttackDamage(Tick) * GetHeroModifier(Ability,Target.Get());
        if (IsHyper() && Ability == P::Shield && HasChoice(3)) Value += 3 * Equipment->GetAttackDamage(Tick);
        if (IsRose() && Ability == P::Heavy && HasChoice(7)) Value += 4 * Equipment->GetAttackDamage(Tick);
        if (Ability == P::Storm)
        {
            Value = Equipment->GetAttackDamage(Amount * RankScale(Rank)) * GetHeroModifier(Ability,Target.Get());
            const float Extra = HasChoice(12) ? Equipment->GetTotal()[EHeroStat::BrutalDamage]/100.f-1.f : 0.f;
            Value *= (IsRose() ? 12.f : 9.f) + Extra;
            if (IsHyper() && HasChoice(14)) Value += Equipment->GetAttackDamage(Tick * RankScale(Rank));
        }
        if (IsHyper() && Ability == P::PowerPunch) Value *= 3.f;
        if (IsHyper() && Ability == P::Rebound) Value *= 4.f;
        if (IsRose() && Ability == P::Rebound) Value *= 4.f;
        return FMath::RoundToInt(Value);
    };
    const float Low = Ability == P::Storm ? 60.f : Ability == P::Shield ? 10.f : Ability == P::Heavy ? 12.f : 8.f;
    const float High = Ability == P::Storm ? 80.f : Ability == P::Shield ? 15.f : Ability == P::Heavy ? 18.f : 12.f;
    return FString::Printf(TEXT("%d–%d"),Total(Data.Minimum,Low),Total(Data.Maximum,High));
}

void UHeroCombat::ResetHeroPowers()
{
    OverclockEnd = RedlineEnd = DodgeEnd = CounterReady = GuardEnd = MedkitGuardEnd = FeedbackEnd = 0;
    SupernovaReady = UppercutRecharge = UltimateBlast = DecoyEnd = BeamTick = BlastEndTime = 0;
    MoveEnd = FlightHeight = LastPulse = 0;
    UppercutSpent = SignatureHeals = RegenTicks = 0;
    bFollowThrough = bDodgeRefund = bForcedBrutal = bRedlineShot = bFullCharge = bOverflowShield = false;
    TimedHits.Reset();
    MovePower = P::Empty;
    MoveVictim.Reset();
    if (Controller && Controller->GetCharacter()) Controller->GetCharacter()->GetMesh()->SetRelativeLocation(MeshOffset);
}

void UHeroCombat::StartOverclock()
{
    OverclockEnd = GetWorld()->TimeSeconds + 5.f;
}

void UHeroCombat::ShowBlast(FVector End, bool bTwin)
{
    BlastEnd = End;
    bTwinBlast = bTwin;
    BlastEndTime = GetWorld()->TimeSeconds + .22f;
}

void UHeroCombat::FireRoseBasic()
{
    const P Ability = Swing;
    Swing = P::Empty;
    auto* Victim = Target.Get();
    if (!IsValid(Victim) || !InRange()) return;
    const FVector ToVictim = (Victim->GetActorLocation() - Controller->GetPawn()->GetActorLocation()).GetSafeNormal2D();
    // Melee basics are frontal attacks; a selected enemy behind the hero must be reacquired/faced first.
    if (FVector::DotProduct(Controller->GetPawn()->GetActorForwardVector().GetSafeNormal2D(), ToVictim) < .25f) return;
    const auto& Data = HeroPower(Ability);
    if (Ability == P::Basic) ShowBlast(Victim->GetActorLocation(),false);
    if (!HitEnemy(Victim,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability)) return;
    const auto& Stats = Equipment->GetTotal();
    Health = FMath::Min(GetMaxHealth(), Health + Stats[EHeroStat::HealthOnHit]);
    Energy = FMath::Min(GetMaxEnergy(), Energy + GetMaxEnergy() * (Ability == P::Basic ? .05f : .08f)
        + Stats[EHeroStat::EnergyOnHit] - Equipment->GetBase()[EHeroStat::EnergyOnHit]);
    if (Ability == P::PowerPunch && HasChoice(1)) bFollowThrough = true;
    if (Ability == P::Basic && HasChoice(0) && HasNova(Victim)) QueueHits(P::Frenzy,Victim,FVector::ZeroVector,10,.5f);
}

void UHeroCombat::QueueHits(P Ability, AActor* Enemy, FVector Center, int32 Hits, float Interval)
{
    if (Enemy) TimedHits.RemoveAll([=](const FTimedHit& Hit){ return Hit.Ability == Ability && Hit.Enemy.Get() == Enemy; });
    TimedHits.Add({Ability,Enemy,Center,float(GetWorld()->TimeSeconds)+Interval,Interval,Hits});
}

void UHeroCombat::TickTimedHits()
{
    const float Now = GetWorld()->TimeSeconds;
    for (int32 i = TimedHits.Num()-1; i >= 0; --i)
    {
        auto& Hit = TimedHits[i];
        while (Hit.Remaining > 0 && Hit.Next <= Now)
        {
            if (Hit.Ability == P::Frenzy || Hit.Ability == P::Shield)
            {
                auto* Enemy = Hit.Enemy.Get();
                if (!IsValid(Enemy) || Enemy->IsHidden()) { Hit.Remaining = 0; break; }
                HitEnemy(Enemy,IsRose() ? FMath::FRandRange(8.f,12.f) : FMath::FRandRange(10.f,15.f),Hit.Ability);
            }
            else
            {
                const bool bCollapse = Hit.Ability == P::Relentless;
                for (auto* Enemy : NearbyEnemies(Hit.Center,bCollapse ? 500.f : 400.f))
                {
                    if (auto* Knight = Cast<ATrainingKnight>(Enemy))
                    {
                        if (bCollapse && HasChoice(6)) Knight->PullToward(Hit.Center);
                        if (IsHyper() && HasChoice(8)) Knight->ApplyHeroControl(0,6,6,false);
                    }
                    HitEnemy(Enemy,bCollapse ? FMath::FRandRange(70.f,100.f) : FMath::FRandRange(12.f,18.f),Hit.Ability);
                }
            }
            --Hit.Remaining;
            Hit.Next += Hit.Interval;
        }
        if (Hit.Remaining <= 0) TimedHits.RemoveAtSwap(i);
    }
}

void UHeroCombat::HandleDodge(AActor* Attacker)
{
    const float Now = GetWorld()->TimeSeconds;
    if (!IsHyper() || Now >= DodgeEnd) return;
    if (!bDodgeRefund)
    {
        DashCharges = FMath::Min(MaxDashCharges,DashCharges+1);
        bDodgeRefund = true;
    }
    if (HasChoice(11) && Now >= CounterReady && IsValid(Attacker) && Attacker->ActorHasTag(TEXT("Enemy")))
    {
        HitEnemy(Attacker,FMath::FRandRange(30.f,45.f),P::Slam);
        CounterReady = Now + 1.f;
    }
}

void UHeroCombat::HandleCounterforce()
{
    const float Now = GetWorld()->TimeSeconds;
    if (Now >= LastPulse || Now < CounterReady) return;
    CounterReady = Now + 1.f;
    for (auto* Enemy : NearbyEnemies(Controller->GetPawn()->GetActorLocation(),400.f))
    {
        HitEnemy(Enemy,FMath::FRandRange(25.f,35.f),P::Payback);
        if (HasChoice(11))
            if (auto* Knight = Cast<ATrainingKnight>(Enemy)) Knight->ApplyHeroControl(0,6,0,false);
    }
    if (HasChoice(11)) Energy = FMath::Min(GetMaxEnergy(),Energy + .05f * GetMaxEnergy());
}

void UHeroCombat::FireHeroShot(P Ability, AActor* Enemy, float Charge)
{
    auto* Hero = Controller->GetCharacter();
    const FVector Origin = Hero->GetActorLocation();
    const FVector Aim = Enemy ? Enemy->GetActorLocation() : AimPoint;
    const FVector Direction = (Aim-Origin).GetSafeNormal2D();
    const auto& Data = HeroPower(Ability);
    const float Now = GetWorld()->TimeSeconds;
    const float Range = Ability == P::Relentless && IsHyper() ? 1000.f + 500.f*Charge : IsRose() && Ability == P::Rebound ? 1200.f : 1000.f;
    if (IsHyper())
    {
        ArcherActionEnd = Now + .35f;
        ArrowOrigin = Bow[0]->GetComponentLocation();
        ArrowEnds.Reset();
        ArrowTime = Now;
        if (Ability == P::Heavy)
        {
            TSet<AActor*> Visited;
            AActor* Current = Enemy;
            while (IsValid(Current) && Visited.Num() < 4)
            {
                Visited.Add(Current);
                ArrowEnds.Add(Current->GetActorLocation());
                HitEnemy(Current,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability);
                if (Visited.Num() > 1 && HasChoice(5)) Energy = FMath::Min(GetMaxEnergy(),Energy+15.f);
                AActor* Next = nullptr;
                double Best = 500.f;
                for (auto* Candidate : NearbyEnemies(Current->GetActorLocation(),500.f))
                {
                    const double Distance = FVector::Dist2D(Current->GetActorLocation(),Candidate->GetActorLocation());
                    if (!Visited.Contains(Candidate) && Distance <= Best) { Best = Distance; Next = Candidate; }
                }
                Current = Next;
            }
            if (Visited.Num() > 1 && HasChoice(9) && IsValid(Enemy) && !Enemy->IsHidden())
                HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability);
            return;
        }
        if (Ability == P::EnergyRecovery)
        {
            ArrowEnds.Add(Aim);
            if (HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability))
                if (auto* Knight = Cast<ATrainingKnight>(Enemy)) Knight->ApplyHeroControl(2,0,0,false);
            return;
        }
    }
    const bool bCone = Ability == P::Frenzy || Ability == P::Pursuit;
    const float Width = IsRose() && HasChoice(3) ? 160.f : 70.f;
    const auto Enemies = NearbyEnemies(Origin,Range);
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Hero);
    FVector End = Origin + Direction * Range;
    FHitResult Wall;
    if (GetWorld()->LineTraceSingleByChannel(Wall,Origin,End,ECC_Visibility,Query) &&
        (!Wall.GetActor() || !Wall.GetActor()->ActorHasTag(TEXT("Enemy")))) End = Wall.ImpactPoint;
    const float Limit = FVector::Dist2D(Origin,End);
    if (IsRose()) ShowBlast(End,bCone);
    else ArrowEnds.Add(End);
    AActor* Nearest = nullptr;
    float Closest = Range;
    for (auto* Victim : Enemies)
    {
        const FVector Offset = Victim->GetActorLocation()-Origin;
        const float Along = FVector::DotProduct(Offset,Direction);
        if (Along <= 0 || Along > Limit) continue;
        if (bCone ? FVector::DotProduct(Offset.GetSafeNormal2D(),Direction) < .866f : (Offset-Direction*Along).Size2D() > Width) continue;
        if (Ability == P::Relentless)
        {
            if (Along < Closest) { Nearest = Victim; Closest = Along; }
            continue;
        }
        if (!HitEnemy(Victim,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability)) continue;
        if (IsRose() && Ability == P::Frenzy)
        {
            QueueHits(Ability,Victim,FVector::ZeroVector,10,.5f);
            if (Equipment->IsTank())
                if (auto* Knight = Cast<ATrainingKnight>(Victim)) Knight->ApplyHeroControl(0,12,0,false);
        }
        if (IsHyper() && Ability == P::Shield && HasChoice(3)) QueueHits(Ability,Victim,FVector::ZeroVector,3,1.f);
    }
    if (Nearest)
    {
        bFullCharge = Charge >= 1.f;
        HitEnemy(Nearest,FMath::Lerp(Data.Minimum,Data.Maximum,Charge),Ability);
        bFullCharge = false;
        ArrowEnds[0] = Nearest->GetActorLocation();
    }
}

void UHeroCombat::ReleaseDeadeye()
{
    const float Fraction = GetChargeFraction();
    ChargeStart = -1.f;
    if (!HasResources(P::Relentless) || Health <= 0) return;
    Energy -= GetPowerCost(P::Relentless);
    ReadyTimes[int32(P::Relentless)] = GetWorld()->TimeSeconds + HeroPower(P::Relentless).Cooldown;
    FireHeroShot(P::Relentless,nullptr,Fraction);
}

bool UHeroCombat::CastHeroPower(P Ability, AActor* Enemy)
{
    if (!IsUnlocked(Ability) || Health <= 0 || IsCharging() || IsDashing() || IsLanding() || IsOrbiting()
        || MovePower != P::Empty || GetCooldownSeconds(Ability) > 0 || !HasResources(Ability)) return false;
    const float Now = GetWorld()->TimeSeconds;
    auto* Hero = Controller->GetCharacter();
    const FVector Origin = Hero->GetActorLocation();
    const auto& Data = HeroPower(Ability);
    if (Ability == P::Run) { RunStart = Now; return true; }
    if (Ability == P::Basic || Ability == P::PowerPunch || Ability == P::Dash) return false;
    const bool bRepeat = Ability == P::Shield;
    if (IsTargetedPower(Ability))
    {
        if (!IsValid(Enemy) || Enemy->IsHidden() || !Enemy->ActorHasTag(TEXT("Enemy"))) return false;
        CancelAttack();
        Controller->StopMovement();
        if (FVector::Dist2D(Origin,Enemy->GetActorLocation()) > PowerRange(Ability))
        {
            if (!ApproachTarget(Enemy,PowerRange(Ability))) return false;
            PendingPower = Ability;
            PowerTarget = Enemy;
            return true;
        }
        Hero->SetActorRotation((Enemy->GetActorLocation()-Origin).GetSafeNormal2D().Rotation());
    }
    const FVector Direction = (IsTargetedPower(Ability) && IsValid(Enemy)
        ? Enemy->GetActorLocation() - Origin : AimPoint - Origin).GetSafeNormal2D();
    const FVector Center = Origin + (AimPoint-Origin).GetClampedToMaxSize2D(1000.f);
    if ((IsHyper() && (Ability == P::Pursuit || Ability == P::Shield || Ability == P::Relentless)
        || IsRose() && (Ability == P::Frenzy || Ability == P::Rebound)) && Direction.IsNearlyZero()) return false;
    RunStart = -1.f;
    if (Ability == P::Ultimate)
    {
        UltimateEnd = Now + (IsRose() ? 7.f : 6.f);
        UltimateBlast = IsRose() ? Now+1.f : UltimateEnd;
    }
    else if (Ability == P::Storm)
    {
        StormStart = Now;
        StormCenter = Origin;
        StormTicks = SignatureHeals = 0;
        StormHits.Reset();
        if (IsHyper())
        {
            CancelAttack();
            Controller->StopMovement();
            Hero->GetMesh()->SetVisibility(false,true);
        }
    }
    else if (IsHyper())
    {
        switch (Ability)
        {
            case P::DashPunch: StartOverclock(); break;
            case P::Frenzy:
                if (Energy >= GetMaxEnergy()) return false;
                Energy = FMath::Min(GetMaxEnergy(),Energy+.4f*GetMaxEnergy());
                break;
            case P::Challenge:
                DecoyEnd = Now+3.f;
                DecoyLocation = Origin;
                if (HasChoice(7)) { RegenTicks = 3; RegenTick = Now+1.f; }
                break;
            case P::Slam: DodgeEnd = Now+4.f; bDodgeRefund = false; break;
            case P::Payback: RedlineEnd = Now+(HasChoice(10) ? 9.f : 6.f); LastArrowPosition = Origin; break;
            case P::Rebound: QueueHits(Ability,nullptr,Center,4,.5f); break;
            case P::Relentless:
                CancelAttack();
                Controller->StopMovement();
                ChargeStart = Now;
                return true;
            case P::Pursuit:
                CancelAttack();
                Controller->StopMovement();
                MovePower = Ability;
                MoveDestination = Origin-Direction*600.f;
                MoveEnd = Now+.25f;
                if (HasChoice(2)) GuardEnd = Now+3.f;
                break;
            case P::Shield: case P::EnergyRecovery: case P::Heavy:
                FireHeroShot(Ability,Enemy);
                break;
            default: return false;
        }
    }
    else
    {
        switch (Ability)
        {
            case P::Shield:
                if (!HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability)) return false;
                if (Equipment->IsTank()) HealRose(.01f*GetMaxHealth(),false);
                if (HasChoice(13) && IsStormActive() && Now >= SupernovaReady)
                {
                    PulseRose(false);
                    SupernovaReady = Now+1.f;
                }
                break;
            case P::Pursuit: case P::Heavy:
                CancelAttack();
                Controller->StopMovement();
                MovePower = Ability;
                MoveVictim = Enemy;
                MoveDestination = Ability == P::Heavy ? Center : Enemy->GetActorLocation() - (Enemy->GetActorLocation()-Origin).GetSafeNormal2D()*100.f;
                MoveEnd = Now+.35f;
                if (Ability == P::Pursuit && HasChoice(4))
                {
                    UppercutSpent = 3 - GetUppercutCharges();
                    if (UppercutSpent == 1) UppercutRecharge = Now + UppercutDelay;
                    Energy -= GetPowerCost(Ability);
                    return true;
                }
                break;
            case P::Frenzy: FireHeroShot(Ability,nullptr); break;
            case P::DashPunch:
                for (auto* Victim : NearbyEnemies(Center,500.f))
                {
                    if (auto* Knight = Cast<ATrainingKnight>(Victim)) Knight->PullToward(Center);
                    HitEnemy(Victim,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability);
                }
                break;
            case P::EnergyRecovery:
                if (Energy >= GetMaxEnergy() && !HasChoice(9)) return false;
                Energy = FMath::Min(GetMaxEnergy(),Energy+.4f*GetMaxEnergy());
                if (HasChoice(9)) FeedbackEnd = Now+6.f;
                break;
            case P::Challenge:
                GuardEnd = Now+5.f;
                for (auto* Victim : NearbyEnemies(Origin,800.f))
                    if (auto* Knight = Cast<ATrainingKnight>(Victim)) Knight->Taunt(4.f);
                if (HasChoice(8)) { RegenTicks = 5; RegenTick = Now+1.f; }
                break;
            case P::Rebound:
                CancelAttack();
                bFrenzy = true;
                BeamTick = Now;
                return true;
            case P::Slam: ApplyShield(.3f*GetMaxHealth(),5.f); break;
            case P::Relentless: QueueHits(Ability,nullptr,Center,1,1.5f); break;
            case P::Payback: LastPulse = Now+5.f; break;
            default: return false;
        }
    }
    Energy -= GetPowerCost(Ability);
    if (bRepeat)
    {
        HeldPower = Ability;
    if (IsRose() && Ability == P::Shield && RoseDoubleBlastHold)
        PlayAnimation(RoseDoubleBlastHold, GetStormDuration());
        Target = Enemy;
        NextAttack = Now + 1.f / FMath::Max(.1f,GetAttackSpeed());
    }
    if (IsRose() && Ability == P::Shield) bFollowThrough = false;
    ReadyTimes[int32(Ability)] = Now+Data.Cooldown;
    return true;
}

void UHeroCombat::TickHeroMove(float DeltaTime)
{
    if (MovePower == P::Empty) return;
    auto* Hero = Controller->GetCharacter();
    const float Remaining = MoveEnd - GetWorld()->TimeSeconds;
    const float Duration = IsRose() ? .35f : .25f;
    const float Fraction = FMath::Clamp(DeltaTime / FMath::Max(DeltaTime,Remaining+DeltaTime),0.f,1.f);
    const FVector Delta = (MoveDestination-Hero->GetActorLocation()).GetSafeNormal2D() *
        FVector::Dist2D(MoveDestination,Hero->GetActorLocation()) * Fraction;
    FHitResult Hit;
    Hero->GetCharacterMovement()->SafeMoveUpdatedComponent(Delta,Hero->GetActorQuat(),true,Hit);
    if (IsRose()) FlightHeight = 90.f*FMath::Sin(PI*FMath::Clamp(Remaining/Duration,0.f,1.f));
    if (Remaining > 0 && !Hit.IsValidBlockingHit()) return;
    const P Ability = MovePower;
    MovePower = P::Empty;
    FlightHeight = 0;
    const auto& Data = HeroPower(Ability);
    const FVector Origin = Hero->GetActorLocation();
    if (IsHyper())
    {
        const FVector Direction = (AimPoint-Origin).GetSafeNormal2D();
        const int32 Count = HasChoice(2) ? 6 : 3;
        ArrowOrigin = Bow[0]->GetComponentLocation();
        ArrowEnds.Reset();
        ArrowTime = GetWorld()->TimeSeconds;
        ArcherActionEnd = ArrowTime+.25f;
        for (int32 i=0; i<Count; ++i)
        {
            const FVector Ray = Direction.RotateAngleAxis((i-(Count-1)*.5f)*10.f,FVector::UpVector);
            AActor* TargetActor = nullptr;
            float Distance = 1000.f;
            for (auto* Enemy : NearbyEnemies(Origin,1000.f))
            {
                const FVector Offset = Enemy->GetActorLocation()-Origin;
                const float Along = FVector::DotProduct(Offset,Ray);
                if (Along > 0 && Along < Distance && (Offset-Ray*Along).Size2D() <= 65.f)
                {
                    TargetActor = Enemy;
                    Distance = Along;
                }
            }
            ArrowEnds.Add(TargetActor ? TargetActor->GetActorLocation() : Origin+Ray*Distance);
            if (TargetActor) HitEnemy(TargetActor,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability);
        }
    }
    else if (Ability == P::Pursuit)
    {
        if (auto* Enemy = MoveVictim.Get(); IsValid(Enemy) && FVector::Dist2D(Origin,Enemy->GetActorLocation()) <= AttackRange)
        {
            if (HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability))
                if (auto* Knight = Cast<ATrainingKnight>(Enemy))
                {
                    Knight->ApplyHeroControl(.75f,0,0,true);
                    if (Equipment->IsTank()) Knight->Taunt(3.f);
                }
        }
    }
    else
    {
        for (auto* Enemy : NearbyEnemies(Origin,400.f))
        {
            if (HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum),Ability))
                if (auto* Knight = Cast<ATrainingKnight>(Enemy)) Knight->ApplyHeroControl(1,0,0,false);
        }
        if (HasChoice(7)) QueueHits(Ability,nullptr,Origin,4,1.f);
    }
    MoveVictim.Reset();
}

void UHeroCombat::HealRose(float Amount, bool bOverflow)
{
    const float Excess = FMath::Max(0.f,Health + Amount - GetMaxHealth());
    Health = FMath::Min(GetMaxHealth(),Health+Amount);
    if (!bOverflow || !HasChoice(14) || Excess <= 0.f) return;
    const float Existing = bOverflowShield ? GetShieldPoints() : 0.f;
    if (!bOverflowShield && GetShieldPoints() > 0.f) return;
    ApplyShield(FMath::Min(.2f*GetMaxHealth(),Existing+Excess),5.f);
    bOverflowShield = true;
}

void UHeroCombat::PulseRose(bool bFinal)
{
    bForcedBrutal = bFinal && HasChoice(12);
    for (auto* Enemy : NearbyEnemies(Controller->GetPawn()->GetActorLocation(),600.f))
        HitEnemy(Enemy,FMath::FRandRange(25.f,35.f)*RankScale(Equipment->UltimateRank),P::Storm);
    bForcedBrutal = false;
}

void UHeroCombat::TickHeroStorm()
{
    const float Elapsed = GetStormElapsed();
    const auto& Data = HeroPower(P::Storm);
    auto* Hero = Controller->GetCharacter();
    if (IsRose())
    {
        while (StormTicks < 12 && Elapsed >= (StormTicks+1)*.5f)
            PulseRose(++StormTicks == 12);
        while (SignatureHeals < 6 && Elapsed >= SignatureHeals + 1.f)
        {
            ++SignatureHeals;
            HealRose(GetSignatureHealing(Equipment->UltimateRank),true);
        }
        if (Elapsed >= 6.f) StormStart = -1.f;
        return;
    }
    const float Angle = 2.f*PI*Elapsed/3.f;
    const FVector Position = StormCenter + FVector(600.f*FMath::Cos(Angle),600.f*FMath::Sin(Angle),0);
    Hero->SetActorLocation(Elapsed >= 3.f ? StormCenter : Position,true);
    while (StormTicks < 9 && Elapsed >= StormTicks/3.f)
    {
        ++StormTicks;
        for (auto* Enemy : NearbyEnemies(StormCenter,600.f))
        {
            bForcedBrutal = HasChoice(12) && !StormHits.Contains(Enemy);
            if (HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum)*RankScale(Equipment->UltimateRank),P::Storm))
                ++StormHits.FindOrAdd(Enemy);
            bForcedBrutal = false;
        }
    }
    if (Elapsed < 3.f) return;
    StormStart = -1.f;
    Hero->GetMesh()->SetVisibility(true,true);
    if (HasChoice(13)) { DashCharges = MaxDashCharges; StartOverclock(); }
    if (HasChoice(14))
    {
        for (const auto& Entry : StormHits)
            if (auto* Enemy = Entry.Key.Get(); IsValid(Enemy) && !Enemy->IsHidden())
                HitEnemy(Enemy,FMath::FRandRange(60.f,80.f)*RankScale(Equipment->UltimateRank),P::Storm);
        Energy = FMath::Min(GetMaxEnergy(),Energy+.3f*GetMaxEnergy());
    }
    StormHits.Reset();
}

void UHeroCombat::UpdateHeroPowers(float DeltaTime)
{
    const float Now = GetWorld()->TimeSeconds;
    auto* Hero = Controller->GetCharacter();
    TickHeroMove(DeltaTime);
    TickTimedHits();
    while (RegenTicks > 0 && Now >= RegenTick)
    {
        Health = FMath::Min(GetMaxHealth(),Health+.05f*GetMaxHealth());
        --RegenTicks;
        RegenTick += 1.f;
    }
    if (IsStormActive()) TickHeroStorm();
    if (UltimateBlast > 0 && Now >= UltimateBlast)
    {
        const auto& Data = HeroPower(P::Ultimate);
        for (auto* Enemy : NearbyEnemies(Hero->GetActorLocation(),1000.f))
            HitEnemy(Enemy,FMath::FRandRange(Data.Minimum,Data.Maximum)*RankScale(Equipment->UltimateRank),P::Ultimate);
        UltimateBlast = 0;
    }
    if (IsUltimateActive() && Now >= UltimateEnd) UltimateEnd = 0;
    if (IsRose())
    {
        if (bFrenzy)
        {
            while (BeamTick <= Now && Energy >= GetPowerCost(P::Rebound)*.25f)
            {
                Energy -= GetPowerCost(P::Rebound)*.25f;
                FireHeroShot(P::Rebound,nullptr);
                BeamTick += .25f;
            }
            if (Energy < GetPowerCost(P::Rebound)*.25f) bFrenzy = false;
        }
        const float Rise = UltimateBlast > 0 ? 160.f*FMath::Sin(PI*FMath::Clamp(UltimateBlast-Now,0.f,1.f)) : 0.f;
        const float Travel = RunStart >= 0 && Now-RunStart >= .75f ? 85.f : 0.f;
        Hero->GetMesh()->SetRelativeLocation(MeshOffset + FVector(0,0,FlightHeight+Rise+Travel));
    }
    if (IsHyper() && bMobileAim && !CanShootMoving()) { bMobileAim = false; Controller->StopMovement(); }
}
