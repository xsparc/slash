# Slash

A C++ Unreal Engine learning project with a flying pawn, item actor and character
scaffold. This checkout contains **source only**: the original maps, meshes and
Enhanced Input assets are not in Git. It is not a packaged or playable game.

## Build and verify the source

Use a licensed **Unreal Engine 5.8** installation, its supported Visual Studio C++
toolchain/Windows SDK, PowerShell 7 and Python 3.11+. The verified baseline is
5.8.4 on Win64. Earlier 5.4 assets have not been migrated or qualified; preserve
them separately before any future editor conversion.

```powershell
./scripts/verify.ps1 -EngineRoot $env:UE_ROOT -Python python
```

`UE_ROOT` is your own engine installation directory. The script builds both
`SlashEditor` and `Slash` Development targets, opens the built-in Entry map in an
unattended NullRHI editor and runs `Slash.Actors.*`. Every run creates a new
`Saved/Automation/<run>/index.json`; missing, incomplete, failed or unrelated
test reports fail verification even if the editor returned exit code zero.
The Marketplace VisualStudioTools plugin is not required to compile this project.

The engine tests instantiate actual actors without project assets. They check
components, empty/legacy input setup, configured action binding, analog/reverse
movement, heading, nonfinite input and mapping installation/removal across pawn
ownership. A mapping context used by this pawn must be dedicated to this pawn;
the subsystem does not reference-count shared context ownership.

Portable harness checks (also run by GitHub Actions):

```sh
python -m unittest discover -s tests -v
python -m compileall -q scripts tests
```

Hosted CI verifies the report acceptance harness; it does **not** contain Unreal
Engine or claim to compile gameplay. Engine verification requires the command
above on a licensed Win64 machine. No self-hosted runner is automatically used
for code from pull requests.

## Continue the gameplay exercise

Create a new map and a Bird Blueprint using your own redistributable assets.
Assign `BirdMappingContext`, an Axis1D `MoveAction`, and an Axis2D `LookAction`;
map keys/axes to those actions, then place/possess the pawn. Without assignments
the source actor safely stays unbound. Restarting local possession refreshes its
mapping; unpossession/end play removes only its installed context. Movement is
clamped to [-1, 1] and nonfinite move/look input is ignored.

The current game/editor map settings refer to the original untracked content;
the verification command explicitly uses `/Engine/Maps/Entry`. Restoring those
assets or replacing them with a redistributable starter scene is the next
gameplay milestone. Rendering, controller hardware, packaged content and other
platforms are not qualified by the headless source tests.

See [direction and evidence](docs/foundation.md) for scope and verification.
