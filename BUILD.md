# Building GameCompReady

The native implementation and build entry point are in [`Native/Full`](Native/Full). Run [`Build-NativeDraft.ps1`](Native/Full/Build-NativeDraft.ps1) with a compatible Zig compiler supplied through its `-Zig` parameter. The build was verified with Zig 0.15.2 on Windows.

Build both executables and run the Windows native test suite from the repository root:

```powershell
$zig = 'C:\Tools\zig\zig.exe'
$out = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ('GCR-' + [guid]::NewGuid()))
.\Native\Full\Build-NativeDraft.ps1 -Zig $zig -OutputPath (Join-Path $out.FullName 'GameCompReady.exe')
.\Tests\Invoke-NativeTests.ps1 -Zig $zig
```

The build produces `GameCompReady.exe` and `GameCompReady-Updater.exe` in the output folder. Copy both user guides (files Guide.md and Anleitung.md in Native/Full) and `LICENSE` (as `LICENSE.txt`) alongside them for a distributable package. The [user guide](Native/Full/Guide.md) covers display recovery and edition limits. The [UI style guide](STYLEGUIDE.md) covers interface changes and verification.

### Unsigned manual releases

For an approved unsigned release, publish the complete ZIP with its SHA-256 checksum in the release notes. State that both executables are unsigned. The [English guide](Native/Full/Guide.md#start-a-session) and [German guide](Native/Full/Anleitung.md#spielsitzung-starten) explain the SmartScreen prompt. Use the complete package for manual installation. In-app updates require the signed release process.

### Prepare a signed release

Code signing is planned for a later release. The steps below apply to signed releases and their update assets.

1. Set the Windows file version in [`VersionInfo.h`](Native/Full/VersionInfo.h) to `X.Y.Z.0` and the product version to `X.Y.Z`. Use the exact stable release tag `vX.Y.Z`.
2. Build to a fresh public output folder. The build uses the built-in GameCompReady category symbols and excludes third-party game artwork. Supply `-UpdatePublisherSha256` with the 64 hexadecimal digits of the SHA-256 hash of the public signer's DER certificate. For an exported DER `.cer` file, use `Get-FileHash -Algorithm SHA256 <certificate.cer>`. The build puts the same certificate hash in the launcher and updater. Keep the signing private key and any private-key export out of the repository and release files.
3. Sign and timestamp `GameCompReady.exe` and `GameCompReady-Updater.exe` with the publisher's code-signing certificate. Verify both with `signtool verify /pa` before packaging. Use the final signed files for all published artifacts. [Microsoft SignTool guide](https://learn.microsoft.com/en-us/windows/win32/seccrypto/using-signtool-to-sign-a-file)
4. After release approval from René, publish a ZIP containing the two signed EXEs, `Guide.md`, `Anleitung.md` and `LICENSE.txt`. Keep debug symbols, local settings, reports and backups out of the release. If the launcher is compatible with the updater and assets already installed, also publish a single signed asset named exactly `GameCompReady.exe` with the asset label `GameCompReady launcher-only v1`. Leave out the standalone asset for releases that require a newer updater or other files. Compare the SHA-256 of the final signed launcher with the uploaded asset's `sha256:` digest in the Releases API. Signing and timestamping change the executable's file hash. [GitHub release asset API](https://docs.github.com/en/rest/releases/assets)

`GameCompReady-Updater.exe` verifies the executable's GitHub SHA-256 digest, Windows Authenticode signature, pinned publisher certificate hash and embedded version before replacing the launcher. It keeps a copy of the previous executable and attempts to restore it if the new process fails to send its startup signal. A new publisher certificate changes the pin. Deliver that change through a trusted ZIP containing both programs.

The current updater pins the exact signing certificate. When selecting a signing provider, check whether you can use the same certificate across releases until renewal. For the first publicly signed version and whenever the certificate changes, distribute both executables in the complete ZIP. Automatic replacement is available for compatible releases signed with the certificate pinned in the installed copy.

The signed update path has been tested locally with a temporary test certificate. Download and installation from a production-signed public release still need verification.

## Issue notifications

Use the issue form for regular bugs and follow the [security policy](SECURITY.md) for suspected vulnerabilities. For notifications, select **Watch → Custom → Issues** in the repository and choose where GitHub delivers them. [GitHub notification settings guide](https://docs.github.com/en/subscriptions-and-notifications/get-started/configuring-notifications)

## License and acknowledgements

GameCompReady source is provided under the [MIT License](LICENSE). The launcher draws its controls, monitor choices, position symbols and program category icons from project-owned artwork. The project is independent of the named game and app providers. The owners retain their rights to their names, marks and artwork. See the [game artwork sources and rights review](Native/Full/Assets/GameIcons/SOURCES.md).
