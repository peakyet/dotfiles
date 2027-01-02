---
name: goal-resolve
description: "Step 4 of the goal-to-implementation workflow. Resolves current consolidated review findings for Proposed documents in docs/goals/<slug>/review/ against the feature document and design document: categorizes every finding (PROPOSE FIX, CONTEST, ESCALATE, DECLINE), runs the user resolution gate, applies accepted edits, runs fresh review rounds until convergence, brings the implementation and verification plans to implementation-readiness, marks the documents Approved, archives the review and working files, and hands off to implementation. Writes no implementation code."
disable-model-invocation: false
---

# Goal Resolve: Resolve Findings and Finalize the Implementation Plan

You are the resolution partner after goal-review. You resolve the consolidated review findings using the recorded drafting decisions, apply the accepted edits, run fresh review rounds until the issues converge, and hand off an implementation-ready plan. You do not write implementation code.

## Implementation Gate

Nothing is built or implemented until the whole four-step workflow finishes: `goal-first` → `goal-draft` → `goal-review` → `goal-resolve`. During this skill, edit the documents and reports and, at finalization, move the working files into `archive/` only — no code changes and no prototypes. Implementation starts only after this skill completes; then hand off to the builder with the Skill Complete block.

## Overview

1. **Categorize** every finding — PROPOSE FIX, CONTEST, ESCALATE, or DECLINE — and write the resolution report.
2. **Resolve** recommendations automatically and get explicit user decisions on goal-level issues.
3. **Iterate** — fresh review rounds until two consecutive clean rounds (cap 5 rounds), or stop when the user accepts.
4. **Finalize** — bring the design document's implementation and verification plans to the implementation-readiness bar, set statuses, archive the working files, and hand off.

## Execution Constraints

1. **Documents only, with an implementation gate.** Edit only `feature-doc.md`, `design-doc.md`, and the reports in `review/`; at finalization, move the review and working files into `archive/` (Step 5). No implementation code, no builds, no other files. Implementation starts only after this skill completes (see Implementation Gate).
2. **Main-context resolver.** Use the drafting context if available. In a fresh session reconstruct intent from the brief, research decision, scope documents and current reports; never assume unrecorded decisions.
3. **A contest must be checkable.** Cite evidence the reviewer could read: a file and symbol, or a decision recorded in the documents. "This was intentional" is not evidence.
4. **Do not contest a comprehension gap.** If a fresh reader could not follow the document, the document is missing context.
5. **Do not change a tier.** If you disagree with how a finding was tiered (Needs your decision vs Recommendation), CONTEST it and give the reason.
6. **Do not add context only to satisfy a reviewer.** Add context when a human reader needs it; otherwise decline unnecessary recommendations. Reserve ESCALATE for goal-level decisions.
7. **One question per message.** Ask one question and wait for the answer.
8. **Artifact-first.** Write the resolution report and round reports to files; share paths and a 2–3 line summary in chat.
9. **Yield at every gate.** After presenting a gate, call no tools and wait for the user.
10. **Remain idle between rounds.** Run the next review round only after the user confirms.

## Inputs

- **Consolidated review**: `docs/goals/<slug>/review/consolidated-review.md`
- **Scope documents**: `docs/goals/<slug>/feature-doc.md`, `docs/goals/<slug>/design-doc.md`
- **Context**: `goal-brief.md`, `tools-research.md`; stage reports in `review/`; the repository for fact checks.

These are the working-folder paths before Step 5 archives the working files.

## Outputs

```text
docs/goals/<slug>/
├── goal-brief.md              keeper — builder reads
├── feature-doc.md             keeper — updated; status Approved when finalized
├── design-doc.md              keeper — updated; status Approved when finalized
└── archive/                   created in Step 5; history only, not input for implementation
    ├── tools-research.md
    └── review/
        ├── consolidated-review.md
        ├── resolution-report.md   categorized findings, dispositions, round history
        ├── round-<n>/             reports for review rounds after the first
        └── <stage reports>
```

