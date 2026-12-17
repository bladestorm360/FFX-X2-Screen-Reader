# Release procedure — GitHub Releases

A request to **prepare release X.X** authorizes the complete release: update the
player documents/version, build and verify, guarded-deploy, prepare the online
assets, commit/push the reviewed source, tag, verify the draft assets and
publish the GitHub release. This follows FFPR Core's release convention. GitHub
Releases replaces Dropbox delivery. Sending messages to other people remains a
separate action. Repository renames and history rewrites require their own
explicit authorization; they are not routine release steps.

Repository/downloads: https://github.com/bladestorm360/FFX-X2-Screen-Reader

## Developer build and CI

A clean Windows checkout uses the build steps in the [README](../README.md#building-from-source).
The repository's dependency lock covers the public MinHook and SDL3 archives.
The fetch command verifies SHA-256 before extraction. Explicit toolchain and
dependency paths still work in the shared development environment. The bundled
Windows build runner uses the same two shared slots and hard 2 GB aggregate
limit per build tree as the workspace runner. An ordinary build stages the
payload. Run the guarded deploy step after verification and outside the slot.
`--no-deploy` still stages only.

The Windows workflow builds the x86 release profile and runs the public native
and synthetic installer suites. The public suites report the private-fixture
and locked PRISM cases they skip. Full local checks require the external
evidence and locked runtime. The installer runner accepts an explicit
`FFX_PRISM_TEST_PACKAGE` runtime directory, and the full suite fails when its
dependencies are missing. Record the checks and exact revision before release.
The batch files use Windows line endings. Git preserves both hash-pinned
installer inventories byte for byte even when automatic conversion is enabled.

Reusable setup checks the [published stable GitHub release](windows_installer_20261007.md#github-updates)
on Install. Publish the verified, incremented
`ffx-x2-screen-reader-<version>-payload.zip` under its matching `v<version>` tag.
The first online release also publishes the standalone `InstallFFXScreenReader.exe`.
Link to that EXE from later release notes until the setup itself needs replacement.
After publication, confirm that the latest-release API exposes the asset's
SHA-256 and byte count and that they match the independently verified ZIP.
Players with updater-enabled setup can reuse it for compatible releases.

## Standard procedure

1. Read guidance/memory and inspect the existing branch, remote owner/visibility,
   worktree, tags and releases. Preserve other work, settings, saves and previous
   packages. Never overwrite a published release or replace its asset without
   an explicit same-release replacement request. Preserve original bytes and
   record the replacement source/checksums without moving an existing tag.
   Check the source-content boundary, including staged files and all published
   history. Commercial-game bodies, raw inputs and analysis exports stay outside
   every Git tree. A known retained game-code object blocks making that repository
   public even after its reachable refs were sanitized.
2. Update README, CHANGELOG and controls from actual features/bindings, retaining
   credits and known issues. Use short paragraphs and semantic Markdown lists
   for separate issues/credits; single source newlines collapse on GitHub.
   Verify rendered HTML structure rather than relying on source wrapping.
   Set the requested public version in `src/native/build_version.hpp` and pass
   it to the packager. The native Windows resource and startup log use that
   version. Setup and the launcher bootstrap have independent versions.
3. Run applicable native/worker/startup/utility/profile checks. Reuse prior native
   fixture evidence only with matching source/input hashes and explicitly record
   metadata-only differences. Build with
   `src/proxy/build_dinput8.bat --release --no-deploy`. Check warnings, x86 PE and
   numeric/string file/product version. Release excludes the developer console.
   Verify the clean-checkout build and public Windows workflow for the release
   source alongside the full applicable local checks. Build and verification
   run without launching the game.
4. Confirm closed game/launcher processes and use `src/proxy/deploy.bat`. Verify
   actual compiled executable profiles/dependencies, all seven installed/staged
   hashes, launcher XML and locked PRISM receipt. Keep settings/saves unchanged.
   If deployment is blocked, report the blocker; do not compile/package an
   installer from an unverified payload. Never replace running modules.
5. Run installer source tests, then package with
   `src/installer/package_release.ps1 -Version '<version>'`. Pass
   `-RuntimeDirectory` when the locked PRISM source is outside its standard
   location. The setup EXE carries two stock inventories. The separate ZIP
   carries seven native payload files, the repository README as
   `FFX_SR_README.txt`, 15 PRISM files, the source lock, file checksums and
   the release tag marker. Existing matching PRISM is read-only.
   Use the [exact-artifact Defender gate](features/distribution/security_20261024.md)
   for the setup EXE, payload ZIP and every DLL in the ZIP. Scanner errors or
   unavailability block packaging. Sign with the established trusted identity
   where available and record signature gaps and unresolved reports.
6. Verify the final installer and ZIP with `src/installer/verify_release.ps1`
   and the short- and long-path fixture installs and upgrades. The verifier
   checks the exact layout, release tag, staged bytes and PRISM hashes. Verify
   the safe list and settings survive the upgrade, the README matches the
   published source, and a current installation makes a metadata-only check.
   Registry fixtures use the in-memory backend. The packager preserves prior
   local online assets.
7. Review the intended source/document diff and content audit. Commit/push the
   current branch to the existing user-owned remote. Build output, local receipts,
   packages, logs and commercial-game evidence remain uncommitted. Create/push an
   annotated `vX.X` tag at the verified source commit. Check local/remote tag and
   commit identity. A release asset is distributed through Releases, not Git blobs.
8. Write release notes with the setup download, known issues, README and ZIP
   SHA-256. Upload the payload ZIP to a draft at the verified tag. Include the
   standalone EXE when first publishing or replacing setup. Download draft
   assets into ignored verification storage and compare their hashes with the
   local assets. Publish the verified draft and mark it Latest. Verify the
   public setup URL, stable release state, tag, ZIP digest and download.
9. Record the final release URL, tag/source commit, hashes and evidence here and
   link them from concise memory. Commit/push the final publication record without
   altering tagged code or distributed bytes. Verify clean worktree and remote
   branch identity. Return a short public release/download link.

Ordinary developer deploy verifies PRISM read-only; it does not upgrade/repair it.
The installer retains the explicit launch-repair preview/confirmation/backup
workflow. No real registry repair or gameplay probe is part of a release.
Implementation/offline verification and user gameplay confirmation remain distinct.

## Release 1.0.4 refresh — December 17, 2026

The owner requested a same-version replacement. On December 17 at `13:48 UTC`,
the stable download on GitHub release `485580378` was verified with the refreshed
payload. The published `v1.0.4` tag still points to its original source. The
replacement was built from `98331cee88c761d4ded7ba19f8fde3b7fd2e6189`, which
passed the clean Windows build and public test suites.
[GitHub release](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.4)
[Windows run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/50066511215).

The replacement uses native Besaid progression gates for the optional
Hide unreachable destinations setting. Retained scene and collision fixtures
verified the unlock sequence and the drop of stale results. The bounded x86
proxy build reused verified launcher and dependency binaries. Defender
definitions `1.467.33.0` reported no detections on the exact package files.
The exact payload passed fresh-install and upgrade fixtures, including with
the public online setup. An installation already on 1.0.4 makes a metadata-only
check. The game is uninstalled and gameplay confirmation remains pending.
[Besaid checkpoint](plan.md#december17-besaid-destination-filter).

| GitHub asset ID | Bytes | SHA-256 |
| --- | ---: | --- |
| 896048196 | 2,662,978 | `e6f632968075c0a87c2e54d0d715b82c848be311f99a7c032cc66e63ad726a4f` |

The staged download, anonymous download and verified local ZIP matched.
The original published ZIP is preserved with the test and publication receipts
in `C:\Games\Dev\Custom\FFX\Analysis\FFX\BesaidFilter-20261217`.

## Release 1.0.4 — December 16, 2026

GitHub release `485580378` was first published as Latest on December 16 at
`23:05:04 UTC` after confirming the repository had no open pull requests.
All fourteen reviewed requests were hand-merged and closed, with partial
adoptions for #43 and #45. The annotated tag `v1.0.4` object
`917595046198384d37338c31ffdd0a25402e9368` points to source
`76624a42f0e6246c801d756e60353765f85a14f8`.
[GitHub release](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.4)
[Hand-merge record](plan.md#december15-hand-merges-and-version-104).

The bounded x86 proxy rebuild and focused navigation fixture passed with
warnings treated as errors. The payload reused the prior verified native and
managed launcher binaries and the locked dependencies. The clean Windows
workflow built all components and passed its public native and installer
suites. The game was uninstalled. The combined release awaits gameplay
confirmation. [Windows run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/49926179631).

The 952 installer assertions and 134 hosted dependency assertions passed.
Exact-package fresh installs and 1.0.3 upgrades passed on short and long
fixture paths, including with the existing public setup. The draft download and
anonymous public download matched the local ZIP's size and SHA-256. Microsoft
Defender definitions `1.467.31.0` reported no detections on the exact ZIP, its
six DLLs and the locally rebuilt setup. The release links the existing unsigned
online setup from 1.0.3.

| Asset | GitHub asset ID | Bytes | SHA-256 |
| --- | ---: | ---: | --- |
| `ffx-x2-screen-reader-1.0.4-payload.zip` | 892895622 | 2,662,850 | `5ffeee817cfa336f87ef33d05c4383c32b4ab916d00e6eda338545371110135a` |
| Reused `InstallFFXScreenReader.exe` | 813860283 | 332,800 | `e3b58f47d4ccf3db57e0f7f13e1929311f7073825bb0d8c6872248c478482d0b` |

Build, offline, package, Defender and publication receipts are in
`C:\Games\Dev\Custom\FFX\Analysis\FFX\Release-1.0.4-20261216`.

## Release 1.0.4 — December 15, 2026

The owner requested an initial local package after reviewing PRs #34 through
#47. GitHub Latest was 1.0.3 at that checkpoint. The December 16 build
superseded this local staging package. The game was uninstalled on the build
machine. [Hand-merge and offline test record](plan.md#december15-hand-merges-and-version-104).

Production source `017834dd1d1b54b638dacb425eb68a8830a99ed6` passed the clean
Windows build. The guarded local x86 build produced the native proxy and
launcher. The local C++/CLI linker lacked `MSCOREE.lib`, so the package reuses
the hash-verified managed launcher from 1.0.3. Its source is unchanged from
that release and builds in CI. [Windows run](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/49670127651).

The installer passed 952 synthetic assertions and 134 hosted dependency
assertions. The final setup and ZIP passed exact-file fresh installs and
1.0.3 upgrades under short and long paths, including README, settings and
safe-list preservation. The verifier matched the package inventory and PRISM
lock. Microsoft Defender definitions `1.467.9.0` reported no detections on
the exact setup, ZIP and six DLLs. The setup is unsigned.

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `InstallFFXScreenReader.exe` | 332,800 | `f25994558e09d49b2379118038c6838e84e95a3efd48c6d5350dae0db1b0d91b` |
| `ffx-x2-screen-reader-1.0.4-payload.zip` | 2,663,779 | `fc1ab6444cd007fda8789aa85025fb4c2107a4a317650d01128ebe6977be569b` |

Local test, package and scan receipts are in
`C:\Games\Dev\Custom\FFX\Analysis\FFX\PR34-47-20261215`.

## Release 1.0.3 — November 30, 2026

The first reusable online setup is published as the latest stable release.
Choose Install to check GitHub. A fresh installation or an older version
downloads the verified payload, including the README and locked PRISM runtime.
A current version checks release metadata only. Upgrades preserve accessibility
settings and the mod safe list. Players can keep this setup for compatible
updates. [GitHub release](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.3).

The annotated `v1.0.3` tag object `0e7b2049f35641d3e363bdf5f98d95d1ff650966`
points to `80099daffe5dfb2ae7e4bf6c9907f057b857b470`. The release-only x86 build
completed without compiler or linker warnings. Native code differs from the
previously verified `cb4c88eaa1c00667da26adcd9bfcba6e3b374f08` only in build
version metadata. Both retained reader profiles covered 177 hook sites. All
six trial guides passed in development and release fixtures. The exact tagged
commit passed the clean Windows build and public native and installer suites.
[Windows check](https://github.com/bladestorm360/FFX-X2-Screen-Reader/actions/runs/46480489152).

The full installer suite passed 952 assertions and the final-artifact dependency
suite passed 134. Short- and long-path tests used the exact release files for
fresh installs and upgrades. The package verifier matched all seven payload
files and all 15 locked PRISM files. The production updater downloaded the
published ZIP from GitHub, verified it, recognized the installed-version metadata
and refused a downgrade in a fixture. The game was uninstalled during this
session. The owner requested publication with local deployment held, and this
build awaits gameplay confirmation.

Microsoft Defender definitions `1.463.542.0` reported no detections on the
exact setup, ZIP and six DLLs. The signing module was loaded explicitly in the
x86 PowerShell host during packaging. The setup is unsigned and the historical
Windows Security download report remains unresolved.

GitHub release `463760974` was published November 30 at `18:15:41 UTC`. Both
authenticated draft and anonymous public downloads matched the scanned local
artifacts byte for byte. The public latest-release API returned these sizes,
SHA-256 digests and download URLs.

| Asset | GitHub asset ID | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| `InstallFFXScreenReader.exe` | 813860283 | 332,800 | `e3b58f47d4ccf3db57e0f7f13e1929311f7073825bb0d8c6872248c478482d0b` |
| `ffx-x2-screen-reader-1.0.3-payload.zip` | 813860287 | 2,648,936 | `d846af3a3328f46164fbdef49c9a04a805fc8c43b0e0969a65e34669bce478bd` |

Local build, package, Defender and publication receipts are in
`C:\Games\Dev\Custom\FFX\Analysis\FFX\Release-1.0.3-20261130`.

## Release1.0.2 — November4

Local package/deployment, GitHub draft and anonymous public download verification
are complete. The user explicitly approved publication with the unsigned status
and unresolved historical download report documented. [Release1.0.2 is published
as Latest](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.2).
This release includes the completed November1–4 navigation, shop details,
Blitzball setup/possession, equipment overflow and controller puzzle guidance
fixes, plus the existing October24 installer hardening. PR1 contribution from
Paul Lemm/Sephiroth101 is adapted with attribution and existing ownership guards.
No remote PR merge is implied.

Canonical warning-free x86 release build,1.0.2.0 native/setup metadata and startup
forwarding pass.525 prior feature/test inputs are unchanged; the shared release
header alone differs from the526-input November4 closure. Source-matched reader,
utility, geometry, settings and controller evidence is retained. The final
launcher adapters pass eight startup languages/seven actions/64 settings
transitions. Both compiled profiles, guarded deployment, all seven scanned/
staged/installed hashes, read-only PRISM and unchanged INI pass.

Installer807 source assertions,20 scan-gate cases,130 final-EXE dependency
assertions, actual final-EXE88/306-character install/reinstall,26 embedded
resources, pinned PRISM/licenses, versions, source documents, all checksums and
the exact five-file ZIP pass. Defender4.18.26100.4, engine1.1.26100.4,
definitions1.463.110.0 reports no detection on the exact EXE/ZIP/all six embedded
DLLs; protection remains enabled. Signing is unavailable. The old reported
download detection remains unresolved and no universal acceptance is inferred.

ZIP SHA256 `6e43b43beab82f98985d4e05eb9d23d7b1fcfc132056f6fb0632a50e8cc4e015`.
Installer SHA256 `e28c27b663d984d90f164d37e441ff70ac10f21774d86a0961e39e95e1e80847`.
Evidence: `install/release-1.0.2-20261104`; prior packages and published1.0.1
are preserved. Actual gameplay/hardware/audio remains user-side. No game launch,
Tester Logs/saves, real registry repair, security-setting changes, external
sample upload or delegation occurred.

Reviewed source `7387db8d8c4ce4ef0cae5f9835598ffc819af88f` and annotated `v1.0.2`
tag object `12f743cc4924388401f28a214bf24aa816133684` are pushed and remotely
verified. Release433845958 contains one2,606,259-byte ZIP asset709300423. GitHub's SHA256
digest and the authenticated draft download both match the local ZIP above.
`draft-verification.json` records the source, tag, size, server digest and
downloaded hash. After the explicit reply “Publish1.0.2,” that exact draft was
published as Latest at2026-11-04T13:20:44Z. Anonymous public metadata and ZIP
download match the approved tag/source/asset/size/SHA256; release is non-draft
and non-prerelease. `publication-approval.json` and
`publication-verification.json` retain the decision and final evidence. Previous
releases/assets/tags and all packaged bytes are unchanged. Only these final
publication records are committed after the verified tag.

## Release1.0.1 — October23

October24 same-release installer follow-up was built and verified locally at the
user's request; that1.0.1 replacement was not published. Its hardening is included
in1.0.2, whose publication the user explicitly approved with the original
Edge/Defender report still unresolved.
[Security record and exact hashes](features/distribution/security_20261024.md).
The candidate changes setup DLL-search security/publisher metadata and adds a
mandatory packaging scan gate. All26 resources/424 prior native inputs match
the deployed1.0.1 payload. All local checks and exact-artifact Defender scans
pass; this does not close the download report. The published asset/tag below
remain unchanged. Original local ZIP
and package are preserved under `install/release-backups/1.0.1--20261024-031739-bc92d295`.
Candidate ZIP SHA256 is
`89efe9c345b5845803fd517c8e0015b1bbee064ced2ef26d3e62830d088336f0`.

The requested release includes the [all-six destruction-sphere flag repair](features/puzzles/destruction_flags_20261022.md)
and [launcher language/settings repair](features/distribution/launcher_languages_20261023.md).
The user confirms Besaid sphere collection in gameplay. The remaining Baaj check
is remote reproduction of the Ruins unlock through normal gameplay without
warps. A tester reported Zanarkand missing, but its flag was already present in
the supplied save; a missing Zanarkand flag is not established. Actual launcher
focus/audio confirmation remains pending. Exit direction behavior is unchanged.

Local verification is complete. Warning-free x86 release build and native/setup
1.0.1.0 metadata pass; the development console is excluded. Startup forwarding,
both native utility modes/all-six collection cases, final launcher adapter with
eight startup locales/seven actions/64 settings transitions, both compiled-image
preflights, guarded deployment and all seven installed hashes pass. Previous
native/reader/original-bytecode evidence is reused with matching feature-input
hashes; native release identity is separately recorded. No game was launched
or controlled by the agent and no Tester Logs was accessed.

Installer source805 assertions, actual final-EXE dependency130 assertions,
actual final-EXE short98/long316-character install/reinstall,26 embedded
resources, pinned runtime/licenses, every checksum/source-document equality and
the exact five-file ZIP pass. Saved settings and the published1.0 package are
unchanged. Evidence and source fingerprints are in
`install/release-1.0.1-20261023`; `verify_release.ps1` independently verifies the
final package. Full current-content/local-history audit is clean, including1092
Git blobs; all33 staged changed source/document files also pass the source-content
audit. Publication is complete: the verified draft and anonymous public download
match the local ZIP, and GitHub marks1.0.1 Latest, non-draft and non-prerelease.

- ZIP: `releases/1.0.1/ffx-x2-screen-reader-1.0.1.zip`,2,595,055 bytes.
- SHA256: `d38fdcd355f52f0de1891f765c66f24a51353aedc3b5e69d023ba54201218f52`.
- Installer SHA256: `325918052b964647b5278c340117be58ee0833ae4d1e1fd4d23b7c13b2a9939b`.
- Local receipt: `install/release-1.0.1-20261023/verification.json`.
- Public release: [FFX Screen Reader1.0.1](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.1).
- Source commit: `5dc8cf66c81bbcba64ab52f286406d4959e80358`.
- Annotated tag: `v1.0.1`, object `bf93cf9e23732dfbc13851175c2942a3084474b5`.
- Release ID422032602; ZIP asset ID669617780. Full publication/readme and download
  evidence: `install/release-1.0.1-20261023/publication-verification.json`.

The first tag-lookup API returned404 after the draft creation succeeded. The
release listing recovered that existing draft; no duplicate was created. Its
tag/source/asset size/digest and downloaded bytes were checked before publication.
Player-document bytes match the packaging worktree; their LF-normalized text
matches the source tag. Packaged changelog/controls retain Windows CRLF while
Git stores LF. GitHub's rendered README has semantic headings and lists.
No game launch/control/probe, real registry repair or tester
submission access was performed. The final publication-record commit changes
only delivery records; tagged code and distributed bytes remain fixed.

Luna (`gpt-6-luna`, medium) supplied the bounded README/changelog/controls update.
Sol reviewed against the verified behavior, removed extra spacing and applied
the user's later Besaid/Baaj/Zanarkand clarification before packaging. Exact
packaged player-document equality passes. No delegated issue remains; all
implementation, source review, build/deploy, verification and publication work
stays with Sol. No Astra was used.

## Release1.0 — October21

The user explicitly resumed deployment/installer packaging and requested public
GitHub publication.1.0 includes the four completion assists previously called
local0.6 and all October21 battle/menu/HP repairs. See the changelog and
[feature register](features/status.md). Newly reported fixes retain their listed
pending gameplay checks; a final version number does not close known issues.

The pre-release source/HP native/worker evidence is in
[the HP record](features/battle/hp_sources_20261021.md). The only subsequent native
behavior change is the release startup stamp; Windows version resources and
installer metadata are1.0.0.0. Release build/deployment/installer/package/GitHub
receipts are retained under `install/release-1.0-20261021`.

Local verification is complete: warning-free release build, guarded deployment/
all7 installed hashes, source805/actual dependency130 installer assertions,
actual final-EXE short/long install/reinstall,26 embedded resources and the exact
five-file archive pass. Settings and0.5.7/0.5.8/0.5.9 packages are preserved.
The independent verifier is `src/installer/verify_release.ps1`.

- Source: `625af61d685b335d86314b0aefde9c04d815940e`.
- Annotated local tag: `v1.0`, tag object `f7a3e6f02d016b7660bcf6ca3045cfc10d4f6c56`.
- ZIP: `releases/1.0/ffx-x2-screen-reader-1.0.zip`,2,593,240 bytes.
- SHA256: `768c49042b3c73966a97656ed0f22973402860c908614b0b90d17ddd49a2963d`.
- Receipt: `install/release-1.0-20261021/verification.json`.

Luna (`gpt-6-luna`, medium) supplied the bounded README/changelog/controls update.
Sol reviewed/corrected wording/format and verified their exact packaged bytes;
all native/version/build/deployment/installer/repository work was retained by Sol.
No Astra or unresolved delegated edit. Known gameplay limits remain in the player
documents. Failed manual reflection in a64-bit host and a fixture call missing
its explicit PRISM test environment were corrected in the x86 independent
verifier/configured test host; those failed invocations are not passing evidence.

Publication is complete. The user deleted the old private repository after the
authorized CLI DELETE returned HTTP403. Authenticated owner/name404 was verified
before creating a fresh private repository, restoring clean master/three tags,
and making it public. New repository ID1428963798 differs from old ID1191559099.
All32 known removed objects return404 in the replacement repository; the known
source blob also returns404 anonymously after publication. These checks establish
API inaccessibility, not physical erasure of GitHub backups.
[Replacement/access evidence](features/remote_cleanup_handoff_20261020.md).

- Public release: [FFX Screen Reader1.0](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0).
- Release ID420089987; published October21 at21:51:23UTC; Latest, non-draft and
  non-prerelease. Asset ID663887107 is the ZIP above.
- Uploaded draft and anonymous public downloads match the recorded ZIP SHA256.
- The user chose to leave collaborator permissions unchanged on the replacement;
  no collaborator invitations were sent.

After publication, the user requested accessible formatting in GitHub's
`README.md`. Commit `71ac394` splits long paragraphs into short paragraphs and
semantic lists. GitHub's renderer and the published README HTML contain nine
separate known-issue items and seven credit items. This verifies HTML structure;
an actual screen-reader session was not run by the agent. The mistaken initial
packaged-text edits were discarded before commit or packaging. The release ZIP,
installer and tag remain byte-for-byte unchanged. Packaged-document equality is
against tagged source625af61, before this website-only formatting correction.

Final publication and README receipts are in
`install/release-1.0-20261021/publication-verification.json` and
`readme-public-verification.json`; external replacement recovery/checks are in
`Analysis/FFX/RepositoryCleanup_20261021`.

Earlier delivery records, Dropbox history and superseded release holds remain
in [the historical release record](release_history_before_1.0_20261021.md).
