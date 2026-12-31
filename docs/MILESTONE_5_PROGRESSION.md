# Milestone 5 — Roach progression and powers

## Player progression

- Maximum level is 60.
- XP required for level `L` is `2000 * 1.75^(L - 1)`.
- The Training Room milestone quest grants 1,500 XP immediately on turn-in.
- Level-ups happen as soon as the XP threshold is reached.
- Progression includes level, XP, quest state, inventory, equipped gear, attributes, and Blings.
- A reset-progress menu action restores the level-1 starting state.

## Attributes

Attributes are Constitution, Strength, Dexterity, Speed, Power, and Intelligence.
Roach starts with `3 / 2 / 2 / 3 / 1 / 1` in that order. Speed and Constitution are his preferred attributes, each contributing 5% base attack damage before other modifiers.

Secondary mappings:

- Constitution: health and defense
- Strength: physical damage and Brutal Strike damage rating
- Dexterity: critical strike chance and dodge rating
- Speed: movement speed and attack speed
- Power: ability damage and critical hit damage rating
- Intelligence: energy capacity and regeneration

Gear can roll only Roach-appropriate attributes. Standard rolls are 1–3 points. Set pieces may roll higher values. Scurry boots may roll 1–7 Speed and always roll at least 1.

## Quest loop

The Main Base quest giver starts “Complete the Training Room.” Defeating the final boss creates a return portal and a turn-in NPC. Turning in the quest grants 1,500 XP and completes the milestone.

## Powers page

`P` opens the non-pausing Powers page. It presents Scurry, Carapace, and Talents & Traits nodes. Unlocked powers can be dragged onto the action bar only while out of combat. The unlock levels are 1, 2, 4, 6, 8, 10 (travel), 12, 14, 16, 18, 20, 22, 24, 26, 28, and 30 (signature). Talent levels are 34, 38, 42, 46, 52, 56, and 60 (ultimate).

Scurry contains Basic Punch, Power Punch, Scurry Storm, Frenzied Assault, and the level-10 travel power. Scurry Storm lasts 2 seconds, costs 50 energy, has a 12-second cooldown, and deals 30–40 base damage. Frenzied Assault is held while energy is available, drains 60 energy per second, attacks four times per second, and grants +150 flat movement speed and +50% attack speed.

## Set direction

Scurry is damage and movement focused. Carapace is damage focused with health, defense, and shield improvements. Both sets have progressive bonuses at 2, 3, 4, and 6 pieces. Scurry’s 6-piece bonus is +25% movement speed.

## Combat feedback

Critical damage numbers are orange. Brutal Strike numbers are red. Both use comic-book lettering with a black stroke, randomized nearby spawn positions, slow upward movement, fade-out, and overlap reduction.
