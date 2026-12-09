# MicroSIP Multi-Line

Private development repository for a Windows version of MicroSIP with multiple active SIP accounts. The initial Windows workflow establishes a voice-only MicroSIP 3.23.7 baseline. A baseline build does not provide simultaneous account registrations.

The Windows workflow downloads the [official MicroSIP 3.23.7 source archive](https://www.microsip.org/source) and checks its SHA-256 against the original archive supplied for the project. It uses a pinned PJSIP revision and pinned vcpkg dependency recipes. Successful builds attach a Windows executable and checksum to the workflow run. No SIP credentials or local MicroSIP settings belong in this repository or its build artifacts.

MicroSIP source is distributed under the GNU GPL. See the upstream source for copyright and license notices.
