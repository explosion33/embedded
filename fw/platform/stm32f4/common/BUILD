load("@rules_cc//cc:cc_library.bzl", "cc_library")

package(default_visibility = ["//fw/platform/stm32f4:__subpackages__"])

# ST's drivers are third-party code we do not intend to fix warnings in.
VENDOR_COPTS = [
    "-Wno-unused-parameter",
    "-Wno-sign-compare",
]

# These libraries only make sense for a bare-metal target. Constraining them
# means `bazel build //...` on a host platform skips them instead of failing to
# find an ARM toolchain.
TARGET_COMPATIBLE_WITH = ["@platforms//os:none"]

# Board level settings the vendor code is compiled with. Boards point this at
# a library carrying their defines through `platform(flags = ...)`.
label_flag(
    name = "board_config",
    build_setting_default = ":no_board_config",
    visibility = ["//visibility:public"],
)

cc_library(
    name = "no_board_config",
    target_compatible_with = ["@platforms//:incompatible"],
)

cc_library(
    name = "cmsis",
    srcs = ["@cmsis_device_f4//:system_src"],
    copts = VENDOR_COPTS,
    defines = select(
        {
            "//fw/platform/constraints:is_stm32f446": ["STM32F446xx"],
            "//fw/platform/constraints:is_stm32f411": ["STM32F411xE"],
        },
        no_match_error = "//fw/platform/stm32f4 requires an STM32F4 target platform",
    ),
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    deps = [
        ":board_config",
        "@cmsis_device_f4//:headers",
    ],
)

cc_library(
    name = "ll",
    srcs = [
        "@stm32f4xx_hal_driver//:ll_gpio_src",
        "@stm32f4xx_hal_driver//:ll_i2c_src",
        "@stm32f4xx_hal_driver//:ll_rcc_src",
        "@stm32f4xx_hal_driver//:ll_usart_src",
    ],
    copts = VENDOR_COPTS,
    defines = ["USE_FULL_LL_DRIVER"],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    deps = [
        ":cmsis",
        "@stm32f4xx_hal_driver//:ll_headers",
    ],
)

cc_library(
    name = "clock",
    srcs = ["clock.cc"],
    hdrs = ["clock.h"],
    implementation_deps = [
        ":ll",
        "//fw/log:check",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
)

cc_library(
    name = "crt_stubs",
    srcs = ["crt_stubs.cc"],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    alwayslink = True,
)

cc_library(
    name = "uart",
    srcs = ["uart.cc"],
    hdrs = ["uart.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
        "//fw/os:time",
        "//lib:status",
        "//lib:statusor",
        "//lib:status_helpers",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/log:check",
        "//fw/platform/common:pin_lock",
        "//fw/platform/common:uart_interface",
    ],
)

cc_library(
    name = "i2c_master",
    srcs = ["i2c_master.cc"],
    hdrs = ["i2c_master.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
        "//fw/log:check",
        "//fw/os:critical",
        "//fw/os:time",
        "//lib:status_helpers",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/platform/common:i2c_master_interface",
        "//fw/platform/common:pin_lock",
    ],
)

cc_library(
    name = "i2c_slave",
    srcs = ["i2c_slave.cc"],
    hdrs = ["i2c_slave.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
        "//fw/log:check",
        "//fw/os:time",
        "//lib:status",
        "//lib:status_helpers",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/platform/common:i2c_slave_interface",
        "//fw/platform/common:pin_lock",
        "//lib:statusor",
    ],
)

cc_library(
    name = "halt",
    srcs = ["halt.cc"],
    implementation_deps = [":ll"],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        "//fw/log:headers",
    ],
)

cc_library(
    name = "ll_helpers",
    hdrs = ["ll_helpers.h"],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    deps = [
        "//fw/log:check",
        "//lib:bit_utilities",
    ],
)

alias(
    name = "pin_map",
    actual = select(
        {
            "//fw/platform/constraints:is_stm32f446": "//fw/platform/stm32f4/f446:stm32f446re_pin_map",
            "//fw/platform/constraints:is_stm32f411": "//fw/platform/stm32f4/f411:stm32f411cc_pin_map",
        },
        no_match_error = "//fw/platform/stm32f4 has no pin map for this target platform",
    ),
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
)

cc_library(
    name = "gpio_output",
    srcs = ["gpio_output.cc"],
    hdrs = ["gpio_output.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/log:check",
        "//fw/platform/common:gpio_output_interface",
        "//fw/platform/common:pin_lock",
    ],
)

cc_library(
    name = "gpio_input",
    srcs = ["gpio_input.cc"],
    hdrs = ["gpio_input.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/platform/common:gpio_input_interface",
        "//fw/platform/common:pin_lock",
    ],
)

cc_library(
    name = "pwm",
    srcs = ["pwm.cc"],
    hdrs = ["pwm.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
        "//fw/log:check",
        "//lib:bit_utilities",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/platform/common:pwm_interface",
        "//fw/platform/common:pin_lock",
    ],
)

cc_library(
    name = "adc",
    srcs = ["adc.cc"],
    hdrs = ["adc.h"],
    implementation_deps = [
        ":ll",
        ":ll_helpers",
        "//fw/log:check",
        "//fw/os:time",
        "//lib:status_helpers",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/os:mutex",
        "//fw/platform/common:adc_interface",
        "//fw/platform/common:pin_lock",
        "//lib:status",
        "//lib:statusor",
    ],
)

cc_library(
    name = "dac",
    srcs = ["dac.cc"],
    hdrs = ["dac.h"],
    implementation_deps = [
        ":adc",
        ":ll",
        ":ll_helpers",
        "//fw/log:check",
        "//lib:status_helpers",
    ],
    # Some boards have no DAC. So we restrictively link this target.
    # TODO: This should probably be restricted at the LL access in the .cc
    target_compatible_with = TARGET_COMPATIBLE_WITH + ["//fw/platform/constraints:stm32f446"],
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/os:mutex",
        "//fw/platform/common:dac_interface",
        "//fw/platform/common:pin_lock",
        "//lib:status",
        "//lib:statusor",
    ],
)

cc_library(
    name = "watchdog",
    srcs = ["watchdog.cc"],
    hdrs = ["watchdog.h"],
    implementation_deps = [
        ":ll",
        "//fw/log:check",
        "//fw/os:time",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        "//fw/platform/common:watchdog_interface",
    ],
)

cc_library(
    name = "reset_flags",
    srcs = ["reset_flags.cc"],
    hdrs = ["reset_flags.h"],
    implementation_deps = [
        ":ll",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
)

cc_library(
    name = "freertos_config_stm32f4",
    hdrs = ["freertos/stm32f4_freertos_config.h"],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    deps = [":cmsis"],
)

cc_library(
    name = "freertos",
    srcs = [
        "freertos/freertos_heap.cc",
        "freertos/freertos_hooks.cc",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    implementation_deps = [":cmsis"],
    deps = [
        "//fw/log",
        "@freertos_kernel//:freertos",
    ],
    alwayslink = True,
)

cc_library(
    name = "power",
    srcs = ["power.cc"],
    hdrs = ["power.h"],
    implementation_deps = [":ll"],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
)

cc_library(
    name = "interrupts",
    srcs = ["interrupts.cc"],
    hdrs = ["interrupts.h"],
    implementation_deps = [
        ":ll",
        "//fw/log",
        "//fw/log:check",
        "//fw/os:constants",
        "//fw/os:critical",
    ],
    target_compatible_with = TARGET_COMPATIBLE_WITH,
    visibility = ["//visibility:public"],
    deps = [
        ":pin_map",
        "//fw/os:mutex",
    ],
)
