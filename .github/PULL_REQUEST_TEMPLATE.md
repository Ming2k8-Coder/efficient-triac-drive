## Summary

<!-- Briefly describe what this PR changes and why. -->

## Type of Change

- [ ] Core Algorithm (`core/`)
- [ ] STM32F072 Reference BSP (`target_stm32f072/`)
- [ ] Simulation / GUI Tooling (`tests/`, `tools/`)
- [ ] Documentation / Math Proofs (`docs/`, `README.md`)
- [ ] CI / Build System (`CMakeLists.txt`, `.github/`)

## Verification

- [ ] `cmake -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build --output-on-failure` passes
- [ ] `python3 tests/run_simulation.py` passes
- [ ] Zero compiler warnings under `-std=c99 -Wall -Wextra -Wpedantic -Werror`
