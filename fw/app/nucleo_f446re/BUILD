load("//fw/platform/bazel:firmware.bzl", "cc_fw_app")
load("//fw/testing/bazel:firmware.bzl", "cc_fw_test")

cc_fw_app(
    name = "rtos_demo",
    srcs = ["rtos_demo.cc"],
    board = "//fw/boards/nucleo_f446re",
    deps = [
        "//fw/log",
        "//fw/os:thread",
        "//fw/os:time",
        "//fw/platform/stm32f4/common:gpio_output",
    ],
)

cc_fw_app(
    name = "watchdog_demo",
    board = "//fw/boards/nucleo_f446re",
    deps = [
        "//fw/app/stm32f4:watchdog_demo_lib",
    ],
)

cc_fw_test(
    name = "peripheral_test",
    srcs = ["peripheral_test.cc"],
    board = "//fw/boards/nucleo_f446re",
    deps = [
        "//fw/app/stm32f4:peripheral_test_lib",
        "//fw/os:time",
        "//fw/platform/stm32f4/common:adc",
        "//fw/platform/stm32f4/common:dac",
        "//fw/platform/stm32f4/common:pin_map",
        "//fw/testing:test",
        "//lib:test_status_helpers",
    ],
)

cc_fw_test(
    name = "os_test",
    board = "//fw/boards/nucleo_f446re",
    deps = [
        "//fw/os:os_test_lib",
    ],
)

cc_fw_test(
    name = "watchdog_test",
    board = "//fw/boards/nucleo_f446re",
    deps = [
        "//fw/app/stm32f4:watchdog_test_lib",
    ],
)

cc_fw_test(
    name = "pass_test",
    board = "//fw/boards/nucleo_f446re",
    deps = [
        "//fw/testing:pass_test_lib",
    ],
)

cc_fw_test(
    name = "fail_test",
    board = "//fw/boards/nucleo_f446re",
    negative = True,
    deps = [
        "//fw/testing:fail_test_lib",
    ],
)