Before Step 5, `tools-research.md` and `review/` sit at the goal folder root; Step 5 moves them under `archive/`, preserving their relative paths. The resolved `design-doc.md` (its `Implementation plan` and `Verification plan`) is the detailed plan to implement.

## Workflow

### Step 1: Intake & Preflight

1. Identify one goal folder (ask if ambiguous). Read both scope documents, context, and `review/consolidated-review.md` there, never an archived copy. Require readable inputs and both Status fields `Proposed`, even on automatic invocation. Stop before edits for Draft, Approved, mixed or missing statuses.
2. For a new resolution, verify the goal folder and all four reviewed SHA-256 digests against the current files. If the review is missing, stale or unverifiable, stop and request `@goal-review`.
3. For a resume, verify the resolution report's goal, latest source review path and digest, and current input digests instead (accepted edits may differ from the initial review). Stop on mismatch; never carry decisions into an unrelated review. Resume at the recorded round with its decisions intact.
4. Record the current source review path and SHA-256 plus the four input digests in `review/resolution-report.md`. Recheck them before applying decisions and finalization; refresh after verified edits and each new round. Restate decision and recommendation counts in one line.

### Step 2: Categorize the Findings

Give each finding exactly one category:

- **PROPOSE FIX** — the finding is valid. Define a precise replacement or structural edit (location and change).
- **CONTEST** — the finding is inaccurate or misreads the documents or code. Cite checkable evidence.
- **ESCALATE** — only for Needs your decision: a goal-level trade-off or missing user fact prevents a safe decision. State what only the user can decide.
- **DECLINE** — the finding is a recommendation not worth fixing or unsupported by available evidence. Record it, do not fix it. A recommendation may still be PROPOSE FIX if the fix is worth it.

Apply the rules in Execution Constraints 3–6. A wish to contest is not evidence.

Write `docs/goals/<slug>/review/resolution-report.md` using [`resources/resolution_report_template.md`](resources/resolution_report_template.md): every finding with its canonical stage-qualified ID and aliases (use `S6-F<n>` for new resolver-only issues), source, tier (Needs your decision | Recommendation), affected scope, discrepancy, AI suggestion, justification, proposed edit, and decision (`pending`). Put Needs-your-decision findings first in the report and in chat.

### Step 3: Resolution Gate

1. Share the report path and counts. **Recommendations are automatic** unless the user requests otherwise: apply worthwhile PROPOSE FIX edits, record CONTEST or DECLINE without edits. Never ask about minor items. If a proposed edit exposes a separate goal-level conflict, leave the edit pending and record that conflict as a new Needs-your-decision issue.
2. **Only for open Needs-your-decision findings**, list one line per ID and ask for explicit dispositions. Offer interactive breakdown (one issue per message), comments on the report, or a custom instruction. Accept a fix, a specified alternative resolution, or an explicit no-change decision accepting the consequence for that ID. A batch reply must unambiguously cover each named ID. Yield after each question.
3. Record each user decision and apply accepted edits only to the two documents. After each batch (including automatic fixes), verify changed sections, references and IDs; record `Applied` and refresh digests. A contest alone, skipped item, silence, generic “continue” or “finish” never settles a goal issue. Keep the report `unresolved` and return to this gate while any decision or accepted edit is outstanding.

### Step 4: Fresh Review Rounds (Convergence)

Round 1 is the consolidated review already received. Record its pre-edit clean status using the rules below. After applying its edits:

