#include "HeroCombat.h"
#include "HeroEquipment.h"

namespace
{
    // The slot IDs are serialized. Each roster member supplies their own power and talent data.
    constexpr FRoachPower HyperPowers[] = {
        {TEXT("Empty"),0,0,0,0,0,TEXT("")},
        {TEXT("Rapid Shot"),1,10,20,0,0,TEXT("Four shots per second. Restore 5% per shot. Hold Shift to fire without a target.")},
        {TEXT("Arrow Volley"),1,10,20,60,0,TEXT("Fire six arrows in a cone. Up to three hits per enemy. Hold to steer.")},
        {TEXT("Dash"),1,0,0,0,3,TEXT("Travel 10 m. Three charges, 3 seconds per charge.")},
        {TEXT("Piercing Shot"),2,25,40,75,0,TEXT("Pierce enemies along a 10 m line.")},
        {TEXT("Overclock"),8,0,0,0,25,TEXT("For 5 s, gain 50% attack speed and 150 movement speed. Fire while moving. Shift plants your feet.")},
        {TEXT("Pinning Arrow"),12,35,50,50,8,TEXT("Root one enemy for 2 s. Bosses resist the root.")},
        {TEXT("Slipstream"),4,10,20,40,6,TEXT("Move 6 m away from the cursor and fire three arrows toward it.")},
        {TEXT("Nano Reload"),6,0,0,0,15,TEXT("Restore 40% of maximum reserves.")},
        {TEXT("Breakaway"),10,0,0,0,0,TEXT("Hold for 0.75 s to double movement speed until release or attack.")},
        {TEXT("Ricochet"),15,30,45,65,6,TEXT("Bounce to three additional enemies within 5 m of the previous hit.")},
        {TEXT("Afterimage"),18,0,0,0,15,TEXT("Break control effects and leave a decoy for 3 s. Nearby enemies target it.")},
        {TEXT("Arrow Rain"),20,12,18,90,10,TEXT("Hit a 4 m area four times over 2 s.")},
        {TEXT("Split Second"),22,0,0,0,16,TEXT("Gain 20 percentage points of dodge chance for 4 s. First dodge restores a Dash charge.")},
        {TEXT("Deadeye"),25,45,120,100,8,TEXT("Hold for up to 1.5 s. Release to fire at 10 to 15 m. Damage increases with charge.")},
        {TEXT("Redline"),28,0,0,0,20,TEXT("For 6 s, move 3 m between attacks to empower your next arrow by 50% and regain 5% of reserves.")},
        {TEXT("Arrowstorm"),30,30,40,100,30,TEXT("Invulnerable for 3 s. Circle at 6 m and fire inward. Hit enemies inside three times per second.")},
        {TEXT("Faster Than Light"),60,2000,4000,0,300,TEXT("Fire while moving for free at 50% increased attack speed for 6 s. Finish with a strike within 10 m.")}
    };
    constexpr FRoachPower RosePowers[] = {
        {TEXT("Empty"),0,0,0,0,0,TEXT("")},
        {TEXT("Cosmic Bolt"),1,10,20,0,0,TEXT("Single-target blast at 10 m. Gain 5% power on hit.")},
        {TEXT("Steel Fist"),1,15,25,0,0,TEXT("Close in and strike. Gain 8% power on hit.")},
        {TEXT("Dash"),1,0,0,0,3,TEXT("Fly 10 m. Three charges, 3 seconds per charge.")},
        {TEXT("Heavy Impact"),2,35,50,40,0,TEXT("Strike with a reinforced fist. Living Fortress restores 1% maximum health on hit.")},
        {TEXT("Gravity Well"),8,25,35,60,12,TEXT("Pull enemies within 5 m toward the cursor. Bosses resist the pull.")},
        {TEXT("Inner Light"),12,0,0,0,15,TEXT("Restore 40% of maximum power.")},
        {TEXT("Flying Uppercut"),4,30,45,50,6,TEXT("Fly up to 10 m and knock enemies up for 0.75 s. Living Fortress taunts for 3 s.")},
        {TEXT("Twin Nova"),6,20,30,75,10,TEXT("Blast a forward cone. Deal 8–12 Power damage twice per second for 5 s. Recasts refresh. Living Fortress weakens enemies.")},
        {TEXT("Flight"),10,0,0,0,0,TEXT("Hold for 0.75 s to double movement speed. Release or attack to land.")},
        {TEXT("Meteor Drop"),15,45,65,80,10,TEXT("Fly up to 10 m and slam a 4 m area. Knock enemies down for 1 s.")},
        {TEXT("Stand Your Ground"),18,0,0,0,12,TEXT("Taunt within 8 m for 4 s. Reduce incoming damage by 20% for 5 s.")},
        {TEXT("Rift Beam"),20,15,22,60,0,TEXT("Hold to steer a 12 m beam through enemies. Four hits per second.")},
        {TEXT("Iron Guard"),22,0,0,0,15,TEXT("Absorb 30% of maximum health for 5 s. The breaking hit is fully absorbed.")},
        {TEXT("Event Horizon"),25,70,100,100,12,TEXT("Collapse a 5 m area after 1.5 s. Deal 25% more damage to enemies affected by Twin Nova.")},
        {TEXT("Counterforce"),28,25,35,50,18,TEXT("For 5 s, taking a hit triggers a 4 m shockwave, at most once per second.")},
        {TEXT("Violet Ascension"),30,25,35,100,30,TEXT("For 6 s, move and attack while your 6 m aura hits twice per second and restores health every second.")},
        {TEXT("Beyond the Veil"),60,2000,4000,0,300,TEXT("Rise for 1 s, then blast enemies within 10 m. For 6 s afterward attacks are free and deal 20% more damage.")}
    };
    static_assert(UE_ARRAY_COUNT(HyperPowers) == int32(EHeroAbility::Count));
    static_assert(UE_ARRAY_COUNT(RosePowers) == int32(EHeroAbility::Count));

