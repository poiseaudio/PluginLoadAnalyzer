# Validation — 1.2.4

## Completed

- Release builds completed on Linux x86_64 (GCC 14) and for Windows x64
  (Clang 19 with the Microsoft runtime and Windows SDK).
- All three CTest suites passed: ReferenceModelTests, AnalyzerBehaviorTests,
  and ScannerSelfTest. Added checks cover exact load-band boundaries and
  whole-machine pressure bands. Existing measurement formulas remain unchanged.
- A scanner process test verified that discovery executes on the JUCE message
  thread after application initialization, with a running application lifecycle.
- The actual scanner loaded a synthetic VST3 shell whose factory reports zero
  classes until IPluginFactory3::setHostContext is called. Both contained effects
  were enumerated with distinct IDs. This exercises the build-time JUCE header overlay.
- Rendered five known load states in Bright, Dark and Gold using the actual
  dashboard component. All five text colors were distinct, with at least 4.5:1
  contrast on panel backgrounds. Computer Tolerance was rendered in each theme.
  The preview figures clearly identify their readings as simulated test data.
- Launched the updated application on a virtual display. Idle readings stay
  neutral; Pink Noise, 512 samples, search controls and the new legend are visible.
- Rebuilt the matching app/helper pair; helper-only changes now trigger re-bundling.
- macOS build/install/uninstall scripts passed Bash syntax checks. All-user
  paths and Windows elevation/shortcut/uninstall registration were reviewed.
- Packaging verifies the original JUCE archive against all 4,839 dependency
  files, complete source/installer inclusion, native icons, executable launchers,
  ZIP integrity and the download's 25 MB ceiling.

The scanner retains the 1.2.3 recovery behavior: Rescan retries skipped files,
isolated plugin failures do not stop the scan after three failures, empty
rescans preserve old descriptions, and Stop Scan cancels the current worker.
Search keeps ordinary Space-key text entry; the CPU percentage remains below
the needle sweep.

## Runtime limits

No native macOS machine or licensed Waves installation is available here.
The changes have not been verified against the user's Waves 17.4 shell or AU
editors. The supplied macOS kit builds locally, then installs to /Applications.
Click Rescan after updating to retry previously blacklisted shells.

The Windows executables compiled and linked successfully; native Windows
execution, UAC installation and uninstall were not run in this Linux environment.
macOS installation, signing and uninstall also require native verification.

The synthetic VST3 fixture and simulated readings verify host behavior only.
They are not third-party compatibility results or performance benchmarks.
No test registry, fixture binaries, licensed plugins or user caches are included
in the release package. The original JUCE tree/archive remains unchanged;
the generated compatibility header overlay is documented in the source/notices.
