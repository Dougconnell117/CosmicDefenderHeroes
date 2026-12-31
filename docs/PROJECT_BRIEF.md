# Project Brief

> **Status: approved foundation**
>
> This brief records the shared understanding for the first playable slice. It is the baseline for milestone planning.

## 1. Product identity

- **Working title:** Cosmic Defender Heroes ARPG
- **One-sentence description:** An original third-person superhero action RPG where players build and fight as a roster of owned heroes through real-time combat, powers, gear, and progression.
- **Primary player fantasy:** Control a distinctive super-powered hero and feel increasingly capable through responsive combat and meaningful power customization.
- **Reference experiences:** Marvel Heroes and Diablo-style loot/progression, adapted into an original universe and an elevated third-person action-RPG camera.

## 2. Player experience

- **Camera and perspective:** Elevated third-person action-RPG camera, locked to the player with zoom in/out only and a fixed viewing direction for the first slice.
- **Core gameplay loop:** Start at the base, prepare through the vendor/bank/Powers page, enter a mission through a portal, fight enemies, collect XP/orbs/Blings/gear, equip rewards, and return to the base.
- **Expected session length:** Short tutorial-sized session for the first slice.
- **Initial mode:** Single-player first, while preserving interfaces needed for future co-op and ally revival.
- **Input:** Keyboard and mouse first. Default controls are click-to-move, left-click basic attack, right-click dash, and configurable ability bindings.

## 3. Technology choices

- **Engine:** Unreal Engine
- **Engine version:** 5.9
- **Primary implementation:** Blueprint-first, using Enhanced Input and data-driven ability definitions. C++ is deferred until a clear need appears.
- **Target platform:** Windows PC first
- **Source-control host:** GitHub — Dougconnell117/CosmicDefenderHeroes
- **Initial level structure:** Separate Main Base and Training Room Unreal levels connected by portals.
- **Persistence:** Milestone 5 adds permanent local save/load for progression, inventory, gear, attributes, quest state, and Blings. The player can reset progression from the menu.

## 4. First playable slice

The player begins in the Main Base as Roach, uses the portal, completes the Training Room tutorial, collects rewards, and returns to the base.

### Player can

- Move with left-click click-to-move.
- Attack an enemy with left-click.
- Dash with right-click.
- Use an Energy-spending power punch with A.
- Reach level 2 and unlock the shield on S.
- Open the Powers page with P.
- Open the equipment page with C.
- Assign and rearrange unlocked powers across eight ability slots.
- Change keybindings through the options menu.
- Collect XP/resource/health orbs, Blings, and gear.
- Equip a gear item.
- Interact with the base vendor and 30-slot bank.

### Encounter

The Training Room is a plywood military-style preparation facility. It contains three Skeleton Knights from Justice's Lore in separate areas:

1. One normal Skeleton Knight
2. One strong Skeleton Knight with a blue glowing aura
3. One elite Skeleton Knight with a glowing aura and 10% increased size

They share basic melee behavior in the first prototype.

### Progression and rewards

- Every hero starts at level 1.
- Roach starts with basic melee, dash, and power punch.
- Defeating the normal and strong Skeleton Knights provides enough XP to reach level 2.
- Level 2 unlocks Roach's damage-absorbing shield.
- The shield defaults to the third ability slot.
- A top-center notification says: **New power available — Press P to review.**
- XP always drops.
- Orbs move toward the player within pickup range.
- Blings and gear require manual pickup. A future option may enable automatic Blings pickup.
- Each enemy can drop gear at a lower chance; the elite guarantees one gear item.
- The first gear reward is random and Roach-appropriate.
- Future loot may drop gear for other heroes at a much smaller chance, approximately 10%.

### Completion

The first slice is successful when the player can:

1. Enter the Training Room from the base.
2. Complete the movement and combat instruction.
3. Defeat all three Skeleton Knights.
4. Reach level 2 and use the shield.
5. Collect rewards and manually pick up gear and Blings.
6. Open the equipment page and equip gear.
7. Enter the return portal.
8. Return to the Main Base.
9. Interact with the vendor and bank.

### Defeat behavior

- Roach kneels in a downed state at zero health.
- A respawn timer allows future allies to revive him.
- If he respawns, he returns to the Training Room spawn point.
- The encounter does not reset on respawn.
- Leaving the Training Room resets the encounter and must display a warning first.

## 5. Initial HUD and systems

The HUD is an original design inspired by the supplied action-RPG reference:

- Health display on the left
- Energy/radial resource display on the right
- Eight ability slots across the center:
  - Left click
  - A
  - S
  - D
  - F
  - G
  - H
  - Right click
- Powers not assigned to a slot remain available through the Powers page.
- Empty slots remain blank until assigned.

Required first-slice systems:

- [x] Click-to-move and player input
- [x] Basic melee combat
- [x] Energy generation and spending
- [x] Dash
- [x] Shield unlock and cooldown
- [x] Enemy behavior and variants
- [x] Health, damage, downed state, and respawn
- [x] Fixed-direction zoomable camera
- [x] HUD feedback and notifications
- [x] XP and orb drops
- [x] Blings and gear drops
- [x] Six-slot equipment page
- [x] Powers page and slot assignment
- [x] Vendor and 30-slot bank
- [x] Base/Training Room portal travel
- [ ] Permanent save/load

## 6. Content constraints

- **Original content:** The characters, settings, and universe belong to the project owner. The planned roster contains approximately 224 original characters and settings.
- **Approved first character:** Roach. See [docs/characters/Roach.md](characters/Roach.md).
- **Approved enemy reference:** Skeleton Knight from Justice's Lore.
- **Asset policy:** Use owned original content or properly licensed/approved free assets. Do not use unlicensed Marvel or other copyrighted game assets.
- **Art direction:** Stylized comic-book superhero presentation with clear silhouettes, readable effects, and a plywood military training-room environment for the first level.
- **Performance target:** To be defined during the Unreal project setup.
- **Accessibility:** Configurable keybindings are required from the beginning.

## 7. Development practice

- **Testing strategy:** Manual end-to-end playthrough of the complete first-slice loop, with automated tests added where the chosen implementation makes them practical.
- **Definition of done:** The player can complete the base → Training Room → combat → loot/equipment → portal → base loop without blocking gameplay errors.
- **Review cadence:** Review each complete playable slice before expanding scope.
- **Scope approval:** Project owner approval is required for changes to locked characters, settings, or the first-slice success criteria.

## Explicitly out of scope for the first slice

- Permanent saving and account progression
- Full level 30 signature and level 60 ultimate systems
- Complete two-tree power progression
- Passive talent system
- Full 20-ability hero kit
- Co-op networking and live ally revival
- Complex loot comparison/filtering
- Full vendor economy
- Large open world or mission map
- Console support
- Final performance optimization
