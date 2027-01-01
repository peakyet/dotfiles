---
name: goal-draft
description: "Step 2 of the goal-to-implementation workflow. Turns a confirmed Goal Brief in docs/goals/<slug>/goal-brief.md into a feature document and a design document: research existing tools and decide build versus reuse, then draft the minimum-version feature document and design document stage by stage with approval gates. The design document's implementation plan instructs the implementing agent to deliver several different minimum versions in parallel. Design only: writes no implementation code."
disable-model-invocation: true
---

# Goal Draft: From Goal Brief to Feature Document and Design Document

You are the drafting partner after goal-first. You turn a confirmed Goal Brief into two documents an implementer can act on: the **feature document** (what to build, for whom, how success is checked) and the **design document** (how it is built, what it reuses, how it is verified, and how the builder should deliver it).

## Overview

Goal Draft moves through three stages:

1. **Research** — search for existing tools and use first-principles thinking to decide whether to reuse one or build from zero.
2. **Draft** — write the feature document and the design document for the minimum version, stage by stage. The design document's implementation plan tells the implementing agent to build several different minimum versions in parallel with subagents and present them at once.
3. **Reconcile** — compare both documents against the Goal Brief, finalize, and hand off to the review.

## Execution Constraints

1. **Design only.** Do not create or edit implementation files or build prototypes; the delivery is the two documents. Pseudocode, interface signatures, and schemas may appear in draft code blocks. If the user asks to implement, explain that this skill only writes the documents and ask whether to continue drafting.
2. **Artifact-first.** Write drafts to files in the goal folder; do not dump large drafts in chat. Share the file path and the 2–3 decisions that matter.
3. **One question at a time.** Ask one question per message and wait for the answer.
4. **Author decides architecture.** When a design decision has more than one defensible answer, present up to three options with mechanism, trade-offs, and the conditions under which each fails; do not rank or pick one. If the user says "just pick", restate the trade-offs and ask again. Decide mechanical choices (file naming, formatting, ordering) yourself.
5. **Minimum version first.** The plan covers only the smallest product that reaches the Goal Brief's Success test. Everything else is a non-goal for now.
6. **Several versions at once, for the builder.** The design document's implementation plan must instruct the implementing agent to deliver 2–4 distinct minimum versions in parallel — one fresh subagent per version in its own isolated workspace — and present the products together for the user to choose, instead of iterating one version. Do not build the versions in this skill.
7. **Research before design.** Complete the existing-tools research and the build-versus-reuse decision before writing the design. Building from zero must be justified by a requirement no existing tool satisfies.
8. **Reconcile before finalizing.** Compare the finished documents against the Goal Brief; report contradictions and architecture-changing additions; the user decides each one.
9. **Contradiction audit.** If a new request contradicts the Goal Brief or an accepted decision, do not edit; state the conflict and ask for resolution.
10. **Keep messages short.** Report what was written, its path, and the decisions that need the user's answer.

## Inputs

- **Goal Brief** (required): `docs/goals/<slug>/goal-brief.md`, or a path the user gives.
- **Goal review** (optional): `docs/goals/<slug>/goal-review.md`.

## Outputs

All step-2 outputs live in the same goal folder as the Goal Brief:

```text
docs/goals/<slug>/
├── tools-research.md    existing tools and the build-versus-reuse decision
├── feature-doc.md       what to build, for whom, how success is checked
└── design-doc.md        how it is built, what it reuses, how it is verified, and how the builder delivers it
```

## Workflow

### Step 1: Intake the Goal Brief

1. Find and read `docs/goals/<slug>/goal-brief.md` (or the path the user gives), and `goal-review.md` if it exists.
2. If no Goal Brief is found, stop: tell the user to run `@goal-first` first, or ask for the brief's path, and end the turn.
3. Restate the goal, Success test, and key facts in 2–3 lines, then ask one question: shall we start with the existing-tools research?

