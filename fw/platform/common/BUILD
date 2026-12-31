load("@rules_cc//cc:cc_library.bzl", "cc_library")
load("@rules_cc//cc:cc_test.bzl", "cc_test")

package(default_visibility = ["//fw:__subpackages__"])

cc_library(
    name = "gpio_output_interface",
    hdrs = ["gpio_output_interface.h"],
)

cc_library(
    name = "gpio_input_interface",
    hdrs = ["gpio_input_interface.h"],
)

cc_library(
    name = "i2c_master_interface",
    hdrs = ["i2c_master_interface.h"],
    deps = ["//lib:status"],
)

cc_library(
    name = "i2c_slave_interface",
    hdrs = ["i2c_slave_interface.h"],
    deps = [
        "//lib:status",
        "//lib:statusor",
    ],
)

cc_library(
    name = "adc_interface",
    hdrs = ["adc_interface.h"],
    deps = [
        "//lib:status",
        "//lib:statusor",
    ],
)

cc_library(
    name = "dac_interface",
    hdrs = ["dac_interface.h"],
    deps = [
        "//lib:status",
        "//lib:statusor",
    ],
)

cc_library(
    name = "pwm_interface",
    hdrs = ["pwm_interface.h"],
    deps = [],
)

cc_library(
    name = "uart_interface",
    hdrs = ["uart_interface.h"],
    deps = [
        "//lib:status",
    ],
)

cc_library(
    name = "pin_lock",
    hdrs = ["pin_lock.h"],
    deps = [
        "//fw/log:check",
        "//lib:bit_utilities",
        "@magic_enum",
    ],
)

cc_test(
    name = "pin_lock_test",
    srcs = ["pin_lock_test.cc"],
    deps = [
        ":pin_lock",
        "//fw/log",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "watchdog_interface",
    hdrs = ["watchdog_interface.h"],
)