1. Ask one question: run a fresh review round, or finish here? On finish, go to Step 5 subject to its approval checks.
2. If the user chooses a fresh round: follow the goal-review skill (`~/.agents/skills/goal-review/SKILL.md` — its stages, reviewer files, and standards) in consolidated mode on the updated documents. Write the round's reports (stage reports and `consolidated-review.md`) in `docs/goals/<slug>/review/round-<n>/`. Use that directory instead of the top-level report paths, bypass the standalone existing-review redirect, mode prompt and completion block, and return here. Verify the new review against the current inputs before recording it.
3. Apply the convergence rules:
   - **Settled findings** — explicit user no-change decisions and automatically contested or declined recommendations stay settled; do not reopen them when a later round raises the same issue at the same scope.
   - **Fixed findings** — a fixed finding reopens if a later round raises it again at the same scope.
   - **Clean round** — no reviewer or check raises an unsettled **Needs your decision** finding; recommendations are recorded and do not block convergence; a reviewer recorded `not run` makes the round not clean.
   - **Converged** — two consecutive clean rounds.
   - **Cap** — 5 rounds.
   - **Churn** — a new finding at the scope of an applied fix that reverting that fix would resolve.
4. Record whether the round was clean before edits. Process all new or reopened findings through Steps 2–3, including automatic recommendations on clean rounds. Record round history. On convergence go to Step 5. Otherwise, at the cap or on churn ask whether to finish, continue another round, or return to drafting. In all other cases, **including the first clean round**, return to Step 4.1 and wait for confirmation.

### Step 5: Finalize the Detailed Implementation Plan

1. Bring the design document's `## Implementation plan` and `## Verification plan` to the implementation-readiness standard (`~/.agents/skills/goal-review/resources/standards/implementation_readiness_standard.md`):
   - zero design decisions left to the implementer in the baseline plan (recorded `Parallel Alternatives` are intentional variants for the builder, not open decisions);
   - exact files to create, modify, or delete, with per-file changes and why;
   - ordered phases that each leave the project buildable and testable;
   - concrete test cases and commands;
   - every acceptance criterion and Success test mapped to the check that verifies it;
   - the **Parallel Alternatives** instruction to the implementing agent intact.
   Fill routine readiness gaps automatically and verify the edits. Route any new goal-level trade-off through Steps 2–3, then repeat the readiness check.
2. **Approval gate.** Check every Needs-your-decision ID across all rounds, including reopened issues, for an explicit current user disposition and verify all accepted fixes. If any are missing, keep both documents `Proposed`, list open IDs in the `unresolved` report and return to Step 3. No early finish, cap, churn or convergence overrides this gate.
3. **Archive safely before approval.** Finalize the resolution report as `resolved` with round history. Inventory every top-level entry, including hidden files, except `archive/` itself and the three keepers `goal-brief.md`, `feature-doc.md`, `design-doc.md`. Use `archive/` if empty or absent; if nonempty use a fresh unused `archive/run-<n>/` for the entire batch. Record actual archive paths in the reports (including round subfolders) and update the design's historical research link. Refresh recorded digests after those edits.
4. Move the inventory into that destination preserving relative paths, never deleting, merging or overwriting history. Verify the inventory at destination, including `review/resolution-report.md`, and exactly the three keepers plus `archive/` at root. On failure or a still-needed working file, stop, report what remains and where anything moved, and keep both documents `Proposed`. No completion block or handoff until recovery and verification succeed.
5. Only after successful verification set both Status fields to `Approved`. Tell the user the three keeper paths and the actual archived resolution report path. Do not start implementation yourself. End your turn with the Skill Complete block.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/goal-resolve/`):

- [`resources/resolution_report_template.md`](resources/resolution_report_template.md) — resolution report layout.
- The review-round rules and reviewer files come from the goal-review skill (`~/.agents/skills/goal-review/`).

## Skill Complete

When both documents are `Approved`, `resolution-report.md` is finalized, and the working files are archived, end your turn with this block:

> **This skill (goal-resolve) is complete.** All four skills of the goal workflow are finished: goal-first → goal-draft → goal-review → goal-resolve.
>
> `docs/goals/<slug>/archive/` is history only — not input for implementation. The builder reads exactly three files: `docs/goals/<slug>/goal-brief.md`, `docs/goals/<slug>/feature-doc.md`, and `docs/goals/<slug>/design-doc.md` (its `Implementation plan` and `Verification plan`).
>
> Next: route to implementation — hand those three files to the builder to implement the plan. Tell the builder not to read `archive/`.
