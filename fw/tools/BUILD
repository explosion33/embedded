load("@rules_python//python:py_binary.bzl", "py_binary")
load("@rules_python//python:py_library.bzl", "py_library")
load("@rules_python//python:py_test.bzl", "py_test")
load("//fw/boards:boards.bzl", "BOARD_NAMES")

py_binary(
    name = "flash",
    srcs = ["flash.py"],
    main = "flash.py",
    data = ["@stm32f4xx_dfp//file"],
    visibility = ["//visibility:public"],
    deps = [
        "@pypi//click",
        "@pypi//pyocd",
        "@rules_python//python/runfiles",
    ],
)

py_binary(
    name = "devices",
    srcs = ["devices.py"],
    # The boards a device can be registered as.
    args = ["--board=%s" % board for board in BOARD_NAMES],
    main = "devices.py",
    visibility = ["//visibility:public"],
    deps = [
        ":device_registry",
        "@pypi//click",
        "@pypi//simple_term_menu",
        "@pypi//pyusb",
        "@rules_python//python/runfiles",
    ],
)

py_library(
    name = "device_registry",
    srcs = ["device_registry.py"],
)

py_test(
    name = "device_registry_test",
    srcs = ["device_registry_test.py"],
    main = "device_registry_test.py",
    deps = [":device_registry"],
)
