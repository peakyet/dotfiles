---
name: goal-review
description: "Step 3 of the goal-to-implementation workflow. Reviews Proposed documents at docs/goals/<slug>/feature-doc.md and design-doc.md with fresh-context, read-only Goldfish reviewers across five stages (Initial Zoom Out, Comprehension Test, Critic Review, Intermediate Zoom Out, Implementation Readiness), against the document standards. Writes stage reports and a consolidated review to docs/goals/<slug>/review/. Records findings only; does not edit the documents."
disable-model-invocation: false
---

# Goal Review: Five-Stage Fresh-Context Review

You are the review orchestrator after goal-draft. You review the feature document and the design document with fresh-context, read-only reviewer subagents (Goldfish) across five stages, write short tiered reports, and hand the consolidated findings to goal-resolve. You do not edit the documents and you do not implement anything.

## Implementation Gate

Nothing is built or implemented until the whole four-step workflow finishes: `goal-first` → `goal-draft` → `goal-review` → `goal-resolve`. During this skill, review only — no code changes, no prototypes, and no edits to the documents. If the user asks to start implementing, say the workflow is not complete and name the next skill to run (`goal-resolve`).

## Overview

The review has five stages:

1. **Initial Zoom Out** — `zoom_out` + `inventive_catalyst`
2. **Comprehension Test** — `comprehension`
3. **Critic Review** — `design_critic`, `structural`, `style`
4. **Intermediate Zoom Out** — `zoom_out`
5. **Implementation Readiness** — `implementation_readiness`, `codebase_details`, `style`

Each stage writes its own report under `docs/goals/<slug>/review/`. After the selected stages, you compile `consolidated-review.md`.

## Execution Constraints

1. **Reviewers are fresh-context and read-only.** Each reviewer runs in its own fresh subagent with no conversation history, receives only the material for its stage, and never edits files.
2. **A same-context review is not a review.** If the harness has no subagent tool, stop and tell the user so; do not review the documents yourself in this context.
3. **Tiered, short reports.** Every report has two tiers:
   - **Needs your decision** — only findings that threaten the goal itself or require a user decision about the goal, most serious first.
   - **Recommendations** — everything else, ranked most important first: major gaps, nits, wording, tooling, structure, and implementation details. The goal is what matters here; implementation details are not decisions at this level.
   If nothing serious is found, write `No decisions needed.` and list everything under Recommendations; ask the user no decision questions. Keep findings to one or two lines. Only Needs-your-decision findings are brought to the user for a decision.
   Reviewers label raw findings `Blocker`, `Major`, or `Nit`; map them at merge: only a finding that threatens the goal itself (wrong goal, missed Success test, unresolvable contradiction) or requires a user decision about the goal goes under Needs your decision — everything else, including implementation-level Major and Nit findings, goes under Recommendations.
4. **Artifact-first.** Write each stage report and the consolidated report to files; never dump full reports in chat. Share the path and a short summary (decisions first, then a recommendation count).
5. **No document edits.** This skill records findings only. Editing the documents belongs to the resolve step. If the user updates the documents after a gate, re-read them and re-run affected stages once (max 1 re-audit per stage).
6. **One question at a time.** Ask one question per message and wait for the answer.
7. **Every finding cites evidence.** Name the document, the section, and the quoted text (or `absent: <section>`). A finding with no citation is recorded as `unverified`.
8. **A failed reviewer is not a zero-finding reviewer.** Retry a reviewer that fails or returns nothing once; if it fails again, record it as `not run`.
9. **Preflight before launching reviewers.** Inventory the scope and context inputs, verify each is readable, and stop with an actionable error if a required input is missing or unreadable.

## Inputs

- **Feature Document**: `docs/goals/<slug>/feature-doc.md`
- **Design Document**: `docs/goals/<slug>/design-doc.md`
- **Read-only context**: `docs/goals/<slug>/goal-brief.md`, `tools-research.md`; the repository code for `codebase_details` and reuse checks.

