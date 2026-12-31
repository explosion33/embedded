A monorepo for embedded development. This project is designed to be the end-all-be-all for embedded device development. Similar to a project like ZephyrOS or MbedOS, this repo defines
a way to setup common embedded enviroments and peripherals.

## How this project differs
**Common code interfacing and abstractions:**

Common code is shared, and abstracted for reuse across all levels of the embedded stack. Apps and external device drivers use interfaced peripherals so each app can be shared across boards (e.g. an I2C driver for a sensor can be shared for any board that implements I2cInterface). Target families share code with generator support for differing configurations (e.g. STM32F4 has one GPIO driver, with a pins generator and a runtime check such that only target available pins are supported)

**Test First Development Practices:**

All code is designed with testing in mind. Similar to the above, interfaced peripherals and a host version of the os allows for drivers to be tested on the host.

This repo also includes a GTEST style testing harness that runs natively on a board, meant to be used in CI.

**Moden Code Style:**

This repo follows the Google Style Guidelines to produce modern C++ APIs. Traditionally embedded development can lean more toward C style programming which can become verbose and cumbersome.

**Monorepo Design:**

The monorepo design makes every driver, utility, and tool publically available and easy to access. Unlike other projects, this makes it easier to modify, fork, or add any needed feature.

**Hermetic Builds:**
The use of bazel and a push to fully hermetic tooling allows this repo to be easily portable to any linux enabled device. Allowing everything from use on a dedicated development server to WSL.

# Repo Structure
```
embedded/
├── fw/
│   ├── app/         # Final board applications, and tests.
│   ├── base/        # Base stubs. 
│   ├── boards/      # Board definitions and constants.
│   ├── log/         # Log / Check implementation.
│   ├── os/          # FreeRTOS wrappers
│   ├── platform/    # CPU specific code (peripheral drivers, setup)
│   │   ├── common/  # target agnostic peripheral interfaces.
│   │   └── # target specific common interface implementations.
│   ├── testing/     # GTEST style test harness.
│   └── tools/       # Firmware related tools (terminals and flashing).
├── generators/     # Code Generators.
├── lib/            # Shared code that is not firmware dependant.
├── tools/          # Repo Tools (lint).
└── # TLD repo files (bazel, git, clang, locks)

```

# Development
## C++ Linting
C/C++ completion, navigation, and linting comes from `clangd`, which reads the `compile_commands.json` at the repo root. This can be generated with
```
bazel run //:generate_compile_commands -- //path/to/targets/...
bazel run //:generate_compile_commands -- //... --clean
```

In VS Code, install the
[clangd extension](https://marketplace.visualstudio.com/items?itemName=llvm-vs-code-extensions.vscode-clangd).

## Python dependencies
Run To update the uv lock after updating python dependencies.
```
bazel run //:uv.update
```
TODO: Move this into a generic generate script, this script should run in CI and check for differences before passing.

In order to have install deps linted in VSCODE. A non-hermetic uv version is required. Calling:
```
uv sync --locked
```
creates the local venv without overiting bazels managed .lock

## Firmware

cc_libraries can be cross compiled into firmware binaries (.elf and .bin). Each
`cc_fw_app` names the `board` it is built for and cross compiles itself to that
board's platform.

Code is split into three layers:
- `fw/platform/<family>/common`: Peripheral drivers and RTOS port glue shared by a chip family.
- `fw/platform/<family>/<part>`: Startup code, default linker script, and FreeRTOS defaults for one part.
- `fw/boards/<board>`: The Bazel `platform`, pin assignments, FreeRTOS config, log backend, and linker script for one physical board.

Firmware tests (`cc_fw_test`) run on a connected device registered as the test's board. Devices are registered per host by USB serial number with the following tool:
```
bazel run //fw/tools:devices
```

Compiled firmware can be flashed to a connected board via a debug probe (i.e. STLINK / NUCLEO) using the following tool:
```
bazel run //fw/tools:flash -- /absolute/path/to/app.bin --target=<target> --flash_address=<address>
```

This will auto discover and select the first compatible device found that supports `<target>`. The target is a family prefix search, i.e. given the following device the following targets will match on it:
```
Physical Target   : "STM32F446RETX"
Matching <target>s: "STM", "STM32", "STM32F4", "STM32F446", ..., etc.
```