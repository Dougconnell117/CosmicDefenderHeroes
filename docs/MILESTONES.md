# Milestones

> **Status: approved milestone plan**
>
> These milestones build one playable vertical slice. Each milestone must pass its acceptance criteria before dependent work begins.

## Milestone 1 — Unreal Foundation

**Goal:** Create a launchable Unreal Engine 5.9 project with the initial level structure.

**Scope:**

- Create the Third Person Blueprint project.
- Establish Blueprint-first conventions and domain-oriented Content folders.
- Configure Enhanced Input.
- Create grayboxed Main Base and Training Room levels.
- Add temporary portal travel between the two levels.
- Establish the initial build and play-test workflow.

**Acceptance criteria:**

- The project launches successfully.
- The player can enter the Main Base.
- A temporary portal moves the player to the Training Room.
- A temporary return portal moves the player back to the Main Base.
- Graybox geometry provides clear navigation through both levels.
- No final art is required.

### Portal play test

Build the `CosmicDefenderHeroesEditor` target for Win64 Development and launch the project in Unreal 5.9. Use Play in Editor from MainBase.

1. Walk through the portal. The player should stay in MainBase.
2. Left-click the portal. TrainingRoom should load at the `FromMainBase` Player Start.
3. Left-click the return portal. Check the encounter reset warning and choose **Stay**. Verify that movement still works in TrainingRoom.
4. Click the portal again and choose **Return to Main Base**. Check that the player arrives at `FromTrainingRoom` with the portal visible and clear of the spawn point.

Both levels use `BP_LevelPortal`. Set `DestinationLevel` to the full map package path under `/Game/Levels` and `DestinationSpawnTag` to the destination's Player Start Tag. Unreal uses the default spawn selection if the tag is empty or missing. The native `LevelPortal` parent handles clicks, the confirmation popup, and travel. The Blueprint owns the visual and the visibility trace box.

**Depends on:** None.

## Milestone 2 — Roach Movement and Camera

**Goal:** Make Roach controllable in the grayboxed levels.

**Scope:**

- Add the approved Roach design as the gameplay target, using a temporary 3D placeholder where the final model is unavailable.
- Implement left-click click-to-move through Unreal navigation.
- Left-clicking an enemy creates an attack intent and moves Roach into valid range.
- Implement the elevated third-person camera.
- Lock the camera to a fixed direction.
- Support zoom in and out only; no camera orbit.
- Add collision and navigation constraints.
- Build the first HUD shell:
  - Health on the left
  - Energy/radial resource on the right
  - Eight ability slots across the center
- Establish default slot layout:
  - Left click, A, S, D, F, G, H, Right click

**Acceptance criteria:**

- Roach moves to a clicked ground location.
- Roach stops appropriately at navigation and collision limits.
- The camera follows Roach from the fixed approved direction.
- Zoom works in and out.
- The HUD remains readable during movement.
- The project can be manually tested in both levels.

### Movement and camera play test

Use the existing Top Down character until the Roach mesh is available. The intended rig is `SK_Mannequin` with `ABP_Unarmed`. In each map, click the ground, hold and drag to steer, then release to finish the path. Check that clicking a portal still opens its travel flow.

The camera follows immediately at −50° pitch and 45° yaw. Scroll from the default 1,400 cm to the 840 cm and 1,960 cm limits. Check the health bar, Energy ring, and eight key labels while moving. The resource displays are static for this milestone.

For targeting, use an actor tagged `Enemy` that blocks Visibility. Clicking it should retain the target and stop the player within 150 cm. Damage and repeated attacks belong to Milestone 3.

**Depends on:** Milestone 1.

## Milestone 3 — Roach Combat Core

**Goal:** Deliver responsive level-1 Roach combat.

**Scope:**

- Implement basic melee attack on left-click.
- Holding an attack input repeats the ability at its normal interval while its cost is affordable. Charged abilities require a fresh press for each use.
- Implement Attack Speed as a data-driven repeat-interval variable.
- Implement Energy generation from basic melee attacks.
- Implement Energy-spending power punch on A.
- Implement dash on right-click in the mouse direction.
- Allow dash to pass through enemies; enemies do not body-block Roach.
- Implement health, damage, attack range, cooldowns, and hit validation.
- Use shared range calculations for melee and future ranged abilities.
- Add hit animations, damage feedback, health reduction, Energy feedback, and cooldown feedback.
- Preserve configurable ability slots and keybindings.