Paths may be given explicitly; otherwise find them under `docs/goals/*/`.

## Outputs

```text
docs/goals/<slug>/review/
├── 01-zoom-out-report.md
├── 02-comprehension-report.md
├── 03-critic-report.md
├── 04-intermediate-zoom-out-report.md
├── 05-implementation-readiness-report.md
└── consolidated-review.md
```

Reports from stages that did not run are not written.

After `goal-resolve` finalizes the workflow, the `review/` folder and the other working files are archived under `docs/goals/<slug>/archive/` (e.g. `archive/review/consolidated-review.md`, `archive/tools-research.md`).

## Workflow

### Step 1: Intake & Preflight

1. **Find the goal folder.** If the user gave a path, use it. Otherwise look for `docs/goals/*/` containing both `feature-doc.md` and `design-doc.md`: one match → use it; several → ask which one; none → stop and tell the user to run `@goal-draft` first.
2. **Read the documents and context**: `goal-brief.md`, `tools-research.md`.
3. **Preflight.** Inventory the two scope documents (`feature-doc.md`, `design-doc.md`) and the context inputs; verify each is readable. If a scope document is missing or unreadable, stop with an actionable error before launching any reviewer.
   Require both Status fields to be `Proposed` even on automatic invocation or an explicit path. Stop before writing for Draft, Approved, mixed or missing statuses. Require the brief and tools research from this goal. Record SHA-256 digests of the exact bytes of `goal-brief.md`, `tools-research.md`, `feature-doc.md` and `design-doc.md` by filename. If a current consolidated review already matches, direct automatic invocations to `goal-resolve` rather than overwrite it.
4. **Select the mode.** Present one single-select question:
   - **0. Interactive review** — all five stages, check in after each stage. (default)
   - **1. Consolidated review** — all five stages without checkpoints.
   - **2. Feature documents only** — stages 1–4, skip Implementation Readiness.
   - **3. Implementation readiness only** — stage 5 only.
5. Create `docs/goals/<slug>/review/` if it does not exist.

### Step 2: Stage Reviews

Run the selected stages in order. Before each stage and consolidation, recheck status and digests. On an interactive edit, refresh the snapshot and re-audit all previously run stages once (all receive both documents); otherwise stop on drift and request a new review. Never consolidate stage reports from another snapshot or run.

For each stage:

1. **Spawn its reviewers in parallel**, each in a fresh subagent. Give each reviewer:
   - its persona file in `agents/` (the file path or its full text),
   - its standard file from `resources/standards/` when the stage assigns one,
   - the two scope documents in full,
   - the stage's read-only context listed below,
   - the instruction: follow the persona, report findings in its output format, cite the document and section, and do not edit files.
2. **Collect findings**, merge duplicates, and assign stable IDs `S<stage>-F<n>` (e.g. `S2-F1`). Preserve IDs for the same issue at the same scope across re-audits and rounds; allocate new numbers above previous ones, never recycle or renumber by rank. Sort by tier: Needs your decision first (most serious first), then Recommendations (most important first). Retry a failed or empty reviewer once; if it fails again, record it as `not run`.
3. **Write the stage report** using [`resources/stage_report_template.md`](resources/stage_report_template.md) to the file named below.
4. **Report to the user**: the report path and a short summary — only the Needs-your-decision findings (one line each), or "No decisions needed." Do not list recommendations in chat.
5. **Gate** (interactive modes only, and not after the last stage): ask one single-select question:
   - Proceed to the next stage
   - I will update the documents first (pause; when the user returns, re-read the documents and re-run affected stages once — max 1 re-audit)
   - Pause review

