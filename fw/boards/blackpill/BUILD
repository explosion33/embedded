load("@rules_cc//cc:cc_library.bzl", "cc_library")
load(":board.bzl", "BOARD")

package(default_visibility = ["//visibility:public"])

# The memory map apps on this board are linked with.
LINKER_SCRIPT = "//fw/platform/stm32f4/f411:stm32f411cc.ld"

platform(
    name = "platform",
    constraint_values = [
        "@platforms//cpu:armv7",
        "@platforms//os:none",
        "//fw/platform/constraints:cortex_m4f",
        "//fw/platform/constraints:stm32f411",
    ],
    flags = [
        "--@freertos_kernel//:config=//fw/boards/blackpill:freertos_config",
        "--//fw/log:backend=//fw/boards/blackpill:log_backend",
        "--//fw/platform/stm32f4/common:board_config=//fw/boards/blackpill:board_config",
    ],
)

# The board library every app on this board links. Carries the part's startup
# code and the board's linker script.
cc_library(
    name = "blackpill",
    srcs = ["board.cc"],
    hdrs = ["board.h"],
    additional_linker_inputs = [LINKER_SCRIPT],
    linkopts = ["-T$(execpath %s)" % LINKER_SCRIPT],
    target_compatible_with = ["//fw/platform/constraints:stm32f411"],
    implementation_deps = [
        "//fw/platform/stm32f4/common:clock",
        "//fw/platform/stm32f4/common:power",
    ],
    deps = [
        "//fw/platform/stm32f4/common:uart",
        "//fw/platform/stm32f4/f411",
        ":board_config",
    ],
)

cc_library(
    name = "board_config",
    defines = [
        "HSE_VALUE=%dU" % BOARD.hse_hz,
        "BOARD_CONSOLE_BAUD=%d" % BOARD.console_baud,
    ],
)

cc_library(
    name = "runtime",
    deps = [
        ":blackpill",
        "//fw/platform/stm32f4/common:freertos",
    ],
    alwayslink = True,
)

# Provides FreeRTOSConfig.h to the FreeRTOS kernel, via the flag set above.
cc_library(
    name = "freertos_config",
    hdrs = ["FreeRTOSConfig.h"],
    # The kernel includes it as "FreeRTOSConfig.h", not by its full path.
    strip_include_prefix = ".",
    target_compatible_with = ["//fw/platform/constraints:stm32f411"],
    deps = ["//fw/platform/stm32f4/f411:freertos_config"],
)

# The //fw/log backend: writes to the console UART and halts the Cortex-M.
cc_library(
    name = "log_backend",
    srcs = ["log_write.cc"],
    target_compatible_with = ["//fw/platform/constraints:stm32f411"],
    deps = [
        ":blackpill",
        "//fw/log:headers",
        "//fw/platform/stm32f4/common:halt",
    ],
)
