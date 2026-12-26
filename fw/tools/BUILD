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

py_library(
    name = "color",
    srcs = ["color.py"],
    visibility = ["//visibility:public"],
)

py_library(
    name = "connect",
    srcs = ["connect.py"],
    visibility = ["//visibility:public"],
    deps = [
        ":devices",
        ":flash",
        "@pypi//pyserial",
    ],
)

py_binary(
    name = "terminal",
    srcs = ["terminal.py"],
    main = "terminal.py",
    visibility = ["//visibility:public"],
    deps = [
        ":devices",
        "@pypi//click",
        "@pypi//pyserial",
    ],
)

py_binary(
    name = "run_app",
    srcs = ["run_app.py"],
    main = "run_app.py",
    visibility = ["//visibility:public"],
    deps = [
        ":color",
        ":connect",
        ":terminal",
        "@pypi//click",
        "@rules_python//python/runfiles",
    ],
)
