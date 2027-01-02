---
name: drift-report
description: "Compare goal documents (feature-doc.md and design-doc.md under docs/goals/<slug>/) with the live code and report where code and specification differ. Writes a dated drift report with evidence, classification, priority, and a proposed action. Read-only: proposes actions, never edits code or documents."
disable-model-invocation: false
---

# Drift Report: Compare Specifications with Code

You audit whether the code still matches the goal documents. You report differences only; you do not change code or documents.

## Execution Constraints

1. **Report only.** Never edit code or documents. Each difference proposes an action the user decides on.
2. **Evidence on both sides.** Every finding cites the document (path, section, line, quote) and the code (file:line, or the searches that found nothing). No finding without both.
3. **Differences only.** Do not describe what matches. If a document matches the code, write `No drift detected.`
4. **Classify by evidence.** An intentional deviation must cite the commit, issue, code comment, or later document that records the choice. Without such a record it is an unexplained deviation.
5. **One question per message.** Ask one and wait.
6. **Audit sequentially.** Process one document at a time so the analysis stays grounded and the context does not overflow.
7. **Read the code, not memory.** Read current source files liberally; do not rely on what the document says the code does.

## Inputs

- **Target** (optional): a goal folder (`docs/goals/<slug>/`), one or more specification documents, or a directory.
- Default: every goal folder under `docs/goals/*/` containing `feature-doc.md` or `design-doc.md`.
- The repository code.

## Outputs

- Per goal folder: `docs/goals/<slug>/drift/YYYY-MM-DD-drift-report.md`
- For a document outside any goal folder: `docs/drift/YYYY-MM-DD-drift-report.md`

## Workflow

### Step 1: Select Targets

1. If the user names paths, use them. Otherwise take every goal folder under `docs/goals/*/` that contains `feature-doc.md` or `design-doc.md`.
2. If none exists, ask the user for the documents or directory and end the turn.
3. List the documents to audit: per goal folder, `feature-doc.md` and `design-doc.md` (say which one is missing if only one exists). Proceed.

### Step 2: Audit Each Document

For each document, in order:

1. **Read the document.** Identify its intent, specified behavior, requirements, and the file names, symbols, routes, schemas, and flags it mentions.
2. **Locate the source.** Use code search to find the matching files and symbols. If the document names no path, search by symbol and behavior. If a path it names does not exist, record that with the searches you ran.
3. **Verify the code.** Read the current source.
4. **Find the drift** — compare document with code for:
   - **Missing feature** — described behavior or logic has no trace in the code.
   - **Incomplete model** — classes, structs, schemas, or protos are missing specified fields.
   - **Logic shortcut** — hardcoded values where dynamic logic was specified.
   - **Architectural divergence** — the code uses a different pattern, library, or boundary.
   - **Missing behavior** — a requirement or acceptance criterion has no implementation.
5. **Report only differences.** Cite both sides. Skip what matches.
6. **Classify** each difference:
   - `Missing implementation` — the document specifies it and the code has no trace.
   - `Intentional deviation` — the code differs on purpose; cite the commit, issue, code comment, or later document that records the choice.
   - `Unexplained deviation` — the code differs and nothing records why.
7. **Prioritize** as `High`, `Medium`, or `Low` with a one-sentence reason. Rate higher when a reader who trusts the document would build something broken; lower when only wording or naming differs.
8. **Propose one action**: `Code change` (implement the document), `Design correction` (update the document to match the code), or `Accept deviation` (record why the code differs). An intentional deviation never gets `Code change`.

### Step 3: Write the Report

Use [`resources/drift_report_template.md`](resources/drift_report_template.md). Write findings in priority order, High first, with a count summary. Write `No drift detected.` for a clean document.

### Step 4: Report to the User

Tell the user the report path, the counts by priority, and the proposed actions. Do not edit code or documents. Stop.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/drift-report/`):

- [`resources/drift_report_template.md`](resources/drift_report_template.md) — drift report layout.
