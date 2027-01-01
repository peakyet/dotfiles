# Contract Templates

Replace `<target_filename>` with the contract file name (`README.md` by default).

## Package Contract — directory with source code

```markdown
# <Directory Name>

## Overview

<One to three plain sentences on the directory's role.>

## Interface

- <public symbol or entry> — [<path>:<symbol>]

## Invariants

- <explicit invariant> — [<path>:<symbol>]  (or `None`)

## Side Effects

- <side effect> — [<path>:<symbol>]  (or `None`)

## Verification

- Run: `<command>`  (or `None`)

## Subdirectories and Boundaries

- [<child>](./<child>/<target_filename>) — <one-line summary>
```

## Blueprint — directory with no direct code but kept descendants

```markdown
# <Directory Name>

## Overview

<One to three plain sentences on the subdirectories grouped here.>

## Subdirectories and Boundaries

- [<child>](./<child>/<target_filename>) — <one-line summary>
```

If the directory also contains source files, add `Interface`, `Invariants`, `Side Effects`, and `Verification`. If its code explicitly states global invariants or side effects, add `Global Invariants` and `Global Side Effects` with citations.
