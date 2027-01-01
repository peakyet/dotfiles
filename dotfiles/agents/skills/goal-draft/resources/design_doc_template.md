# Design Document — <name>

- **Status:** Draft
- **Date:** <YYYY-MM-DD>
- **Goal Brief:** `<path to goal-brief.md>`
- **Feature Document:** `<path to feature-doc.md>`
- **Tools Research:** `<path to tools-research.md>`

## Context

<The goal and constraints in brief, and the minimum version.>

## Existing tools and build-versus-reuse decision

<Summary of the tools research and the chosen direction; link to tools-research.md.>

## Architecture

### Components

<The pieces, their responsibilities, and their boundaries.>

### Data flow

<How data moves between the components.>

```text
<Optional ASCII or Mermaid diagram>
```

## Interfaces and data

<Signatures, schemas, and contracts at contract level only. No implementation code.>

## Non-functional requirements and risks

<Only the ones that matter for this feature: security/privacy, performance, compatibility, rollout/rollback, and known risks.>

## Implementation plan

### Parallel Minimum Versions (instruction to the implementing agent)

The implementing agent must deliver several different minimum versions at once instead of iterating one:

1. **Minimum first.** Build the minimum version described in the feature document — the smallest product that reaches the Success test. Leave everything else out.
2. **Several versions at once.** Build 2–4 distinct minimum versions. Each is a different take on the minimum product, not a tweak of another.
3. **Parallel subagents.** Implement them in parallel, one fresh subagent per version, each in its own isolated workspace (a git worktree and branch, or a project copy). No two versions share a workspace.
4. **Present together.** Present all built versions to the user at once: what each does, its workspace or branch, how to run or see it, what works, and what is missing.
5. **Choose before continuing.** Let the user choose one version (or a combination) before any further work.

### Files to create or modify

1. `<path>` (create | modify) — <what changes and why>
2. ...

### Order of work

<The order in which the pieces should be built, and what each step depends on.>

## Verification plan

- <Acceptance criterion or Success test> → <the check that verifies it>

## Deferred beyond the minimum

<What is left for later versions.>

## Open questions

- ...
