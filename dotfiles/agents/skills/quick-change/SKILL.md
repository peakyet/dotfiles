---
name: quick-change
description: "Lightweight fast path for a small change that does not need the full goal-first → goal-draft → goal-review → goal-resolve workflow: critique, checklist, optional fresh-context spec review, execution, fresh-context diff review, and triage. Use for small edits, bug fixes, refactors, and spec tweaks. Commands: checklist, exec, review (or goldfish), exit."
disable-model-invocation: false
---

# Quick Change: Small-Change Protocol

Quick Change is the fast path for a small task — one too small to need a Goal Brief, feature document, and design document. The main context is the **Elephant** (planner, builder, resolver); a fresh-context subagent is the **Goldfish** (reviewer).

## Execution Constraints

1. **Small tasks only.** If the task spans several components or needs design decisions beyond a checklist, stop and suggest `@goal-first` instead.
2. **One step per trigger.** Run only the section for the active command. Do not skip ahead without the user's command:
   - Task described → **1. Critique**
   - `checklist` → **2. Checklist**
   - `review` or `goldfish` → **3. Spec review** (after checklist) or **5. Diff review** (after exec)
   - `exec` or "Proceed" → **4. Exec** (only after a checklist exists)
   - `exit` → leave Quick Change
3. **Artifacts in `docs/lite/<slug>/`** — `alternatives.md`, `checklist.md`, `spec-review.md`, `diff-review.md`. `<slug>` is the lowercase kebab-case task name.
4. **Fresh context for every review.** A same-context review is not a review. If the harness has no subagent tool, say so; the user may then choose to proceed without a review.
5. **No project edits before `exec`.** During Critique, Checklist, reviews, and Resolution, write only files in `docs/lite/<slug>/`.
6. **Scope containment.** In Exec, change only the targets listed in the checklist. Do not add unrequested abstractions (YAGNI).
7. **Do not stage or commit.** Leave version control to the user.
8. **One question per message.** Ask one and wait for the answer.
9. **Artifact-first.** Write the checklist and review results to files; share paths and short summaries in chat.

## Workflow

### 1. Critique

Entered when the user describes a small task.

You are the Elephant as a skeptic. Write no project files.

1. **Ground in reality.** Read the target files, their direct callers and tests, and any existing directory `README.md` or user-cited document. Verify claims about external APIs, frameworks, or configs in their real sources before relying on them. A claim you cannot check is tagged `[UNVERIFIED]` with what would verify it.
2. **Challenge the request.** Is this the right problem? Is it needed? Is there a simpler approach? What breaks? Which edge cases, constraints, or assumptions are missing? Lead with the strongest objection.
3. **Alternatives.** If several viable approaches exist, write them to `docs/lite/<slug>/alternatives.md` (options, trade-offs, a recommendation) and give the path instead of discussing them at length in chat.
4. **Close.** State the settled approach and open questions, then ask the user to type `checklist` to plan, or `exit`. Wait for the command.

### 2. Checklist

Entered on `checklist`.

You are the Elephant as planner. Do not write code or a design document.

1. Write or update `docs/lite/<slug>/checklist.md` using [`resources/checklist_template.md`](resources/checklist_template.md): each task as `- [ ]` with its target path (with line range when useful) or command and a brief rationale; list deferred verification, assumptions (`[UNVERIFIED]`, `[ACK]`), and accepted `CONTEST` rationales.
2. **Gating guide.** Recommend a fresh spec review before Exec when the checklist touches two or more production code files, async or concurrency code, a public API, or an `[UNVERIFIED]` assumption. Otherwise say the change is routine and direct execution is reasonable.
3. Tell the user the checklist path; always offer both `review` / `goldfish` (run the spec review) and `exec` (start implementation). Wait.

### 3. Spec Review

Entered on `review` or `goldfish` after a checklist exists.

1. If the checklist is missing or stale after agreed changes, update it first.
2. Spawn one fresh-context subagent with the reviewer file [`agents/spec_reviewer.md`](agents/spec_reviewer.md), the task description, and the full `checklist.md` text — no conversation history. Retry once on failure; if it fails again, record the reviewer as not run.
3. Write the result to `docs/lite/<slug>/spec-review.md`, present a 2–3 line summary, and go to **6. Resolution**.

### 4. Exec

Entered on `exec` or "Proceed" when a checklist exists. If called straight from Critique, do not implement: tell the user to run `checklist` first.

1. Read `docs/lite/<slug>/checklist.md`, including any inline comments or chat adjustments.
2. **Record the review baseline before the first edit:** the starting commit and any pre-existing working-tree changes (Git), or the starting content of each target (non-Git). Keep unrelated pre-existing changes out of the review scope. Do not stage or commit to collect a diff.
3. Implement the unchecked items. Change only checklist targets; follow their rationale.
4. Run the project's tests for the affected targets. Fix only mechanical failures (compile, import, test assertion) within the checklist; never weaken or delete tests. Stop and ask the user if an error repeats, a fix introduces a new failure, progress stalls, or a fix needs out-of-scope changes.
5. Mark finished items `- [x]` in the checklist and give a short test summary in chat.
6. Ask the user to type `review` or `goldfish` to audit the diff. Wait.

### 5. Diff Review

Entered on `review` or `goldfish` after Exec, or for a standalone diff or PR.

1. **Choose the scope before reading the checklist.**
   - *Active task:* every change against the recorded baseline — tracked diffs, staged changes, deletions, untracked files, and commits made during the task. In Git: `git diff <baseline>` plus untracked files. Keep pre-existing changes out.
   - *Standalone:* the supplied diff or PR; otherwise all tracked and untracked changes.
   - If any part of the scope is inaccessible, report incomplete coverage and stop.
2. Spawn one fresh-context subagent with the reviewer file [`agents/diff_reviewer.md`](agents/diff_reviewer.md), the checklist (for an active task), and the complete change content — no conversation history or author justification. Retry once on failure; if it fails again, record the reviewer as not run.
3. Write the result to `docs/lite/<slug>/diff-review.md`, present a 2–3 line summary, and go to **6. Resolution**.

### 6. Resolution

Entered when a review result arrives. Keep this step in chat; do not edit project files.

1. **If the reviewer returned `[LGTM]`** (zero findings):
   - Spec review: stamp `Spec review: LGTM` in the checklist and tell the user to type `exec` (or Proceed). Do not close the task.
   - Diff review: give a short completion summary (changed files, tests run) and ask what next.
   - Standalone diff: report the clean result and stop.
2. **Otherwise triage every finding** into:
   - `PROPOSE FIX` — valid; give the exact change.
   - `CONTEST` — a false alarm or misreading; cite the evidence.
   Number them `[1]`, `[2]`, … with priority (`[P0]` blocker, `[P1]` defect, `[P2]` polish, `[P3]` nit), sorted by severity, `PROPOSE FIX` first. Present the list and let the user override any classification.
3. If the user confirms all findings are contested or dismissed: record the accepted contests in the checklist, then continue as in the `[LGTM]` branch.
4. Otherwise offer the next commands: `checklist` (add agreed revisions or fix tasks), `exec` (update the checklist and implement), or `review` / `goldfish` (re-review). Wait.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/quick-change/`):

- [`agents/spec_reviewer.md`](agents/spec_reviewer.md) — fresh-context Goldfish reviewer for the checklist.
- [`agents/diff_reviewer.md`](agents/diff_reviewer.md) — fresh-context Goldfish reviewer for the change diff.
- [`resources/checklist_template.md`](resources/checklist_template.md) — checklist layout.
