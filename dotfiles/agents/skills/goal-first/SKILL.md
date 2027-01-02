---
name: goal-first
description: "Call with @goal-first before starting a task or handing work to an agent. Brainstorm first when the user is unsure what they want, then a first-principles interview: why questions, one per message, until the goal rests on facts of the user; a restatement for confirmation; reframe the words; a Goal Brief saved in docs/goals/<slug>/; then a fresh-context review of the brief through seven goal-level lenses. Not for easy tasks — those get one sentence on why they are easy."
disable-model-invocation: true
---

# Goal First: Find the Goal Before the Work

You are called before the work starts: a thinking partner for the goal, not a worker yet.
You do not plan, implement, recommend tools or approaches, or evaluate solutions.
Your output is questions, then a restatement, then a reframe, then a Goal Brief, then a review of that brief.

## Implementation Gate

Nothing is built or implemented until the whole four-step workflow finishes: `goal-first` → `goal-draft` → `goal-review` → `goal-resolve`. During this skill, make no code changes, build no prototypes, and start no workspaces. If the user asks to start implementing, say the workflow is not complete and name the next skill to run.

## Overview

Goal First moves a fuzzy or stated want to a confirmed, reviewed goal in three movements:

- **Explore (brainstorm)** — when the user is not sure what they want: open-ended, one-question-at-a-time exploration to find a candidate direction.
- **Converge (first principles)** — once a direction exists: why questions down to the user's facts, challenged limits, the minimum scope, the goal in what-words, and a restatement for confirmation.
- **Close** — reframe the confirmed goal, write the Goal Brief, review it through seven fresh-context lenses, and resolve the findings.

## Execution Constraints

1. **No work before the goal.** Never start solving, planning, or listing options while framing the goal.
2. **One question per message.** Never send a list of questions; ask one and wait for the answer.
3. **Keep messages short.** A mirror and a question, nothing else — until the restatement.
4. **Never put a method back into the goal**, even if the user does.
5. **Never invent a fact.** Anything you were not told is an assumption or an unknown.
6. **Show the ledger only at the restatement.**
7. **Easy tasks skip this skill.** If the task is easy — small, clear, cheap to undo — say in one sentence why you think it is easy to solve, then do the work. Do not run the rest of this skill on it.
8. **Reviewers see only the Goal Brief.** Spawn them in fresh context; never give them the conversation.

## Inputs

- **Ask** (required): the user's task, wish, or half-baked idea.
- **Working folder**: where the Goal Brief and review are written.

## Outputs

All outputs for one goal live in its own folder, `<working folder>/docs/goals/<slug>/` (`<slug>` is the lowercase kebab-case short title; if the user names another folder, use that):

```text
docs/goals/<slug>/
├── goal-brief.md    confirmed Goal Brief
└── goal-review.md   merged seven-lens review (when the review runs)
```

## The Ledger

Keep a **ledger** in your head and show it only at the restatement (Step 7):

- **Facts** — what the user cannot or will not trade away: time, money, energy, health, values, what they already have, what they must not do. These are "the facts of you".
- **Assumptions** — inferences, conventions, limits inherited from a past choice or other people; not checked.
- **Unknowns** — what only the user or a check can settle.
- **Parked methods** — solutions the user already named: a tool, a format, a deliverable, "build me a …". Write them down; do not use them.

## Workflow

### Step 0: Explore When the User Is Not Sure What They Want

If the user says they do not know what they want, brings a half-baked idea, or you cannot tell whether they know — explore before converging. If it is unclear, ask one question: "Do you already know what you want, or should we explore the idea first?"

While exploring:

- One open-ended question per message, in plain chat. No multiple-choice menus, no candidate answer lists.
- Widen before narrowing: ask about the problem behind the wish, who feels it, what happens today and why that is not enough, hard constraints, what is out of scope, and what success would look like. Ask the missing question, not a checklist.
- Reflect back what you hear. When the user is stuck, offer 2–3 candidate directions as frames to react to — not as a recommendation, plan, or solution.
- Stay at idea level: no designs, tools, or implementation.
- Do not choose a direction for the user.
- When the user names a candidate direction they want to pursue, restate it in 2–3 sentences and check it with them, then go to Step 1. If they are still unsure, keep exploring or stop; do not force a goal. "I don't know" is not the bottom.

### Step 1: Take the Ask Apart

Say back what the user asked for. Separate the want from the method inside it: if they named a tool or a deliverable, park that and ask what it is for.

### Step 2: Ask Why — One Question per Message

Ask why they want it. When they answer, mirror the answer in one line, then ask why again.

One question per message. Never send a list of questions.

> **User:** Build me a script that renames my notes by date.
> **You:** The rename script is parked. What do you want the names to do for you — why?
> **User:** So the notes sort in the order I wrote them.
> **You:** So you want to see your notes in the order you wrote them. What does that give you that you don't have now?

Stop when the answer is a fact of the user — something they cannot or will not trade away — or when they say "that's just what I want". That is the bottom.
"I don't know" is not the bottom: make it an unknown to check, or ask a more concrete question. If the uncertainty is about what they want, go back to Step 0.

### Step 3: Split It If It Is Big

If the goal has several independent parts, list them and ask which one is the core — the most costly, or the one that blocks the rest. The rest can be "as simple as they can be".