**Acceptance criteria:**

- Roach can defeat a temporary test target using melee and the power punch.
- Basic attacks generate Energy.
- The power punch spends Energy and cannot fire without sufficient Energy.
- Holding basic attack repeats according to Attack Speed.
- Dash travels in the mouse direction and can pass through enemies.
- Combat feedback is readable and consistent.
- No final ability effects are required.

### Combat play test

Start in Training Room. The stationary practice target is the cylinder beside the return portal. It starts at 10,000 health and resets three seconds after defeat. Enemy health bars appear at the top center at 50% opacity during combat and 100% when hovering over the enemy.

1. Roach starts at 500 Energy. Hold A on the dummy until Energy falls below 30. A further press flashes the Energy ring without damage.
2. Click the target once. Roach approaches to within 150 cm and lands one hit for 10–20 damage and 22 Energy. Energy caps at 500.
3. Hold left-click for two more hits. The default Attack Speed interval is 0.6 seconds. Release to stop repeating.
4. Press A with at least 30 Energy. Each Power Punch spends 30 Energy and sends a short brown shockwave 180 cm forward in a 60° cone. Each enemy in the cone takes 15–30 damage once unless a wall blocks the hit.
5. Right-click toward the target. The dash covers 1,000 cm in 0.45 seconds, passes through the target, and stops at walls. Use all three charges in succession as each animation ends. The HUD shows the available charges. One charge returns every three seconds, so an empty set takes nine seconds to refill from the first dash.

Gear and talents can later increase dash recharge speed. The base value is three seconds per charge. Recharge bonuses should affect the refill rate independently of the dash animation.

Hold left-click through a dash and aim at the ground to resume walking or at an enemy to resume attacking. Release before the dash ends to stop. Portals require a fresh click.

Hold Left Shift while using a melee attack to swing toward the cursor without moving. Only an enemy in range can take damage or generate Energy. Release Shift while holding left-click to resume normal movement or pursuit.

The `HeroCombat` section in `Config/DefaultGame.ini` defines the eight slots, keys, damage, range, Energy and timing. The HUD reads those bindings directly. The first three attacks cycle through Manny's unarmed clips. Navigation and the swept dash control movement during combat.

**Depends on:** Milestone 2.

## Milestone 4 — Training Room Encounter

**Goal:** Build the first real enemy encounter in the Training Room.

**Scope:**

- Build the plywood military-style Training Room.
- Add three fixed encounter areas.
- Enter from Main Base into a staging area with the return portal and passive dummy. The white knight guards the hallway into the medium room. The blue knight guards the four white beams with red halos at the entrance to the larger elite room.
- The hallway remains passable. The laser grid blocks movement and dashes until the blue knight dies, then stays open for the rest of the encounter.
- Implement the Skeleton Knight enemy behavior:
  - Short aggro range
  - Navigation-based pursuit
  - Melee attack in range
  - Hit reaction
  - Defeat state
  - Leash and return to original area
- Create data-driven enemy tiers:
  - White Trash
  - Green Mob
  - Blue Henchmen
  - Purple Enforcer
  - Yellow Villain
  - Orange Mini-boss
  - Red Super Villain
- Implement the first three variants:
  - White normal Skeleton Knight
  - Blue strong Skeleton Knight with blue aura
  - Yellow elite Skeleton Knight with glow and 10% increased size
- Add top-center target display:
  - Enemy name above the bar
  - Name color based on enemy tier
  - Red health bar
  - Affixes beneath the bar
- Create the affix extension point without adding active affixes yet.
- Add initial XP drops and tier-aware reward hooks.

### Encounter tuning and play test

The seven tier definitions live in the TrainingKnight section of DefaultGame.ini. All three knights use the same Mixamo Warrior rig, in-place run, slash, impact and death clips. Each detects Roach within 6 m with line of sight, winds up for 0.7 seconds and swings every 1.8 seconds. Retreat beyond 10 m from its home position to make it return and recover full health.

| Knight | Health | Damage | XP drop |
| --- | ---: | ---: | ---: |
| White | 120 | 8 | 40 |
| Blue | 240 | 12 | 60 |
| Yellow elite | 450 | 20 | 100 |

Check that the white knight stays defeated and the grid remains closed. Walk and dash into the grid to verify collision. Defeat the blue knight, cross the opening, and use Shield and timed dashes to evade the elite's swings. Each defeat creates one tier-valued XP orb. XP collection and leveling are part of Milestone 5.

