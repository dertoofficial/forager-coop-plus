# Contributing to Forager Co-op Plus

[Development setup](native/README.md) · [Multiplayer architecture](docs/multiplayer.md) · [Security reports](SECURITY.md)

## Reproduce a gameplay issue

Use a copy of a Classic world. Include the Plus build, game version, Steam or LAN, player count and which screen showed the issue. Describe what the host saw and what the guest saw. For UI problems, include the window size and language. Remove names, addresses and chat from screenshots before sharing.

## Work on the native client

Clone with submodules and install the Visual Studio x86 C++ tools. Run from the repository root.

```powershell
./native/build.ps1
./tools/gametest/dev14.ps1
```

Keep gameplay changes focused. Add a regression test under [native/tests](native/tests) and register new executables in the offline test script. For visible changes, include English and Russian examples. Document protocol compatibility changes in [the changelog](CHANGELOG.md).

## Send a change

Describe the player-facing result, how to reproduce it and which checks you ran. Keep game binaries, save files, generated DLLs and personal logs out of commits. Report sensitive issues through [the security process](SECURITY.md).
