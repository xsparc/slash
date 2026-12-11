# Source build and input foundation

Reviewed 2026-12-09 at `25e8b4061098a2472b945488a1a1fced70b27110`.
No open/closed PRs, issues, CI, test suite or roadmap existed. The repository
contains C++ exercises and excludes all Content assets. Missing maps and actions
prevent a clean checkout from reproducing the original gameplay exercise.

## Selected advancement

Restore a verifiable source foundation before adding character features. The
baseline fails to build against the available UE 5.8 because its V5 target
settings conflict with the installed editor's shared build products. Select an
explicit 5.8/V7/include-order baseline, remove the unnecessary Marketplace IDE
plugin dependency, and replace an unused project-relative debug include with
the actual component header. This is a source migration; 5.4 asset compatibility
is not claimed.

Bird input previously cast-asserted on ordinary input components and attempted
to bind absent actions. Mapping installation happened only at BeginPlay, so late
possession could miss it and unpossession left it installed. The implementation
now tolerates absent configuration, refreshes on local pawn restart, remembers
the exact installed subsystem/context, and removes that mapping on unpossession
and EndPlay. Other contexts remain installed. Use a dedicated context per pawn:
shared mapping ownership is not reference-counted by this implementation.

Finite analog forward input is clamped; reverse and heading-relative movement
are preserved. Nonfinite movement/look values are ignored. No new keyboard,
mouse, gamepad, network or asset-loading subsystem is introduced.

## Evidence and limits

`scripts/verify.ps1` builds both native targets and runs real Unreal automation
with temporary engine worlds, actual actors, actions and a local-player input
subsystem. The report checker requires both exact test identities and completed
success, so an empty test selection cannot masquerade as a pass. Portable tests
cover failure/incomplete/duplicate/unrelated reports and actual CLI exit status.
GitHub-hosted CI verifies that harness and PowerShell syntax; it cannot build
Unreal without a separately provisioned licensed engine runner. No untrusted PR
is assigned to an operator's self-hosted machine.

There was no configured formatter, separate type checker or OpenSteward registry.
Native UHT/C++ compilation provides type checks; changed Python is checked with
Ruff and the PowerShell harness is parsed. Direction/evidence review is native
to this repo, not certification by the installed plugin's own registry.

This is a build/input repair, not a playable scene, renderer test, cooked build
or asset migration. The next cycle needs either the original redistributable
Content files or a new asset-independent exercise scene. Engine build and test
results are retained on the Draft PR; no merge or release is authorized.

Primary references: Epic's [automation framework](https://dev.epicgames.com/documentation/en-us/unreal-engine/automation-test-framework-in-unreal-engine)
and [Enhanced Input lifecycle](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine).
Those live pages currently target a newer version; the installed 5.8 headers and
the actual 5.8.4 build/runtime are the compatibility evidence for this change.

## Local verification result

`scripts/verify.ps1` passed on UE 5.8.4: both Win64 Development targets compiled,
and `Slash.Actors.Construction` plus `Slash.Actors.BirdInput` succeeded with no
test warnings/errors. The initial native test exposed an incorrectly constructed
test LocalPlayer; supplying its Engine outer and normal subsystem lifecycle
corrected the fixture. The report checker rejected that failed run despite the
editor's zero exit status. Three portable unittest cases, Ruff lint/format,
Python compileall, PowerShell parse and `git diff --check` passed.
Other-platform SDK warnings during editor startup are not Win64 build failures;
no qualification of those platforms is inferred.
