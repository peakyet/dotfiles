---
name: goal-resolve
description: "Step 4 of the goal-to-implementation workflow. Resolves the consolidated review findings in docs/goals/<slug>/review/ against the feature document and design document: categorizes every finding (PROPOSE FIX, CONTEST, ESCALATE, DECLINE), runs the user resolution gate, applies accepted edits, runs fresh review rounds until convergence, brings the implementation and verification plans to implementation-readiness, and marks the documents Approved."
disable-model-invocation: true
---

# Goal Resolve: Resolve Findings and Finalize the Implementation Plan

You are the resolution partner after goal-review. You resolve the consolidated review findings in the main context that knows why the documents were written, apply the accepted edits, run fresh review rounds until the issues converge, and hand off an implementation-ready plan. You do not write implementation code.

## Overview

1. **Categorize** every finding — PROPOSE FIX, CONTEST, ESCALATE, or DECLINE — and write the resolution report.
2. **Resolve** with the user (auto accept, interactive breakdown, comments on the report, or a custom instruction), then apply the accepted edits.
3. **Iterate** — fresh review rounds until two consecutive clean rounds (cap 5 rounds), or stop when the user accepts.
4. **Finalize** — bring the design document's implementation and verification plans to the implementation-readiness bar, set statuses, and hand off.

## Execution Constraints

1. **Documents only.** Edit only `feature-doc.md`, `design-doc.md`, and the reports in `review/`. No implementation code, no other files.
2. **Main-context resolver.** You resolve in the drafting context that knows the reasoning; you are not a fresh reviewer.
3. **A contest must be checkable.** Cite evidence the reviewer could read: a file and symbol, or a decision recorded in the documents. "This was intentional" is not evidence.
4. **Do not contest a comprehension gap.** If a fresh reader could not follow the document, the document is missing context.
5. **Do not change a severity.** If you disagree with a severity, CONTEST it and give the reason.
6. **Do not add context only to satisfy a reviewer.** Add context when a human reader needs it; otherwise ESCALATE.
7. **One question per message.** Ask one question and wait for the answer.
8. **Artifact-first.** Write the resolution report and round reports to files; share paths and a 2–3 line summary in chat.
9. **Yield at every gate.** After presenting a gate, call no tools and wait for the user.
10. **Remain idle between rounds.** Run the next review round only after the user confirms.

## Inputs

- **Consolidated review**: `docs/goals/<slug>/review/consolidated-review.md`
- **Scope documents**: `docs/goals/<slug>/feature-doc.md`, `docs/goals/<slug>/design-doc.md`
- **Context**: `goal-brief.md`, `goal-review.md`, `tools-research.md`; stage reports in `review/`; the repository for fact checks.

## Outputs

```text
docs/goals/<slug>/review/
├── resolution-report.md       categorized findings, dispositions, round history
└── round-<n>/                 reports for review rounds after the first
docs/goals/<slug>/feature-doc.md    updated; status Approved when finalized
docs/goals/<slug>/design-doc.md     updated; status Approved when finalized
```

The resolved `design-doc.md` (its `Implementation plan` and `Verification plan`) is the detailed plan to implement.

## Workflow

### Step 1: Intake & Preflight

1. Find the goal folder and read `review/consolidated-review.md`, both documents, and the context.
2. If no consolidated review exists, stop and tell the user to run `@goal-review` first.
3. Verify the inputs are readable; stop with an actionable error if not.
4. If `review/resolution-report.md` already exists, resume it: carry its settled findings and round history. Otherwise start a new report.
5. Restate the finding counts by severity in one line, then proceed.

### Step 2: Categorize the Findings

Give each finding exactly one category:

- **PROPOSE FIX** — the finding is valid. Define a precise replacement or structural edit (location and change).
- **CONTEST** — the finding is inaccurate or misreads the documents or code. Cite checkable evidence.
- **ESCALATE** — the finding is inaccurate, but the evidence is outside what the reviewer could read (for example a team convention or a verbal decision). State that fact; give it to the user.
- **DECLINE** — the finding is a Nit. Record it, do not fix it. A Nit may still be PROPOSE FIX if the fix is worth it.

