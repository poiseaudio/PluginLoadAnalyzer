# CMake generated Testfile for 
# Source directory: /Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4
# Build directory: /Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/build-macos
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test("ReferenceModelTests" "/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/build-macos/ReferenceModelTests")
set_tests_properties("ReferenceModelTests" PROPERTIES  _BACKTRACE_TRIPLES "/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/CMakeLists.txt;126;add_test;/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/CMakeLists.txt;0;")
add_test("AnalyzerBehaviorTests" "/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/build-macos/AnalyzerBehaviorTests_artefacts/Release/AnalyzerBehaviorTests")
set_tests_properties("AnalyzerBehaviorTests" PROPERTIES  _BACKTRACE_TRIPLES "/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/CMakeLists.txt;133;add_test;/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/CMakeLists.txt;0;")
add_test("ScannerSelfTest" "/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/build-macos/DCCIScanWorker_artefacts/Release/PoiseScanWorker" "--self-test")
set_tests_properties("ScannerSelfTest" PROPERTIES  _BACKTRACE_TRIPLES "/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/CMakeLists.txt;134;add_test;/Users/peizelipersonal/Downloads/Poise-Plugin-Load-Analyzer-1.2.4/CMakeLists.txt;0;")
subdirs("juce")
