load("@rules_python//python:py_test.bzl", "py_test")
load("//fw/boards:boards.bzl", "get_board")
load("//fw/platform/bazel:firmware.bzl", "cc_fw_app")

def cc_fw_test(
        name,
        board,
        srcs = [],
        deps = [],
        negative = False,
        **kwargs):
    """Compiles, flashes, and records responses for a test. The test must use the provided test harness.

    Args:
      name: Name of the firmware image.
      board: The board package to build for, defined in //fw/boards/. The board
        package must provide a `:platform` to compile for, startup code, and
        linker script. It must also be listed in //fw/boards:boards.bzl, which
        names the target the test is flashed to. The test runs on a connected
        device registered as this board, see //fw/tools:devices.
      srcs: C/C++/assembly sources.
      **kwargs: Args passed through to the underyling binary.
      deps: cc_library/binary dependencies for this app.
      negative: If true, a test failure reports as Test Passed.
    """
    board_name = native.package_relative_label(board).name
    board_info = get_board(board_name)

    image = name + "_image"
    cc_fw_app(name = image, board = board, srcs = srcs, deps = deps)

    native.filegroup(
        name = name + "_bin",
        srcs = [":" + image],
        output_group = "bin",
    )

    py_test(
        name = name,
        srcs = ["//fw/testing:run_test.py"],
        main = "//fw/testing:run_test.py",
        data = [":" + name + "_bin"],
        args = [
            "--binary_rlocation",
            "$(rlocationpath  :%s_bin)" % name,
            "--board",
            board_name,
            "--target",
            board_info.target,
            "--flash_address",
            str(board_info.flash_address),
            "--baud",
            str(board_info.console_baud),
            "--negative",
            str(negative),
        ],
        deps = [
            "//fw/tools:color",
            "//fw/tools:connect",
            "@pypi//click",
            "@rules_python//python/runfiles",
        ],
        # Only one test can own the board and serial port at a time.
        tags = ["exclusive", "manual"],
        **kwargs
    )
