# Lite Checklist — Create @goal-lite

- **Slug:** goal-lite
- **Date:** 2027-01-02
- **Baseline:** 122bec1, clean before checklist creation; only this checklist present before skill creation.

## Tasks

- [x] Create `dotfiles/agents/skills/goal-lite/SKILL.md` with matching frontmatter. Distinguish small outcomes from known edits (`@quick-change`) and complex goals (`@goal-first`). Leave existing skills alone.
- [x] In that file, define a single conversational flow: clarify only material unknowns one at a time, check reuse, propose the simplest plan with observable success criteria, get one independent fresh-context review, resolve findings, then request approval once. Disclose if review is unavailable.
- [x] In that file, implement after approval, verify against the goal, report evidence and limitations, and stop on scope growth. Require no routine document generation or command sequence.
- [x] Check name, description and linked skill path; walk through a small feature, a new utility, an unclear problem and a task that outgrows the skill. Check git status for unrelated edits.

## Verification

- Skill discovered in the current session. Metadata and symlink checks passed.
- Manual walkthrough (not live runs): battery warning → check existing settings; screenshot utility → plan and verify sample output; unclear reminder → ask about timing; cross-system migration → route to `@goal-first`.

## Assumptions

- [ACK] Keep `@quick-change` unchanged and use a single short in-chat plan.

## Accepted contests

- None.
