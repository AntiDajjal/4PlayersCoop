# 4PlayersCoop v1.1.0 | Windows x64

Use a fresh x64 Developer PowerShell for VS 2022 with MSVC v143, MASM, Windows SDK 10.0.22621.0 (including DXC), CMake 3.24+, Git, Python 3.11+ and rustup with Rust 1.98.1 x86_64-pc-windows-msvc. Tested toolset 14.42.34433, compiler 19.42.34435 and CMake 3.29.5. Use a stock toolchain environment without custom compiler wrappers or flags. No game installation is needed.

## Validate a checkout

From the checkout root choose a **new** directory on a local drive. The process temporarily assigns a free drive letter to shorten paths. Keep the work directory outside the checkout or under ignored probe/build/.

~~~powershell
$work = Join-Path $PWD 'probe/build/validation'
python -B scripts/package-release.py --work $work
if ($LASTEXITCODE) { throw 'Validation failed' }
Get-Content "$work/dist/SHA256SUMS.txt"
~~~

Default runs use the working files on top of HEAD and always label both ZIPs validation. For offline builds add --cache PATH pointing to six NAME-upstream.zip archives and set CARGO_HOME to a populated Cargo cache. Otherwise GitHub and crates.io are needed during preparation. scripts/upstream.json records repository, full revision and archive SHA-256 per tree. Changed archive bytes fail closed. Review upstream changes and the aggregate dependency hash in scripts/stage.py together before updating either.

The pipeline checks the three patches in reverse after application, validates SDK ABI 1.8 and locks all prepared dependencies by path and content. Cargo vendors the locked crates and compiles frozen with a fresh home and target. CMake builds the DLL and ASI against the same patched SDK with disconnected FetchContent. Only the new x64 Release outputs can enter packaging. Do not commit EXE, DLL or ASI files. Historical files belong to their original release only. Preserve the exact Cargo sources including platform import libraries, upstream test data and license files. The Windows package excludes build inputs, samples, local profiles and generated caches.

## Rebuild the corresponding source without network access

Extract the entire source ZIP to a new directory. From its root verify its manifest, map an unused drive (example Z) and run the same build and tests. Keep .cargo/config.toml and source/vendor intact.

~~~powershell
Get-Content SHA256SUMS.txt | ForEach-Object {
    if ($_ -notmatch '^([0-9a-f]{64})  (.+)$') { throw 'Invalid manifest' }
    if ((Get-FileHash -LiteralPath $Matches[2] -Algorithm SHA256).Hash -ne $Matches[1]) { throw $_ }
}
subst.exe Z: $PWD.Path
if ($LASTEXITCODE) { throw 'Choose a free drive' }
try {
    python -B Z:/scripts/build.py
    if ($LASTEXITCODE) { throw 'Build failed' }
} finally { subst.exe Z: /d }
$work = $PWD.Path
~~~

Outputs under the work directory are rust/x86_64-pc-windows-msvc/release/larp.exe (packaged as bin/larp-coop.exe), core/Release/shvi_core.dll and plugin/Release/story_probe.asi.

## Re-run existing regressions

From a completed build use the work path above. CTest runs the built executables. Remap the original drive letter for absolute paths in CMake's generated test files (see core/CMakeCache.txt).

~~~powershell
$drive = (Select-String -Path "$work/core/CMakeCache.txt" -Pattern '^CMAKE_HOME_DIRECTORY:INTERNAL=([A-Za-z]:)/').Matches[0].Groups[1].Value
subst.exe $drive $work
if ($LASTEXITCODE) { throw 'Original drive unavailable' }
try {
    ctest --test-dir "$drive/plugin" -C Release -R '^coop_regression$' --no-tests=error --output-on-failure
    if ($LASTEXITCODE) { throw 'Co-op or input bridge failed' }
    ctest --test-dir "$drive/core" -C Release -R '^(shvi_tests|trainer_logic|overlay_warp_.*)$' --no-tests=error --output-on-failure
    if ($LASTEXITCODE) { throw 'Core, trainer or WARP failed' }
} finally { subst.exe $drive /d }
~~~

The co-op executable includes bridge_regression.cpp. Each build checks all 13 CTest cases including ten WARP cases. See core/results.xml and plugin/results.xml in the work directory.

## After documentation integration

Review the final documentation and update the explicit file list in scripts/bundles.py for any new required documents. In a fresh clean checkout of the reviewed final commit, confirm its full SHA and run once with a new directory.

~~~powershell
$commit = git rev-parse HEAD
python -B scripts/package-release.py --work probe/build/final --final-commit $commit
if ($LASTEXITCODE) { throw 'Packaging failed' }
~~~

Final mode requires the exact clean descendant of the freeze base and reads files from Git objects. Check both *.inventory.txt files under dist/ before distributing. Each ZIP contains SHA256SUMS.txt for all other entries and the same PROVENANCE.json. BUILD-INPUTS.sha256 in the source ZIP lists the staged sources hashed before and after compilation. Its sorted path-to-digest dictionary encoded by Python json.dumps with sort_keys=True is hashed as buildInputsSHA256. The provenance includes all three output hashes. The outer SHA256SUMS.txt covers the pair, inventories and provenance. Hashes establish correspondence for this controlled build. They are unsigned and bit-for-bit reproducibility has not been established.

For network distribution under GPLv3 section 6(d), provide the exact Corresponding-Source ZIP at the same location and at no extra charge for as long as the binaries are offered. Link it prominently beside the Windows download and provide the outer manifest, inventories and provenance. Automatic repository archives omit prepared dependencies. Keep [license and attribution notices](THIRD_PARTY_NOTICES.md) intact. Packaging performs no publication.
