---
name: goal-lite
description: "Use @goal-lite to turn a small desired outcome into a working, verified result: add a small feature, build a little tool, or solve a bounded problem. One short plan, one fresh review, one approval before implementation. Use quick-change for a known edit and goal-first for complex goals."
disable-model-invocation: false
---

# Goal Lite

Use this when the user knows the outcome but not necessarily the solution. Keep the plan in chat. No routine planning files, stage commands, or separate handoff. Move through the steps automatically except when a question or approval needs an answer.

## 1. Understand the goal

Inspect the relevant files, existing behavior, and constraints without changing anything. Identify who needs what and how they'll know it works. For a reported problem, distinguish the symptom from the suspected cause. Ask one question at a time only if the answer changes the solution or success check.

Proceed if the outcome is narrow, the change easy to undo, and success directly checkable. If it needs coordinated changes across systems, consequential design decisions, or irreversible actions, stop and recommend `@goal-first` with the reason. Apply this boundary throughout; never bypass an active full goal workflow.

## 2. Draft the smallest plan

Check whether an existing feature, setting, or tool already solves the problem. Prefer reuse when it fits. Draft a few lines:

- **Goal:** the observable result, not just the proposed mechanism.
- **Change:** the simplest approach, affected paths or actions, and what's out of scope.
- **Checks:** an action and expected result for each success criterion, including the most relevant failure or regression case.

## 3. Review, resolve, and ask once

Send one fresh-context, read-only reviewer the request, constraints, relevant paths, and draft plan without conversation history. Ask: Does this solve the actual problem? Is there a simpler option? What could break or pass the checks incorrectly? Request only actionable findings with evidence.

Correct valid findings in the plan. Explain any material disagreement using evidence. Ask about unresolved choices rather than guessing. If independent review is unavailable, disclose that and flag the remaining uncertainty; do not call a self-check independent review.

Present the revised plan and a brief review outcome together. Ask **“Shall I implement this plan?”** and wait. Accept plain-language approval. If the user requests revisions instead, update the plan before seeking approval. Respect separate permission requirements, including for installations.

## 4. Build and verify

After approval, check for existing user changes and preserve them. Implement only the agreed scope. Run the planned checks and relevant existing tests. Fix in-scope failures and rerun the checks; stop and explain if blocked or if the plan must expand. Never weaken a check to make it pass.

Report what changed, how to use it, and the observed result for each check. For anything untested, say why and give the smallest manual check. Do not claim success without evidence.
