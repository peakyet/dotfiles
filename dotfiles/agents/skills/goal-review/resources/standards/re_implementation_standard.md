# Re-Implementation Standard

An optional rubric for evaluating a document that describes existing codebase state.

## Core Principle

A document passes if a competent engineer — or a fresh AI session — unfamiliar with the codebase can write functionally identical code on the first attempt using only the document, without guessing or making independent design choices.

## The Zero-Assumption Rule

The document fails if the reader must guess parameter defaults, error handling, design patterns, or output schemas. Every behaviorally significant contract must be explicit.

## Scope of Detail

- **Include** — external contracts (APIs, formats, side effects), behavioral rules (logic, state, errors), performance constraints.
- **Exclude** — syntax (loops, variable names), internal code organization (private helpers), non-observable internal structures.

## Areas to Cover (where applicable)

- Inputs, parameter defaults, and validation rules.
- Output formats, return values, and error behavior.
- State transitions and side effects.
- External dependencies, interfaces, and integration points.
- Performance and resource limits.
