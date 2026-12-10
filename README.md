# MicroSIP Multi-Line

This started as a Private development repository for a Windows version of MicroSIP with multiple active SIP accounts. The prototype branch builds a new voice-only version from MicroSIP 3.23.7. The account menu selects the outbound line and shows registration status. The prototype uses its own portable configuration and disables the stock updater. Add accounts manually in the app. Background registration uses saved credentials, or a line previously activated in the same session. A local registrar test exercises simultaneous registration and outbound line selection without SIP credentials.

The repository vendors the official MicroSIP 3.23.7 source tree in `vendor/microsip`. The Windows workflow applies `patches/multiline.patch` to that source, uses a pinned PJSIP revision and pinned vcpkg dependency recipes, and attaches a Windows executable and checksum to the workflow run. It does not download or extract a MicroSIP source archive during the build. No SIP credentials or local MicroSIP settings belong in this repository or its build artifacts.

It has evolved/devolved into a complete rewrite of MicroSIP now in QT so its universal on Windows Mac and Linux.  YES THIS IS VIBE CODED.

MicroSIP source is distributed under the GNU GPL. See the upstream source for copyright and license notices.

## Windows installer

[Download and run MicroSIP-MultiLine-Setup.exe](https://github.com/TheMoroney/microsip-multiline/releases/download/v3.23.7-multiline.1/MicroSIP-MultiLine-Setup.exe) from the [private release](https://github.com/TheMoroney/microsip-multiline/releases/tag/v3.23.7-multiline.1). Setup installs for the current Windows user, creates a Start menu shortcut, and adds an Installed Apps entry. The installer is unsigned. It contains the exact executable from multi-line build #5.

To bring over your portable configuration, use **Export/Import → Export Configuration** in the portable copy, close it, then use **Export/Import → Import Configuration** in the installed copy. Keep any exported configuration local.

[Installer verification #2](https://github.com/TheMoroney/microsip-multiline/actions/runs/48429800622) checked installation, app launch, shortcut and Installed Apps registration, reinstall, and uninstall with settings preserved. The packaging workflow uses the prior verified portable artifact as its input.

## Verified multi-line prototype

[Windows build and loopback test #5](https://github.com/TheMoroney/microsip-multiline/actions/runs/48424424104) passed. The test registered two local SIP identities, placed an outgoing call using each selected identity, and observed no unregister request during selection. The runner used a software audio device. Incoming calls, audio, and authentication against a live provider still need testing.

[Download the Windows test ZIP](https://github.com/TheMoroney/microsip-multiline/actions/runs/48424424104/artifacts/16345351540). Extract it to its own folder and open the unsigned voice-only `MicroSIP-MultiLine.exe`. Use the main menu to add and select lines. The app uses its own portable settings. No SIP credentials are included.

## Windows downloads

- [Installer](https://github.com/TheMoroney/microsip-multiline/releases/download/v3.23.7-multiline.1/MicroSIP-MultiLine-Setup.exe) adds a Start menu shortcut and an Installed Apps entry.
- [Portable app](https://github.com/TheMoroney/microsip-multiline/releases/download/v3.23.7-multiline.1/MicroSIP-MultiLine.exe) runs directly from a writable folder and keeps its settings there.

Both downloads are on the [private Preview 1 release page](https://github.com/TheMoroney/microsip-multiline/releases/tag/v3.23.7-multiline.1).

## Verified Windows build

[GitHub Actions run #2](https://github.com/TheMoroney/microsip-multiline/actions/runs/48415992669) completed successfully on December 9, 2026. Its [build artifact](https://github.com/TheMoroney/microsip-multiline/actions/runs/48415992669/artifacts/16341113355) contains the voice-only Win32 baseline executable and its SHA-256 checksum. The first run stopped during source extraction. Switching to the runner's 7-Zip resolved that failure.

## Multi-line review

The previous chat described an experimental patch and source ZIP. Those files could not be recovered, so this repository starts with the publisher's 3.23.7 archive and the build recipe. The previous implementation could not be compared with this archive.

The source review found three places that a multi-line change needs to address together.

- Account switching and editing currently remove a registration. Selecting an outbound line must instead keep the other configured lines registered. Edits and deletions must update the affected registration, including when MicroSIP shifts saved account numbers after a deletion.
- The SIP configuration accepts an account object, but still reads the selected account's username and password through global helpers. Each registration needs to use the identity and authentication settings from the account it is registering. Unremembered passwords must continue to follow MicroSIP's existing prompt behavior.
- Registration notifications currently drive one status display. The app needs to distinguish the account that reported a status and the account that received a call. Outgoing calls must use the selected line.

Acceptance testing requires two isolated test accounts: confirm simultaneous registration, inbound calls to each account, and outgoing calls from each selected account. Leave one call active while switching the outbound line. Also check a rejected registration, editing or removing a line, and restarting the app. Enter SIP credentials only in the application used for live testing.
