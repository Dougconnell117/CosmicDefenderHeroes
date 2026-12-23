# Architecture Notes

> This document is intentionally lightweight until the engine and first playable slice are selected.

## Current principle

Game rules should be kept separate from presentation and engine plumbing wherever the chosen technology makes that practical. The rules module should expose a small interface that can be exercised without rendering, input devices, or a running game world.

## Planned seams

- **Input seam:** translates platform or engine input into game intentions.
- **Rules seam:** resolves movement, combat, health, abilities, and other deterministic game outcomes.
- **Presentation seam:** turns state changes into animation, effects, sound, and UI.
- **Persistence seam:** saves and restores player-owned progression when required.

These are planning seams, not implementation commitments. They should only become separate modules when the first playable slice demonstrates that the variation or testing value justifies them.

## Decisions

No engine-specific architecture decisions have been made yet.
