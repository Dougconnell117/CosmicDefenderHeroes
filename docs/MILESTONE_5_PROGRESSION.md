# Milestone 5 — Roach progression and powers

## Player progression

- Maximum level is 60.
- XP required for level `L` is `2000 * 1.75^(L - 1)`.
- The Training Room milestone quest grants 1,500 XP immediately on turn-in.
- Level-ups happen as soon as the XP threshold is reached.
- Progression includes level, XP, quest state, inventory, equipped gear, attributes, and Blings.
- A reset-progress menu action restores the level-1 starting state.

## Attributes

Attributes are Constitution, Brawn, Dexterity, Speed, Power, and Brain.
Each hero gets a starting profile based on their design. Roach starts with `3 / 2 / 2 / 3 / 1 / 1` in that order. Speed and Constitution are his primary attributes at 3, Brawn and Dexterity are secondary at 2, and Power and Brain start at 1. Each point of Speed or Constitution adds 5% base attack damage before other modifiers. Define the next hero's profile when designing that hero.

Critical and Brutal Strike ratings use diminishing returns. Roach starts with 5% crit chance. Critical rating adds `50% × rating / (rating + 500)`. After a critical hit, Brutal rating converts it to a Brutal with probability `50% × rating / (rating + 400)`. These curves are tunable.

Secondary mappings:

- Constitution: health and defense
- Brawn: physical damage and Brutal Strike damage rating
- Dexterity: critical strike chance and dodge rating
- Speed: movement speed and attack speed
- Power: ability damage and critical hit damage rating
- Brain: energy capacity and regeneration

Gear can roll only Roach-appropriate attributes. Standard rolls are 1–3 points. Set pieces may roll higher values. Scurry boots may roll 1–7 Speed and always roll at least 1.

## Quest loop

The Main Base quest giver starts “Complete the Training Room.” Defeating the final boss creates a return portal and a turn-in NPC. Turning in the quest grants 1,500 XP and completes the milestone.

## Powers page

`P` opens the non-pausing Powers page. It presents Scurry, Carapace, and Talents & Traits nodes. Unlocked powers can be dragged onto the action bar only while out of combat. The unlock levels are 1, 2, 4, 6, 8, 10 (travel), 12, 15, 18, 20, 22, 25, 28, and 30 (signature). Talent levels are 32, 38, 44, 50, 56, and 60 (ultimate).

Scurry contains Basic Punch, Power Punch, Scurry Storm, Frenzied Assault, and the level-10 travel power. Scurry Storm lasts 3.5 seconds, costs 50 energy, has a 30-second cooldown, and deals 30–40 base damage per hit at rank 1. Roach is invulnerable during the run. The 2–10 meter ring hits three times per second for up to 11 hits per enemy. The center hits once. Aftershock adds one finishing hit. Frenzied Assault is held while energy is available, drains 60 energy per second, attacks four times per second, and grants +150 flat movement speed and +50% attack speed.

The level 60 ultimate, After the End, uses U. For six seconds Roach cannot die or receive healing. Incoming damage is stored before mitigation. At expiry the blast strikes all enemies within 10 meters, applying the stored damage to each attacker, then restores full health and energy. Cooldown is five minutes. The rank-1 base hit is 2,000–4,000.

Ultimate ranks 1–20 multiply signature, Aftershock, and ultimate base damage by 1.15 per upgrade. Each upgrade is a universal consumable. The provisional drop rate is one in 10,000 knight defeats. The separate store currency is undecided.

## Set direction

Scurry is damage and movement focused. Carapace is damage focused with health, defense, and shield improvements. Both sets have progressive bonuses at 2, 3, 4, and 6 pieces. Scurry’s 6-piece bonus is +25% movement speed.

## Combat feedback

Critical damage numbers are orange. Brutal Strike numbers are red. Both use comic-book lettering with a black stroke, randomized nearby spawn positions, slow upward movement, fade-out, and overlap reduction.
