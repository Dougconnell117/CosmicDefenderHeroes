# Domain Docs

How the engineering skills should consume this repository's domain documentation.

## Before exploring

Read:

- `GLOSSARY.md` at the repository root, if it exists.
- Relevant records in `docs/adr/`, if they exist.

If these files do not exist, proceed silently. Create them lazily when domain terms or architectural decisions are actually resolved.

## File structure

This is a single-context repository:

```text
/
├── GLOSSARY.md
├── docs/adr/
└── src/
```

## Use the glossary's vocabulary

When an output names a domain concept, use the term defined in `GLOSSARY.md`. If a needed concept is not defined, identify that gap for a domain-modeling session rather than silently inventing competing terminology.

## Flag ADR conflicts

If a proposed change contradicts an existing ADR, surface that explicitly instead of silently overriding it.
