# AGENTS.md

## Project

This repository is the working project for **Cosmic Defender Heroes ARPG**.

## Working rules

- Keep project decisions in `docs/` rather than burying them in implementation notes.
- Do not create engine-specific code until the engine and target platforms are recorded in `docs/PROJECT_BRIEF.md`.
- Prefer small, deep modules with a narrow interface and clear ownership of game rules.
- Keep generated files and temporary experiments out of source directories.
- Put generated exports in `outputs/` and temporary files in `work/`.
- Do not commit credentials, local machine settings, build output, or imported third-party binaries unless explicitly approved.
- Before changing an existing area, inspect the current files and preserve unrelated user work.

## Definition of ready for milestone planning

Milestones can be written after the project brief records:

1. The game's high-level premise and player experience.
2. Engine, language, target platforms, and source-control expectations.
3. The first playable slice and its success criteria.
4. The initial content and technical constraints.
5. The testing and review approach.

## Agent skills

### Issue tracker

Issues and specs live in GitHub Issues for `Dougconnell117/CosmicDefenderHeroes`. See `docs/agents/issue-tracker.md`.

### Triage labels

Use the canonical category and state vocabulary. See `docs/agents/triage-labels.md`.

### Domain docs

This is a single-context repository. Use `GLOSSARY.md` and `docs/adr/`. See `docs/agents/domain.md`.

### Planning and design

Before defining milestones, features, systems, or architecture, use the Matt Pocock grilling workflow to interview the user and expose unresolved decisions.

- Use the general grilling workflow for alignment and stress-testing.
- Use the documentation-aware grilling workflow when the session should also establish glossary terms or architecture decision records.
- Do not implement or commit the resulting plan until the user confirms the shared understanding.
