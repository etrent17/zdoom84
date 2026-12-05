# CE build baseline

CEdev v15.0 normally fills the `.8xp` comment with the current time via
`cedev-config --comment`. The project sets a fixed `COMMENT` in its makefile
instead, so the default build does not embed that timestamp.

CI builds twice from clean outputs and compares the resulting files byte for
byte. It records the final file's size and SHA-256 alongside the artifact. Use
the same pinned toolchain and build settings when comparing independent builds;
different toolchains, settings, or source revisions can change the output. Host
tests and the memory check remain separate functional validation.

Before this change, two clean builds of commit
`9ed91e23d432e91dd95077e78ba839320361ea75` were both 42,029 bytes but had
different hashes because their headers contained different build timestamps.
