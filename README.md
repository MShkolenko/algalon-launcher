# Forever launcher

Starts the World of Warcraft: Forever (Classic 1.60) client against a private realm, without modifying the client
files and without touching the official game setup. Open source (MIT). The official release binaries are built for the
**Algalon Forever** realm (https://algaloncore.com:24713), but the code names no realm: everything realm-specific lives in a
build profile, so anyone can build it for their own server.

The realm side is the TrinityCore fork for WoW Forever by advocaite:
https://github.com/advocaite/TrinityCore/tree/forever (branch `forever`).

| Path | What |
|---|---|
| `windows/` | Windows launcher: one C++ file (`forever-launcher.cpp`), Win32 API, statically linked, no installer. |
| `windows/profiles/<name>/` | A realm profile: `profile.h` (server, portal, CA certificate, names), `launcher.rc` (icon). |
| `windows/profiles/algalon/` | The Algalon Forever realm: the profile of the official releases. |
| `windows/profiles/example/` | A neutral template to copy for your own realm. |
| `macos/` | Native Swift/C macOS launcher, isolated release copy and universal build. See its README. |

## What the launcher does on your computer

The following describes Windows. The [macOS implementation](macos/README.md) uses scoped user
trust and a process-local resolver instead of an administrator helper or hosts-file changes.

It asks for administrator rights once, and only when something is missing, to:

1. add one line to the `hosts` file that points `<portal>.actual.battle.net` (for Algalon: `algalon.actual.battle.net`)
   at the realm server. Other lines are kept byte for byte, a backup `hosts.bak-<id>-<time>` is written first;
2. add the realm's CA certificate to the computer's trusted roots. The certificate carries a critical name constraint:
   it can vouch for `<portal>.actual.battle.net` and nothing else, so it cannot be used to impersonate any other site.

Then, with no special rights:

3. it keeps its own copy of the client next to the official one (`_forever_<id>_`), so the realm never shares the
   official client's cache; Blizzard files are copied, never modified;
4. it starts that copy with its own settings file (`WTF\<config>.wtf`); the official `Config.wtf` is never touched,
   so the game started from Battle.net still goes to the official servers;
5. while the client runs, it replaces one region key in the client's runtime key store (in memory, never on disk)
   with the realm server's public key, so the login to the realm can succeed. It also watches the client's connection
   log and closes the client if it tries to log in at any other host, before the password is sent (this guard is
   built but not yet exercised in a live session).

### Windows addons

Install addons under the private client's `Interface\AddOns` folder. For Algalon this is
`_forever_algalon_\Interface\AddOns`. The first copy starts with the official addons. From 1.2.3 onward
the launcher excludes this directory from the game comparison. Adding, editing or removing an addon
does not trigger a repair. A game update carries the entire private addon directory forward, including
your choice to remove addons. Updates to official addons stay in the official client.

Close the game and any addon manager before a refresh. Use physical directories. If the launcher
cannot copy or verify the addons it leaves the current client in place. Other Interface files still
follow game updates.

Settings and the log are in `%LOCALAPPDATA%\<realm long name>\` (`launcher.ini`, `launcher.log`).

## Build

Visual Studio 2022 or newer with the "Desktop development with C++" workload.

```
windows\build.cmd algalon     the official Algalon Forever launcher (algalon-launcher.exe)
windows\build.cmd example     the template (example-launcher.exe)
windows\test.cmd              tests of the hosts file logic (sample files only, the real hosts is never touched)
                              plus client refresh, addons, saved login, input detection and self-update checks
```

On macOS, `bash macos/packaging/build.sh algalon` builds a universal application using the same
canonical realm profile. See [macos/README.md](macos/README.md) for prerequisites, isolation,
signing limitations, local tests and the verified baseline result.

## Verify a release

Check out the release tag and build the Algalon profile with the same stable MSVC toolset and Windows SDK
as the release. Run `windows\build.cmd algalon` and compare the SHA-256 with the published checksum.
Windows 1.2.3 disables function-level linking to keep the result independent of the checkout path.

## Your own realm

Copy `windows/profiles/example` to `windows/profiles/<yours>`, set your server, portal and names in `profile.h`, put in
your own CA certificate (public part only, with a critical nameConstraints permitting only
`DNS:<portal>.actual.battle.net`) and run `build.cmd <yours>`. Never put a private key in a profile.

## Releases and updates

Releases are published here. A pre-release is a build under test; a full release is what launchers update to.

Self-update follows [docs/update-feed.md](docs/update-feed.md): each full release carries `manifest.json` (version,
URL, SHA256 and size per platform) and its ECDSA P-256 signature, made by the realm owner with
`tools/sign_manifest.py` and a key that never leaves the owner (tests: `python tools/test_sign_manifest.py`).
Launchers verify the signature with the public key in their profile (`REALM_UPDATE_PUBKEY`). No tokens, credentials
or private keys go into this repository or into a launcher.

- **Windows** (`windows/updater.h`, from version 1.1.0): checks the feed at every start (at most 20 s when GitHub is
  slow, plus at most 2 minutes for a download), installs a newer signed build, confirms the new launcher started and rolls back by
  itself when it did not. `update=0` in `launcher.ini` turns it off. Proven end to end against a real GitHub feed:
  update, rollback of a build that dies at start, no retry of that build, a late confirmation racing a rollback,
  refusal of a foreign signature and of a mismatching download.
- **macOS** (`macos/`, from version 1.1.1): implements the same authenticated feed with bounded ZIP
  validation, native signature/identity checks, a single-instance lock, two-way startup confirmation
  and rollback. Native process/recovery tests and the historical1.0.4-to1.1.1 production-feed
  activation pass. New candidates require owner signing/promotion and fresh distribution acceptance; see
  [macOS operational notes](macos/README.md#authenticated-launcher-updates).

## Disclaimer

This is an unofficial fan project for private, non-commercial servers. It is not affiliated with, endorsed or
sponsored by Blizzard Entertainment. World of Warcraft, Battle.net and Blizzard Entertainment are trademarks or
registered trademarks of Blizzard Entertainment, Inc. No Blizzard game files are distributed here. Using a private
server may be against the terms of use of the official service; you are responsible for how you use this software.

## License

MIT, see [LICENSE](LICENSE).
