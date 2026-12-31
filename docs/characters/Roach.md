# Roach

> **Status: LOCKED DESIGN**
>
> This document records the approved Roach design supplied by the project owner. Changes require an explicit design decision; do not reinterpret the visual identity or replace the character with a placeholder.

## Identity

- **Name:** Roach
- **Role:** Melee brawler
- **Universe:** Cosmic Defender Heroes
- **Ownership:** Original project character
- **First playable hero:** Yes, for the initial prototype

## Canonical visual design

The supplied reference image is the canonical visual reference for Roach.

Locked visual traits:

- Brown insect-inspired full-body suit
- Large green visor covering the eyes
- Two long segmented antennae
- Brown insect-shell backpack or carapace silhouette
- Layered shoulder armor
- Brown utility belt
- Dark gloves
- Dark lower-leg cuffs and heavy boots
- Bold dark `R` emblem on the chest
- Strong, broad-shouldered heroic silhouette
- Stylized comic-book rendering with clean outlines and warm brown/orange colors

Do not change the character into a literal realistic cockroach, a generic armored soldier, or a different color scheme without approval.

## Core powers

Roach has:

- Enhanced strength
- Enhanced speed
- Shield absorbs poison damage at half the normal point cost
- Radiation immunity
- Melee-focused combat
- Dash-based mobility
- Defensive abilities for dangerous situations

## Level-1 tutorial kit

Roach starts every new character at level 1.

At level 1:

- **Left click:** basic melee attack; generates Energy. Holding left click through a kill resumes movement toward the cursor. Click a drop separately to collect it. Roach starts with 500 of 500 Energy.
- **Right click:** dash
- **A:** stronger power punch; spends Energy
- **M:** medkit restores 30% of maximum health with a 10-second cooldown. It requires missing health and a fresh press.

The action bar dims an ability to 60% when its own cooldown prevents use or its resource cost exceeds the available amount. Only individual cooldowns show a countdown. Shared attack timing leaves basic resource generators bright. Power Punch dims below 30 Energy. Dash shows a timer only when all charges are spent.

At level 2:

- **S:** damage-absorbing shield becomes available
- The shield defaults to the third ability slot
- Level 1 leaves S empty outside TrainingRoom, where the shield is available for testing. The shield fits close to Roach’s body.
- Shield lasts five seconds and starts a twelve-second cooldown on cast. Its capacity is 30% of max health. A hit that breaks the shield is fully absorbed. Subsequent hits damage health, including poison.
- The translucent, egg-shaped shield refracts light and flashes warm gold on cast. Over half a second it fades to a faint, slowly pulsing rim.
- A separate gold bar shows remaining shield capacity above the reserved XP strip and action bar. The red health ring stays visible.
- The lower XP bar divides the level into ten segments. The thin blue bar above it shows progress through the current segment. Health and energy show current and maximum values inside their rings.
- A top-center notification reads: **New power available — Press P to review.**

The long-term kit will contain roughly 20 abilities, with eight assignable ability slots:

`Left Click | A | S | D | F | G | H | Right Click`

Unlocked powers populate the player's available Powers page. The player may rearrange them while the Powers page is open. Keybindings are also configurable from the options menu.

## Long-term progression

- Two power trees:
  - **Brawler / Mobility**
  - **Defensive Adaptation**
- Passive talents will be added later.
- Signature ability unlocks at level 30.
- Ultimate ability unlocks at level 60.
- Full progression is outside the first playable slice.

## Equipment

Roach has exactly six equipment slots:

1. Weapon
2. Head
3. Chest
4. Belt
5. Boots
6. Trinket

Pressing **C** opens the character equipment page, displaying Roach's stats and equipment slots.

The sheet stays live. Open **Test vendor**, select an item and choose **Take**. In **Backpack**, select the item and choose **Equip**. A replacement returns the previous piece to the backpack. Select equipped gear to inspect or unequip it. Hold **Alt** over a backpack or vendor item to see the equipped and hovered pieces side by side. Each row shows the item's value and the hovered card shows the net change including set bonuses. Green indicates a gain and red a loss. Gear stays with the local player during portal travel.

The test vendor carries every slot at all six qualities, plus one Carapace set piece per slot. Common is grey, Uncommon green, Rare blue, Superior gold, Epic purple and Legendary orange. Set pieces use red regardless of quality. Common, Uncommon, Rare, Superior, Epic and Legendary have one through six distinct stat lines. Weapons always roll Weapon Damage, boots always roll Movement Speed and trinkets usually roll Weapon Damage. The test Carapace set uses Rare stat rolls and consists of Fists, Helmet, Chest, Belt, Boots and Shell. Its cumulative bonuses are +5 Weapon Damage at two pieces, +100 Deflect Rating at four, and +100 Brutal Strike Rating at six.

The HeroEquipment section in DefaultGame.ini controls Roach's starting stats. Flat Weapon Damage adds to the punch roll before a critical strike multiplies it by 150% or a brutal strike multiplies it by 300%. Brutal rolls only follow a critical hit. Gear recovery triggers once per successful attack, including a cleave. Basic Punch also generates its base 22 Energy.

Ratings use rating / (rating + curve), initially with 900 for each curve. Dodge avoids the hit, Defense reduces damage, and Deflect halves the remainder and reflects that half. For testing, these resolve before Shield. Set bShieldFirst to True to test absorption before those checks.

## First Training Room encounter

The Training Room contains three Skeleton Knights from *Justice's Lore*:

1. Normal Skeleton Knight
2. Strong Skeleton Knight with a blue glowing aura
3. Elite Skeleton Knight with a glowing aura and 10% increased size

They occupy different areas of the map and use the same basic melee behavior in the first prototype.

- For testing, each knight launches three XP orbs, two gear items and one Bling in a short outward arc. Pickup starts after landing.
- XP orbs move toward a living hero within 240 cm. Each grants 1.5% of a level, or 4.5% per knight.
- A sparkling pile of four to six silver and gold coins counts as one Bling. Click gear and Blings to collect them. The character sheet shows the current Blings balance.

## Downed and respawn behavior

When Roach reaches zero health:

- He kneels in a downed state.
- Click the respawn prompt or press Enter to return to the entrance immediately. The 30-second countdown also triggers respawn when it expires.
- The countdown leaves time for future ally revives.
- Roach respawns with full health and energy. Surviving knights return to their starting positions with their current health. Defeated knights stay down.
- The encounter does not reset on respawn.
- The encounter only resets if the player leaves the Training Room.
- Before leaving in a state that will reset the encounter, the game must display a warning.

## Loot persistence

- Gear remains on the ground for six minutes if not picked up. Click the glowing cutout to collect it.
- The weapon, head, chest, belt, boots and trinket use Roach's fists, helmet, chest armor, belt, boots and shell. The sheet background and pickup glow show quality. Red takes precedence for set items.
- XP disappears after one minute.
- Test orbs retain their full value until they expire.
- Gear and Blings must be manually picked up.
- A future menu option may enable automatic Blings pickup.
