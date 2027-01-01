# Zoom-Out Standard

The quality bar for evaluating the feature document and design document from a high altitude.

## Core Principle

A plan passes if it solves the root problem in the simplest way, uses existing tools and conventions, avoids premature optimization and speculative features (YAGNI), stays at the right level of abstraction, and keeps clear boundaries without low-level implementation detail.

## 0. Context Sufficiency (Prerequisite)

The documents must state what is being achieved and why. If a reviewer cannot tell what the goal is and why it matters, the review fails at this check and asks for context.

## 1. Root Problem Focus

- **Symptom vs. root cause** — the plan must solve the underlying problem, not patch a symptom.
- **Alignment** — the plan must serve the Goal Brief's Goal and Success test, not a different or expanded goal.

## 2. Simplicity & Extensibility

- **YAGNI** — reject features, abstractions, and code paths built only for speculative future needs.
- **Premature optimization** — reject caching, sharding, queues, and similar complexity before a bottleneck is proven.
- **Minimum version** — the plan targets the smallest product that reaches the Success test; everything else is deferred.
- **Minimal data flow** — data passes through the fewest components that make sense.
- **No dead ends** — interfaces leave room to extend later without building the extension now.

## 3. Altitude Control

- **Premature detail** — high-level sections cover architecture, interfaces, and data flow, not helper functions or loop variables.
- **Workarounds vs. structural fixes** — prefer fixing the root component over local workarounds.
- **Right placement** — new logic sits in the layer or component that owns that concern.

## 4. Leverage Existing

- **Codebase reuse** — reuse existing utilities, classes, and modules where they are stable, maintained, and inside dependency boundaries.
- **Pattern consistency** — follow established patterns in the codebase.
- **Platform standards** — use established ecosystem frameworks and standard libraries instead of bespoke solutions.
- **Anti-patterns** — flag known anti-patterns, such as bypassing standard authentication or hardcoding deployment configuration.