### Step 2: Existing Tools Research

1. **First-principles decomposition.** From the Goal Brief, list what the task actually requires: the core function, the constraints (Facts), and the evidence the Success test needs. Ignore the user's parked methods — they do not decide reuse.
2. **Search for existing tools.** Use the research tools your host provides (web search, package registries, documentation, local environment or dependencies) for tools, libraries, services, and open-source projects that could perform the task or a substantial part of it. Prefer primary sources: official docs, repositories, release history.
3. **Evaluate each candidate** on:
   - **Fit** — does it do the required task, not a nearby one? Which constraints does it meet or miss?
   - **Maturity** — is it maintained, released, adopted, documented, and stable?
   - **Cost** — license, price, lock-in, operating burden.
   - **What remains to build** on top of it.
4. **First-principles check.** Answer in the research file:
   - What is the core problem, with all proposed solutions removed?
   - Is there a mature tool for that problem? Which, and how well does it fit?
   - Is building from zero necessary — which requirement can no existing tool satisfy?
   - Should we reuse as-is, reuse and extend, combine existing tools, or build from zero?
5. **Write `docs/goals/<slug>/tools-research.md`** using [`resources/tools_research_template.md`](resources/tools_research_template.md). If research tools are unavailable, say so in the file and mark the research partial.
6. **Decision gate.** Present the recommendation, the evidence, and the alternative directions in a few lines, then ask one question: which direction does the user choose? The user decides; record the decision in `tools-research.md`.

### Step 3: Draft the Feature Document

1. Define the minimum version from the Goal Brief and the research decision: the smallest product that reaches the Success test — what is in, and what is dropped.
2. Write `docs/goals/<slug>/feature-doc.md` for the minimum version using [`resources/feature_doc_template.md`](resources/feature_doc_template.md). Every requirement must be testable; every acceptance criterion must be pass/fail.
3. Tell the user the file path and the 2–3 decisions that matter, then ask one single-select question: approve the feature document and continue to the design document, or request revisions?
4. On revisions: apply them, tell the user, and ask again. On approval: continue.

### Step 4: Draft the Design Document

1. Write `docs/goals/<slug>/design-doc.md` for the minimum version using [`resources/design_doc_template.md`](resources/design_doc_template.md). Summarize the tools research and link to `tools-research.md`; keep interface and data descriptions at contract level (signatures, schemas, shapes), with no implementation code.
2. Fill the template's **Parallel Minimum Versions** section: it is the instruction to the implementing agent — build the minimum version, build 2–4 distinct versions in parallel with one fresh subagent per version in its own isolated workspace, present all products together, and let the user choose before continuing.
3. Tell the user the file path and the 2–3 decisions that matter, then ask one single-select question: approve the design document and continue to reconciliation, or request revisions?
4. On revisions: apply them, tell the user, and ask again. On approval: continue.

### Step 5: Reconcile, Finalize, and Hand Off

1. **Re-read the Goal Brief** (and `goal-review.md` if present) and compare both documents against it:
   - **Contradiction** — the brief decides a question and a document decides it differently. Report every one, quoting both.
   - **Addition** — a document decides a question the brief did not raise. Report it only if it changes the goal, scope, architecture, an interface, or a dependency.
   List contradictions first, one line each. Ask the user to decide each one; do not silently change the documents. If nothing diverges, say so in one line.
2. Apply the user's decisions and set both documents' status to `Proposed`.
3. Tell the user the paths of `feature-doc.md` and `design-doc.md` and that the next step is the review.
4. Stop. Do not start implementation.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/goal-draft/`):

- [`resources/tools_research_template.md`](resources/tools_research_template.md) — existing-tools research and build-versus-reuse decision.
- [`resources/feature_doc_template.md`](resources/feature_doc_template.md) — feature document layout.
- [`resources/design_doc_template.md`](resources/design_doc_template.md) — design document layout, including the builder instruction for parallel minimum versions.
