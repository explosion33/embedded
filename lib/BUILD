load("@rules_cc//cc:cc_library.bzl", "cc_library")
load("@rules_cc//cc:cc_test.bzl", "cc_test")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "status",
    hdrs = ["status.h"],
)

cc_library(
    name = "statusor",
    hdrs = ["statusor.h"],
    deps = [
        ":status",
    ],
)

cc_library(
    name = "status_helpers",
    hdrs = ["status_helpers.h"],
    deps = [
        ":status",
        ":statusor",
    ],
)

cc_library(
    name = "test_status_helpers",
    hdrs = ["test_status_helpers.h"],
    deps = [
        ":status",
        ":statusor",
    ],
)

cc_test(
    name = "status_test",
    srcs = ["status_test.cc"],
    deps = [
        ":status",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "statusor_test",
    srcs = ["statusor_test.cc"],
    deps = [
        ":status",
        ":statusor",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "status_helpers_test",
    srcs = ["status_helpers_test.cc"],
    deps = [
        ":status",
        ":status_helpers",
        ":statusor",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "test_status_helpers_test",
    srcs = ["test_status_helpers_test.cc"],
    deps = [
        ":status",
        ":statusor",
        ":test_status_helpers",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "bit_utilities",
    hdrs = ["bit_utilities.h"],
)

cc_test(
    name = "bit_utilities_test",
    srcs = ["bit_utilities_test.cc"],
    deps = [
        ":bit_utilities",
        "@googletest//:gtest_main",
    ],
)
