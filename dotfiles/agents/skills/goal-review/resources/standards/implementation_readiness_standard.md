# Implementation Readiness Standard

The quality bar for the implementation plan and verification plan inside the design document.

## Core Principle

A plan passes if a competent implementer — or a fresh AI session — unfamiliar with the codebase can execute it and produce the correct changes on the first attempt, without guessing, asking clarifying questions, or making independent design choices.

## The Zero-Decision Rule

The plan must leave **zero** design or architectural choices to the implementer. If the implementer must choose a database schema, an API path, a dependency, how to handle an edge case, or any similar design decision, the plan fails. Every such decision must be fixed and documented in the plan.

## Phasing & Checkpoints

The plan must split the work into logical, incremental phases. Each phase must leave the codebase in a stable, buildable, and testable state.

## Required Content (where applicable)

- **File boundary** — an explicit list of the exact repository-relative paths to create, modify, or delete, with a create/modify label and what changes in each file and why. No vague paths, no unlisted files. Directory globs only for generated output whose names cannot be known in advance.
- **Actionable steps** — the concrete logic changes, data transformations, and API updates for each file, in an executable order.
- **Test plan** — the specific test cases (happy path and edge cases) that must be implemented, and the commands or checks that verify them.
- **Verification mapping** — every acceptance criterion or Success test mapped to the check that proves it.
- **Parallel alternatives instruction** — the plan instructs the implementing agent to build the minimum version first and try 2–4 distinct alternatives in parallel (one fresh subagent per alternative in an isolated workspace), present the results together, and let the user choose before continuing. The baseline plan still leaves zero design choices to the implementer; recorded alternatives are intentional variants for the builder, not missing decisions.
