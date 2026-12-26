"""Flashes a firmware app to its board and prints the app's console output."""

import pathlib

import click
from python.runfiles import runfiles  # pyright: ignore[reportMissingImports]

from fw.tools import color, connect, terminal


@click.command()
@click.option(
    "--binary_rlocation",
    required=True,
    type=str,
)
@click.option(
    "--board",
    required=True,
    type=str,
    help="The name of the board this app was built for. Selects the device to flash.",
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
def main(binary_rlocation: str, board: str, target: str, flash_address: int, baud: int):
    binary_path = runfiles.Create().Rlocation(binary_rlocation)
    if binary_path is None:
        raise click.ClickException(f"Could not find '{binary_rlocation}' in runfiles.")

    try:
        with color.terminal_color(color.TerminalColor.GREY):
            console = connect.flash_and_connect(
                pathlib.Path(binary_path), board, target, flash_address, baud
            )
    except ValueError as e:
        raise click.ClickException(str(e)) from e

    with console:
        print("Printing console output. Press Ctrl-C to exit.")
        terminal.run(console)


if __name__ == "__main__":
    main()