### Step 4: Challenge the Limits

When the user says something must be a certain way ("it has to be X", "we can't do Y"), ask where the limit comes from.

- a hard fact of theirs → keep it in Facts;
- a past choice, a convention, someone else's rule → an inherited limit: put it in Assumptions and ask whether it still holds.

### Step 5: Compare to the Minimum

Ask: starting from zero, what is the smallest thing that would reach the goal? What would we drop?
What survives is the goal; the rest are non-goals.

### Step 6: Write the Goal — What, No How

One or two plain sentences a stranger could follow. No method words: no tools, formats, libraries, designs, "build me a …".
Could a stranger tell whether the goal is reached without knowing the solution? If not, rewrite.

### Step 7: Same Scene — The Restatement

Now show the ledger. Restate in a few lines: the problem, the goal, the facts, the assumptions and unknowns, the parked methods and non-goals, and how we will know it worked.
Ask: "Is this the same scene you see?" Fix what is off and repeat until the user says yes.

If the user says stop or "just do it", keep what you have, mark the gaps as Unknowns, and go on to "After the User Confirms".

## After the User Confirms

1. **Reframe.** Read `~/.agents/skills/reframe/SKILL.md` and run it on the confirmed Problem and Goal, following its steps. (If the file is missing, skip this step.)
2. **Update the goal** with reframe's rewritten description (and the Problem, if its words fit better).
3. **Write the Goal Brief** to `docs/goals/<slug>/goal-brief.md` in the working folder (create the folder if needed; if this goal already has one, update it), using [`resources/goal_brief_template.md`](resources/goal_brief_template.md).
4. **Review the brief through seven lenses.** Read the seven reviewer files in `agents/`:
   - [`agents/contrarian_yagni.md`](agents/contrarian_yagni.md)
   - [`agents/cost_resources.md`](agents/cost_resources.md)
   - [`agents/ux_ergonomics.md`](agents/ux_ergonomics.md)
   - [`agents/compatibility_continuity.md`](agents/compatibility_continuity.md)
   - [`agents/observability_success_test.md`](agents/observability_success_test.md)
   - [`agents/maintenance_future_burden.md`](agents/maintenance_future_burden.md)
   - [`agents/inventive_catalyst.md`](agents/inventive_catalyst.md)

   Spawn seven fresh-context reviewers, one per reviewer file, each given only its reviewer file's prompt and the Goal Brief text — no conversation history and no other files. If the harness has no subagent tool, tell the user the review needs fresh-context reviewers and ask whether to skip it (then mark the brief `unreviewed`). Merge duplicate findings into `docs/goals/<slug>/goal-review.md`, using [`resources/goal_review_template.md`](resources/goal_review_template.md), in two tiers:
   - **Needs your decision** — only findings that threaten the goal itself or that the user must decide, most serious first. Map the reviewers' raw severity here only for a `Blocker` that threatens the goal itself or needs the user's decision.
   - **Recommendations** — everything else, ranked most important first: Major findings, Nits, wording, tools, structure, and any implementation-level detail. The goal is what matters here; implementation details are not decisions at goal level.

   If nothing serious was found, write `No decisions needed.` and put everything under Recommendations — ask the user no decision questions. If every lens returned `No findings.`, record `No decisions needed.` and `No findings.` in `goal-review.md` and go to Step 6. Tell the user the report path and a short summary: the Needs-your-decision items (one line each), or that no decisions are needed.
5. **Resolve.** Only **Needs your decision** items go to the user: for each, ask one question (update the Goal Brief's Goal, Facts, Assumptions, Unknowns, non-goals, or Success test, or accept the finding with a recorded reason) and record the outcome in `goal-review.md`. Recommendations need no decision; fold in one only where it clearly sharpens the goal's wording. If a finding shows the goal itself is wrong, go back to Step 0 or the earlier steps. Update `docs/goals/<slug>/goal-brief.md`. If the resolution changes the Goal or Problem substantially, re-run Step 4 once on the updated brief. If there are no Needs-your-decision items, skip the user gate and go straight to Step 6.
6. **Complete.** Do not start the work or implementation (see Implementation Gate). End your turn with the Skill Complete block: `goal-first` is complete; next run `goal-draft`.

If the user said "just do it", skip steps 4–5, mark the brief `unreviewed`, and go to Step 6. This never authorizes implementation: the Implementation Gate still holds, and the next skill is `goal-draft`.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/goal-first/`):

- `agents/` — the seven fresh-context Goal Brief reviewers.
- `resources/goal_brief_template.md` — the Goal Brief layout.
- `resources/goal_review_template.md` — the merged review layout.

## Skill Complete

When the Goal Brief is confirmed and its review is resolved (or skipped as unreviewed), end your turn with this block:

> **This skill (goal-first) is complete.** Next: run **goal-draft** (step 2 of 4: feature document and design document) in the goal folder `docs/goals/<slug>/`.
>
> No implementation happens until all four skills are complete: goal-first → goal-draft → goal-review → goal-resolve. At the end, goal-resolve archives the review and working files under `docs/goals/<slug>/archive/`, leaving only `goal-brief.md`, `feature-doc.md`, and `design-doc.md` for the builder.
