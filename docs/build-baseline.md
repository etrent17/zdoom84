# CE build baseline

The current CEdev v15.0 build embeds a build timestamp in the `.8xp` file. Builds made at different times are therefore not byte-for-byte reproducible, and their SHA-256 hashes vary.

Two clean builds of PR #23 commit `9ed91e23d432e91dd95077e78ba839320361ea75` both produced a `bin/ZDOOM84.8xp` file of 42,029 bytes; their hashes differed because of timestamp bytes. This size is the observed baseline for that commit and toolchain, not a guarantee for later code changes.

Until the timestamp is removed or made deterministic, compare independent rebuilds using their output size and functional host test results. CI also records each build's SHA-256 as an identifier for that particular artifact, not as a reproducibility assertion.