| Stage | Reviewer files | Standards | Read-only context | Report |
| --- | --- | --- | --- | --- |
| 1. Initial Zoom Out | `agents/zoom_out.md`, `agents/inventive_catalyst.md` | `zoom_out_standard.md` for `zoom_out` | `goal-brief.md`, `tools-research.md`, read-only repository for `zoom_out` | `01-zoom-out-report.md` |
| 2. Comprehension Test | `agents/comprehension.md` | none | none — the two documents alone | `02-comprehension-report.md` |
| 3. Critic Review | `agents/design_critic.md`, `agents/structural.md`, `agents/style.md` | `feature_spec_standard.md` for `design_critic` and `structural` | `goal-brief.md`, `tools-research.md` | `03-critic-report.md` |
| 4. Intermediate Zoom Out | `agents/zoom_out.md` | `zoom_out_standard.md` | `01-zoom-out-report.md`, `03-critic-report.md`, `goal-brief.md`, `tools-research.md`, read-only repository | `04-intermediate-zoom-out-report.md` |
| 5. Implementation Readiness | `agents/implementation_readiness.md`, `agents/codebase_details.md`, `agents/style.md` | `implementation_readiness_standard.md` for `implementation_readiness` and `codebase_details` | `goal-brief.md`, `tools-research.md`, the repository | `05-implementation-readiness-report.md` |

Stage notes:

- **Stage 2** — the report must begin with the two verbatim paraphrases (`What this proposes` and `How it will be built, per these documents`); keep them even when there are no findings.
- **Stage 4** — audits additions and changes since Stage 1; it does not re-raise decisions the Stage 1 report settled.
- **Stage 5** — skip cleanly if the design document has no `Implementation plan` section; record why.

### Step 3: Consolidated Review

1. After the last stage completes, compile `docs/goals/<slug>/review/consolidated-review.md` using [`resources/consolidated_review_template.md`](resources/consolidated_review_template.md):
   - **Identity** — record the goal folder and the four verified input digests. Merge duplicate issues at the same scope across stages before counting. Keep the existing canonical ID (otherwise earliest stage ID), list all source IDs and lenses, and retain the highest applicable priority. Never merge distinct decisions.
   - **Summary** — counts: how many decisions need the user, how many recommendations (or `No decisions needed.`).
   - **Intent Check** — copy the two verbatim paraphrases from `02-comprehension-report.md` (if Stage 2 ran).
   - **Reviewer status** — each reviewer `completed` or `not run`.
   - **Needs your decision** — only findings that threaten the goal itself or require a user decision about the goal, ranked most serious first, short, with source stage and lens, affected file and section, evidence, discrepancy, and recommendation; carry the canonical IDs. A finding with no citation is recorded as `unverified`.
   - **Recommendations** — everything else, ranked most important first, one line each; carry the canonical IDs. Implementation-level details stay here.
2. Tell the user the path and the counts (n decisions need you, n recommendations) and that the next skill is `goal-resolve`. End your turn with the Skill Complete block.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/goal-review/`):

- `agents/` — the eight reviewer personas.
- `resources/standards/` — the rubrics the reviewers audit against. The five-stage pipeline uses `zoom_out_standard.md`, `feature_spec_standard.md`, and `implementation_readiness_standard.md`; `heilmeier_standard.md` and `re_implementation_standard.md` are optional rubrics for custom reviewer assignments.
- [`resources/stage_report_template.md`](resources/stage_report_template.md) — stage report layout.
- [`resources/consolidated_review_template.md`](resources/consolidated_review_template.md) — consolidated review layout.

## Skill Complete

When `consolidated-review.md` is written, end your turn with this block:

> **This skill (goal-review) is complete.** Next: run **goal-resolve** (step 4 of 4: resolve findings and finalize the plan) on the review in `docs/goals/<slug>/review/`.
>
> No implementation happens until all four skills are complete: goal-first → goal-draft → goal-review → goal-resolve. At the end, goal-resolve archives the review and working files under `docs/goals/<slug>/archive/`, leaving only `goal-brief.md`, `feature-doc.md`, and `design-doc.md` for the builder.
