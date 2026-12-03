# Additional integration checks

The default CTest suite checks the calculation model, scan/search policies and
helper executable startup. Two additional sources were exercised for 1.2.4:

- FactoryContextFixture.cpp is a Linux VST3 test module. It deliberately
  reports zero classes until the host supplies a factory context. Scan it in
  an isolated worker and assert that Context Shell One and Context Shell Two
  are returned with different IDs. It implements enumeration only and is not
  suitable for audio processing.
- LoadPresentationTests.cpp renders the actual dashboard for 0.5%, 2%, 5%,
  10% and 20% CPU in Bright, Dark and Gold. It checks five distinct text colors
  and panel text contrast, and writes PNGs to the directory given as its sole
  argument. It also renders Computer Tolerance. This test links the release
  dashboard, tolerance and model objects plus JUCE's GUI/audio dependencies.

These integration checks require a native GUI session (or Xvfb on Linux).
The scanner's --message-loop-test output.xml diagnostic verifies main-thread
execution after application startup. Its --self-test mode remains usable
without a display for build/install checks. Test binaries and synthetic plugin
descriptions are excluded from release packages.