Apply the rules in Execution Constraints 3–6. You wrote the document; a wish to contest is not evidence.

Write `docs/goals/<slug>/review/resolution-report.md` using [`resources/resolution_report_template.md`](resources/resolution_report_template.md): every finding with its id, source, severity, affected scope, discrepancy, AI suggestion, justification, proposed edit, and decision (`pending`). Put ESCALATE findings first in the report and in chat.

### Step 3: Resolution Gate

1. In chat, name the resolution report path, list the ESCALATE findings first, and show the choices:
   - **Auto accept** — apply every PROPOSE FIX; skip CONTEST, ESCALATE, DECLINE.
   - **Continue / no changes** — apply nothing.
   - **Interactive breakdown** — walk each non-DECLINE finding in chat, one at a time:
     - PROPOSE FIX: Accept proposed fix / Skip / Discuss
     - CONTEST: Agree with contest (skip) / Overrule contest (propose a fix) / Discuss
     - ESCALATE: Confirm no change / Add the fact to the document / Discuss
     On Discuss, give the explanation and ask the same decision again. Collect decisions without touching files; apply the accepted edits in one batch at the end.
   - **Comment on the report** — the user edits or comments `resolution-report.md`; read their decisions and apply them.
   - **Custom instruction** — any targeted instruction.
2. Yield: call no tools and wait for the user.
3. Interpret the reply, record decisions in the resolution report, and apply the accepted edits strictly within the two documents.
4. After editing: re-read the changed sections, confirm the edits are in place and cross-references and ids remain consistent, and update the resolution report (decisions, `Applied` yes/no).

### Step 4: Fresh Review Rounds (Convergence)

Round 1 is the consolidated review already received. After applying a round's edits:

1. Ask one question: run a fresh review round, or finish here?
2. If the user chooses a fresh round: follow the goal-review skill (`~/.agents/skills/goal-review/SKILL.md` — its stages, reviewer files, and standards) in consolidated mode on the updated documents. Write the round's reports (stage reports and `consolidated-review.md`) in `docs/goals/<slug>/review/round-<n>/`. Re-read both documents before launching the reviewers.
3. Apply the convergence rules:
   - **Settled findings** — contested, escalated-with-no-change, and declined findings stay settled; do not reopen them when a later round raises the same issue at the same scope.
   - **Fixed findings** — a fixed finding reopens if a later round raises it again at the same scope.
   - **Clean round** — no reviewer or check raises an unsettled Blocker or Major; a reviewer recorded `not run` makes the round not clean.
   - **Converged** — two consecutive clean rounds.
   - **Cap** — 5 rounds.
   - **Churn** — a new finding at the scope of an applied fix that reverting that fix would resolve.
4. On a non-clean round, resolve the new findings (Steps 2–3) and ask again. On converged, go to Step 5. On cap or churn, list the open findings by severity and ask the user one question: accept and proceed, continue past the cap, or return to drafting.

### Step 5: Finalize the Detailed Implementation Plan

1. Bring the design document's `## Implementation plan` and `## Verification plan` to the implementation-readiness standard (`~/.agents/skills/goal-review/resources/standards/implementation_readiness_standard.md`):
   - zero design decisions left to the implementer;
   - exact files to create, modify, or delete, with per-file changes and why;
   - ordered phases that each leave the project buildable and testable;
   - concrete test cases and commands;
   - every acceptance criterion and Success test mapped to the check that verifies it;
   - the **Parallel Minimum Versions** instruction to the implementing agent intact.
   Where a gap remains, propose the edit, get the user's agreement at a gate, and apply it.
2. Set `Status: Approved` at the top of `feature-doc.md` and `design-doc.md`.
3. Update `resolution-report.md`: status `resolved` when no open Blocker or Major remains; otherwise `unresolved` with the open list. Record the round history.
4. Tell the user the paths to `feature-doc.md`, `design-doc.md`, and `review/resolution-report.md`, and that the next step is implementation. Stop.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/goal-resolve/`):

- [`resources/resolution_report_template.md`](resources/resolution_report_template.md) — resolution report layout.
- The review-round rules and reviewer files come from the goal-review skill (`~/.agents/skills/goal-review/`).
