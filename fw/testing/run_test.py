import pathlib
import sys
import typing

import click
from python.runfiles import runfiles  # pyright: ignore[reportMissingImports]

from fw.tools import color, connect

# Must match values defined in fw/testing/test.cc
TEST_PREFIX = "[FW_TEST]"
TEST_MSG = "<MSG>"
TEST_PASS = "<PASS>"
TEST_FAIL = "<FAIL>"
TEST_START = "<START>"
TEST_END = "<END>"


def _get_text(text: str, prefix: str, suffix: str | None = None) -> str | None:
    """Gets the text inbetween the provided prefix / suffix."""

    start = text.find(prefix)
    if start == -1:
        return None

    start_idx = start + len(prefix)

    if suffix is None:
        return text[start_idx:]

    end = text.find(suffix, start)
    if end == -1:
        return None

    return text[start_idx:end]


def error(msg: str) -> typing.NoReturn:
    """
    Performs an exit for non-python related errors. A standard exception
    includes a large stack trace which clutters the terminal.
    """
    with color.terminal_color(color.TerminalColor.GREY):
        print(msg)
    sys.exit(1)


@click.command
@click.option(
    "--binary_rlocation",
    required=True,
    type=str,
)
@click.option(
    "--board",
    required=True,
    type=str,
    help="The name of the board this test was built for. Selects the device to flash.",
)
@click.option(
    "--target",
    required=True,
    type=str,
    help="The target to flash the board's device as.",
)
@click.option(
    "--flash_address",
    required=True,
    type=int,
    help="The address to flash the binary to.",
)
@click.option("--baud", required=True, type=int, help="The baud rate of the board's console.")
@click.option(
    "--negative", required=False, type=bool, default=False, help="Passes the test on test failure."
)
def main(
    binary_rlocation: str, board: str, target: str, flash_address: int, baud: int, negative: bool
):
    binary_path = runfiles.Create().Rlocation(binary_rlocation)
    if binary_path is None:
        raise click.ClickException(f"Could not find '{binary_rlocation}' in runfiles.")

    try:
        with color.terminal_color(color.TerminalColor.GREY):
            ser = connect.flash_and_connect(
                pathlib.Path(binary_path), board, target, flash_address, baud
            )
    except ValueError as e:
        error(str(e))

    with ser:
        test_names = []
        test_statuses = []
        while True:
            line = ser.readline().decode("utf-8").strip()
            if msg := _get_text(line, TEST_PREFIX):
                if TEST_PASS in msg:
                    test_statuses.append(True)
                    if len(test_statuses) != len(test_names):
                        error("Received status before a test was started.")
                    print("[ ", end="")
                    with color.terminal_color(color.TerminalColor.GREEN):
                        print("PASS", end="")
                    print(" ]")
                elif TEST_FAIL in msg:
                    test_statuses.append(False)
                    if len(test_statuses) != len(test_names):
                        error("Received status before a test was started.")
                    print("[ ", end="")
                    with color.terminal_color(color.TerminalColor.RED):
                        print("FAIL", end="")
                    print(" ]")
                elif msg_text := _get_text(msg, TEST_MSG):
                    print(f"\t{msg_text}")
                elif test_name := _get_text(msg, TEST_START):
                    if len(test_names) != len(test_statuses):
                        error(
                            f"Cannot start new test, current test {test_names[-1]} has not finished"
                        )
                    test_names.append(test_name)
                    print(f"[ {test_name} ]")
                elif TEST_END in msg:
                    break
                else:
                    error(f"Got malformed message: {msg}")
            elif line:
                with color.terminal_color(color.TerminalColor.GREY):
                    print(line)

        if len(test_statuses) == 0:
            error("Received no test results, but got test end.")

        longest_len = 0
        for name in test_names:
            if len(name) > longest_len:
                longest_len = len(name)

        print()
        print("=" * longest_len * 5)
        for name, status in zip(test_names, test_statuses, strict=True):
            print(f"[ {name} ]".ljust(longest_len + 5), end="")
            with color.terminal_color(
                color.TerminalColor.GREEN if status else color.TerminalColor.RED
            ):
                print("PASS" if status else "FAIL")

        count = 0
        for status in test_statuses:
            if status:
                count += 1
        print(f"{count} / {len(test_statuses)} passed")

        all_passed = count == len(test_statuses)
        all_failed = count == 0

        if not negative:
            if all_passed:
                sys.exit(0)
            sys.exit(1)
        if all_failed:
            sys.exit(0)
        sys.exit(1)


if __name__ == "__main__":
    main()
