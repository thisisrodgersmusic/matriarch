# Development

Use the existing checkout. Create worktrees only on explicit request. Keep the DSP independent of JUCE. Preserve IDs, output order and saved parameter semantics or provide a migration. Keep dynamic allocation, locks and I/O out of the audio thread. Document evidence and the model before changing a circuit. Update the measurements and development log at each stage. In Codex, prepare the dependencies described in README.md and then run bash Scripts/Build/verify.sh.
