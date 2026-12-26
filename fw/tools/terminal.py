"""A read-only serial terminal. Prints everything a device sends until interrupted."""

import codecs
import sys

import click
import serial

from fw.tools import devices


def run(console: serial.Serial) -> None:
    """Prints everything received on `console` until the user interrupts with Ctrl-C."""
    # Decodes incrementally so that a character split across two reads is not mangled.
    # Bytes which are not valid text, such as noise during a reset, are replaced.
    decoder = codecs.getincrementaldecoder("utf-8")(errors="replace")
    try:
        while True:
            # Blocks for up to the console's timeout for the first byte, then takes
            # whatever else has arrived. Text is passed through as received.
            data = console.read(console.in_waiting or 1)
            if data:
                sys.stdout.write(decoder.decode(data))
                sys.stdout.flush()
    except KeyboardInterrupt:
        print()
    except serial.SerialException as e:
        raise click.ClickException(f"Lost connection to {console.port}: {e}") from e


@click.command()
@click.option(
    "--board",
    type=str,
    help="Opens the console of a connected device registered as this board.",
)
@click.option("--tty", type=str, help="Opens this TTY instead of looking up a board.")
@click.option("--baud", type=int, default=115200, show_default=True)
def main(board: str | None, tty: str | None, baud: int):
    if (board is None) == (tty is None):
        raise click.UsageError("Provide exactly one of --board or --tty.")

    if tty is None:
        assert board is not None
        try:
            _, tty = devices.find_device(board)
        except ValueError as e:
            raise click.ClickException(str(e)) from e

    with serial.Serial(tty, baud, timeout=1, exclusive=True) as console:
        print(f"Connected to {tty} at {baud} baud. Press Ctrl-C to exit.")
        run(console)


if __name__ == "__main__":
    main()
