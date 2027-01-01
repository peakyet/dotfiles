# Feature Specification Standard

The quality bar for the feature document and the design document as a specification, before implementation begins.

## Core Principle

A specification passes if a competent implementer — or a fresh AI session — unfamiliar with the codebase can understand the proposed feature, its motivation, and its trade-offs, and can confirm that major risks and alternatives have been addressed.

## The Alternatives Rule

The specification must include an evaluation of alternatives. It fails if it proposes one path without showing that other viable options were considered and rejected for specific, documented reasons (for example complexity, cost, performance, or scope).

Rejection reasons must state a concrete technical or scope trade-off. Do not attribute a rejection to another person or maintainer without a link to their issue, discussion, or PR. `Rejected by the author: <rationale>` is a valid reason when it states the trade-off.

## Risks & Limits

The specification must name its own constraints: potential failure modes, security and privacy implications, scalability limits, and how each is handled or accepted.

## Content Checklist (where applicable)

- **Problem statement** — the user or business problem being solved.
- **Goals and non-goals** — what the feature will and will not deliver.
- **Success test** — how the goal is checked.
- **Proposed behavior and architecture** — component layout, data flows, and integration with the existing system.
- **Alternatives considered** — rejected options and the reason for rejection.
- **Risks and mitigations** — identified security, scalability, reliability, or complexity risks.
- **Acceptance criteria** — testable conditions for the feature.
