load("@rules_cc//cc:cc_library.bzl", "cc_library")

package(default_visibility = ["//fw/app:__subpackages__"])

cc_library(
    name = "peripheral_test_lib",
    srcs = ["peripheral_test.cc"],
    hdrs = ["peripheral_test.h"],
    deps = [
        "//fw/os:mutex",
        "//fw/os:thread",
        "//fw/os:time",
        "//fw/platform/stm32f4/common:adc",
        "//fw/platform/stm32f4/common:freertos",
        "//fw/platform/stm32f4/common:gpio_input",
        "//fw/platform/stm32f4/common:gpio_output",
        "//fw/platform/stm32f4/common:i2c_master",
        "//fw/platform/stm32f4/common:i2c_slave",
        "//fw/platform/stm32f4/common:interrupts",
        "//fw/platform/stm32f4/common:pin_map",
        "//fw/platform/stm32f4/common:pwm",
        "//fw/platform/stm32f4/common:uart",
        "//fw/testing:test",
        "//lib:test_status_helpers",
    ],
    alwayslink = True,
)

cc_library(
    name = "watchdog_test_lib",
    srcs = ["watchdog_test.cc"],
    deps = [
        "//fw/os:time",
        "//fw/platform/stm32f4/common:freertos",
        "//fw/platform/stm32f4/common:watchdog",
        "//fw/platform/stm32f4/common:reset_flags",
        "//fw/testing:test",
        "//fw/os:thread",
        "//lib:test_status_helpers",
    ],
    alwayslink = True,
)

cc_library(
    name = "watchdog_demo_lib",
    srcs = ["watchdog_demo.cc"],
    deps = [
        "//fw/os:time",
        "//fw/platform/stm32f4/common:freertos",
        "//fw/platform/stm32f4/common:watchdog",
        "//fw/platform/stm32f4/common:reset_flags",
        "//fw/log",
    ],
    alwayslink = True,
)
