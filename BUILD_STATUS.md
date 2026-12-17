# Build status for 0.2.3

- Linux x86_64 uses CMake 3.31.6, Ninja 1.13.2 and JUCE 8.0.6. Run `bash Scripts/Build/verify.sh` for the standalone app, VST3, manifest and eight CTest checks. Run `build-cloud/host /tmp/panel.png /tmp/views` for interaction checks and screenshots. The tone regression requires Python and NumPy.
- `Scripts/Build/cloud.sh` prepares user dependencies outside the checkout. The build bundles the artwork and control layout. No background services are required.
- [Universal macOS](https://github.com/thisisrodgersmusic/matriarch/actions/workflows/mac.yml) builds both architectures, runs CTest, verifies the binaries, builds the PKG, checks its contents and validates the AU with auval. Check the workflow run for the specific commit. The upload runs only after these steps pass. Failed tests run again for diagnostic annotations and block publication.
- See [validation](VALIDATION_REPORT.md) for the Linux results. Interactive Logic Pro testing, pluginval on macOS, clean installation, distribution signing, notarization and licensing review remain pending.
