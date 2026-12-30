load("//fw/testing/bazel:firmware.bzl", "cc_fw_test")

cc_fw_test(
    name = "peripheral_test",
    srcs = ["peripheral_test.cc"],
    board = "//fw/boards/blackpill",
    deps = [
        "//fw/app/stm32f4:peripheral_test_lib",
    ],
)

cc_fw_test(
    name = "os_test",
    board = "//fw/boards/blackpill",
    deps = [
        "//fw/os:os_test_lib",
    ],
)

cc_fw_test(
    name = "pass_test",
    board = "//fw/boards/blackpill",
    deps = [
        "//fw/testing:pass_test_lib",
    ],
)

cc_fw_test(
    name = "fail_test",
    board = "//fw/boards/blackpill",
    negative = True,
    deps = [
        "//fw/testing:fail_test_lib",
    ],
)