    constexpr FRoachTalent HyperTalents[] = {
        {TEXT("Tight Grouping"),TEXT("Narrow Volley to 25 degrees. Each arrow deals 20% more damage.")},
        {TEXT("Run and Gun"),TEXT("Fire Rapid Shot and Volley while moving at full speed. Hold Shift to plant your feet.")},
        {TEXT("Covering Fire"),TEXT("Slipstream fires six arrows and reduces incoming damage by 15% for 3 s.")},
        {TEXT("Barbed Heads"),TEXT("Piercing Shot bleeds for 10–15 damage per second for 3 s. Repeated hits refresh.")},
        {TEXT("Quick Draw"),TEXT("Dash reduces Nano Reload cooldown by 2 s.")},
        {TEXT("Recycling"),TEXT("Ricochet restores 15 reserves per additional enemy, up to 45.")},
        {TEXT("Pinpoint"),TEXT("Deadeye reaches full charge in 0.75 s and deals 25% more damage at full charge.")},
        {TEXT("Second Wind"),TEXT("Afterimage heals 5% maximum health per second for 3 s.")},
        {TEXT("Tripwire"),TEXT("Arrow Rain slows enemies by 40% and reduces their damage by 10% for 6 s.")},
        {TEXT("Crossfire"),TEXT("Ricochet returns to its first target after bouncing.")},
        {TEXT("Momentum"),TEXT("Redline triggers after 2 m and lasts 9 s.")},
        {TEXT("Countershot"),TEXT("Dodge during Split Second to fire a free 30–45 damage arrow once per second.")},
        {TEXT("Perfect Storm"),TEXT("The first Arrowstorm hit on each enemy is a guaranteed Brutal Strike.")},
        {TEXT("Running Start"),TEXT("Arrowstorm restores all Dash charges and activates Overclock for 5 s when it ends.")},
        {TEXT("Reversal"),TEXT("Fire a 60–80 damage arrow at each enemy hit by Arrowstorm and restore 30% maximum reserves once.")}
    };
    constexpr FRoachTalent RoseTalents[] = {
        {TEXT("Dark Trace"),TEXT("Cosmic Bolt refreshes an active Twin Nova on its target.")},
        {TEXT("Follow Through"),TEXT("Steel Fist reduces the next Heavy Impact cost to 20.")},
        {TEXT("Protective Field"),TEXT("Rose and allies within Violet Ascension gain 15% damage reduction.")},
        {TEXT("Fault Line"),TEXT("Rift Beam widens and deals 20% more damage to enemies affected by Twin Nova.")},
        {TEXT("Second Lift"),TEXT("Flying Uppercut gains a second charge.")},
        {TEXT("Field Medic"),TEXT("Medkit restores 40% health and grants 10% damage reduction for 4 s. Cooldown remains 10 s.")},
        {TEXT("Collapse"),TEXT("Pull enemies into Event Horizon just before it detonates.")},
        {TEXT("Crater"),TEXT("Meteor Drop leaves a 4 m field dealing 12–18 damage per second for 4 s.")},
        {TEXT("Hold the Line"),TEXT("Stand Your Ground heals 5% maximum health per second for 5 s.")},
        {TEXT("Feedback"),TEXT("Inner Light grants 15% attack speed for 6 s.")},
        {TEXT("Hammerfall"),TEXT("Heavy Impact deals 40% more damage to knocked-up or knocked-down enemies.")},
        {TEXT("Retaliation"),TEXT("Counterforce restores 5% maximum power per pulse and weakens enemies for 6 s.")},
        {TEXT("Black Star"),TEXT("The final Violet Ascension pulse is a guaranteed Brutal Strike.")},
        {TEXT("Supernova"),TEXT("Heavy Impact triggers an extra 25–35 damage pulse during Violet Ascension, once per second.")},
        {TEXT("Overflow"),TEXT("Excess signature healing becomes a shield up to 20% of maximum health for 5 s.")}
    };
}

const FRoachPower& UHeroCombat::HeroPower(EHeroAbility Ability) const
{
    if (IsHyper()) return HyperPowers[int32(Ability)];
    if (IsRose()) return RosePowers[int32(Ability)];
    return Power(Ability);
}

const FRoachTalent& UHeroCombat::HeroTalent(int32 Index) const
{
    if (IsHyper()) return HyperTalents[Index];
    if (IsRose()) return RoseTalents[Index];
    return Talent(ERoachTalent(Index));
}
