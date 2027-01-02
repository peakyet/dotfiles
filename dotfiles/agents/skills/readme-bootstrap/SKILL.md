---
name: readme-bootstrap
description: "Document a codebase directory tree bottom-up with README.md contracts: leaf code directories get Interface, Invariants, and Side Effects; parent directories get blueprint indexes that link their children. Use when a repository has no directory contracts or they are stale. Documentation only: creates or updates the target contract files, never source code."
disable-model-invocation: false
---

# README Bootstrap: Directory Contracts Bottom-Up

Document a codebase tree with `README.md` contracts. Each code directory gets a **package contract** (Overview, Interface, Invariants, Side Effects, Verification) built from its code; each parent directory gets a **blueprint** that indexes its children. Every claim cites the code that proves it.

## Execution Constraints

1. **Documentation only.** Create or update only the target contract file (`README.md` by default). Do not edit source code, tests, or configuration, and do not commit.
2. **Code-verified claims only.** Every item in Interface, Invariants, and Side Effects cites `[<path>:<symbol>]`. Never infer behavior from a file or directory name. If the code has no explicit invariant or side effect, write `None`.
3. **Preserve human writing.** If a contract file already exists, read it first; keep its existing human-written text and update or add the contract sections. Never overwrite blindly.
4. **Do not run repository code.** Do not execute tests, formatters, scripts, or build tools. Record the verification command for the reader only.
5. **Bounded discovery.** Discover with a breadth-first queue, never a recursive listing of the whole tree. Skip hidden directories, symlinks, `.git`, `node_modules`, `venv`, `dist`, `build`, `coverage`, `third_party`, and other build or vendor output.
6. **Large-scope gate.** If the pruned tree has more than 15 code directories, ask the user before continuing (one yes/no question).
7. **One question per message.**
8. **Artifact-first.** Write the contract files; report changed paths and short summaries in chat.

## Inputs

- **`path`** (optional): root directory to document. Default: the working folder.
- **`target_filename`** (optional): contract file name. Default: `README.md`; use another name such as `CONTRACT.md` when a usable README already exists.

## Outputs

- Contract files at `target_filename` in code directories and their parent directories under `path`.

## Workflow

### Step 1: Discover the Tree

1. **BFS from `path`**: keep a queue of directories; skip the excluded directories in Constraint 5. Skip test-only directories (`tests`, `testing`, `testdata`, or a directory holding only `*_test.*`, `*Test.*`, `test_*.*`, `*.spec.*`).
2. **Keep** a directory if it contains source files (code or schema files such as `.py`, `.ts`, `.js`, `.go`, `.rs`, `.c`, `.cc`, `.h`, `.hpp`, `.java`, `.kt`, `.cs`, `.rb`, `.php`, `.swift`, `.sh`, `.sql`, `.proto`, `.graphql`, `.tf`) or has a kept descendant. Drop the rest.
3. **Record the verification command** from the nearest manifest: `package.json` → `npm test`; `Cargo.toml` → `cargo test`; `go.mod` → `go test ./...`; `pyproject.toml` / `setup.py` / `pytest.ini` → `pytest`; `*.sln` or `*.csproj` → `dotnet test`; `Makefile` → `make test`; `BUILD` → `bazel test //...`; otherwise `None`.
4. **Large-scope gate**: if more than 15 directories are kept, ask the user whether to proceed. Stop if declined.
5. For a large tree you may split kept directories into disjoint subtrees and run one fresh subagent per subtree (at most 5 at a time), each following this skill and returning its child summaries for the parent blueprint.

### Step 2: Write Contracts Bottom-Up

Visit kept directories deepest first.

**Directory with source code (package contract):**

1. List the top-level definitions, then read every non-test source file. Write:
   - **Overview** — one to three plain sentences on the directory's role.
   - **Interface** — public entries: exported classes, functions, types, routes, CLI flags, configuration keys.
   - **Invariants** — constraints, assertions, or preconditions the code explicitly enforces.
   - **Side Effects** — state changes, I/O, network, disk, database, or external calls.
   - **Verification** — the recorded verification command, or `None`.
   Cite each item as `- <description> — [<path>:<symbol>]`.
2. If `target_filename` already exists here, read it, keep its human-written content, and merge these contract sections into it.

**Directory with no direct code but kept descendants (blueprint):**

1. Write an **Overview** and **Subdirectories and Boundaries**, listing each kept child with a relative link to its contract file and a one-line summary from the child's Overview or Interface.
2. If the directory also has direct source files, include the package contract sections too.
3. If the code directly states global invariants or side effects, list them under **Global Invariants** and **Global Side Effects** with citations; otherwise omit those sections.

**Root directory:** write a blueprint that summarizes the top-level boundaries and links every kept child; include its own contract sections if it directly contains source files.

### Step 3: Verify

Re-read every created or modified contract file:

1. Every cited `[<path>:<symbol>]` exists in the cited file (search to confirm).
2. Every relative link resolves to an existing file.
3. Headings, tables, and code fences are well formed.
4. Fix mismatches, and record any directory you could not cover.

### Step 4: Report

List the changed files and any incomplete directories. Suggest running `@drift-report` next to compare the contracts with the code. Stop.

## Resources

All paths are relative to this skill's folder (`~/.agents/skills/readme-bootstrap/`):

- [`resources/templates.md`](resources/templates.md) — package contract and blueprint layouts.