**Acceptance criteria:**

- Three Skeleton Knights occupy separate areas of the Training Room.
- Each can detect and chase Roach only within its short aggro range.
- Each attacks in melee range.
- Each returns to its area when Roach leaves the leash range.
- The variants are visually distinguishable.
- The target health display shows the required name, color, health, and affix area.
- All three can be defeated.

**Depends on:** Milestone 3.

## Milestone 5 — Progression, Loot, and Equipment

**Goal:** Add level 2, rewards, gear, and Roach’s equipment interface.

**Scope:**

- Implement XP orbs:
  - XP always drops
  - Orbs attract toward Roach within pickup range
  - XP disappears after one minute
  - XP shrinks and loses value every ten seconds
- Give enough XP from the normal and blue Skeleton Knights to reach level 2.
- On level 2:
  - Unlock Roach’s shield
  - Place it in slot S, the third slot
  - Flash a particle effect on Roach
  - Display temporary non-clickable text: “New power available — Press P to review.”
- Implement the shield:
  - Five-second duration
  - Twelve-second cooldown
  - Absorb damage up to 30% of max health, including the entire breaking hit
  - Twice as effective against poison damage
- Implement Blings and manual pickup.
- Implement gear drops:
  - Any enemy can drop gear at a lower chance
  - The elite guarantees one gear item
  - First-slice gear is Roach-appropriate
  - Future off-hero gear can use a much smaller chance, approximately 10%
- Implement six gear slots:
  - Weapon
  - Head
  - Chest
  - Belt
  - Boots
  - Trinket
- Gear never changes the character’s visual appearance.
- Implement item-level scaling:
  - Usually matches character level
  - Can drop up to five levels above current character level
  - Extremely rare max-level gear is supported later
  - Primary stats use item-level ranges
  - Random secondary stats use item-level ranges
- Implement C to open the character equipment page.
- Allow manual gear pickup, inspection, and equipping.

**Acceptance criteria:**

- Roach reaches level 2 through the first two enemy rewards.
- The shield unlocks with the required flash, notification, slot placement, duration, and cooldown.
- XP, Blings, and gear follow their pickup and despawn rules.
- The elite guarantees gear.
- Gear remains visible on the ground for six minutes.
- The character page displays Roach’s stats and six gear slots.
- A picked-up gear item can be equipped and changes applicable stats.
- Gear does not alter Roach’s appearance.

**Depends on:** Milestone 4.

## Milestone 6 — Base Loop and Vertical Slice

**Goal:** Complete and verify the full first playable loop.

**Scope:**

- Implement the Main Base as a minimal safe hub.
- Add a physical basic vendor.
- Add a physical 30-slot bank.
- Add the Powers page opened by P.
- Allow unlocked powers to be assigned and rearranged across the eight slots.
- Add configurable keybindings through the options menu.
- Implement portal travel:
  - Base to Training Room
  - Training Room back to Base
- Implement downed behavior:
  - Roach kneels at zero health
  - Respawn timer appears
  - Future ally revival is supported by the state model
  - Respawn returns Roach to the Training Room spawn point
  - The encounter does not reset on respawn
  - Leaving the Training Room resets the encounter after a warning
- Add final first-slice reward and completion flow.
- Perform an end-to-end manual playthrough.
- Fix blocking issues and apply only first-slice polish.

**Acceptance criteria:**

- A player can complete Base → Training Room → combat → loot/equipment → portal → Base.
- The vendor and 30-slot bank are physically usable.
- The Powers page opens with P and supports ability assignment.
- The equipment page opens with C and supports gear management.
- Downed and respawn behavior works without resetting the encounter.
- Leaving the Training Room displays the reset warning.
- The complete loop passes a manual playtest without blocking gameplay errors.

**Depends on:** Milestone 5.

## Global scope boundaries

These remain outside the first vertical slice:

- Permanent save/load and account progression
- Full level 30 signature and level 60 ultimate systems
- Complete two-tree power progression
- Passive talents
- The full 20-ability Roach kit
- Co-op networking and live ally revival
- Complex loot comparison and filtering
- Full vendor economy
- Large open-world mission structure
- Console support
- Final performance optimization

## Milestone workflow

Each milestone should be tracked as a GitHub Issue with:

- Clear scope
- Dependencies
- Acceptance criteria
- A manual verification checklist
- Any newly discovered decisions recorded in the decision log
