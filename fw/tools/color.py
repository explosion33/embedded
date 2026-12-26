"""Colored terminal output."""

import contextlib
import enum
import sys


class TerminalColor(enum.Enum):
    RED = 0
    GREEN = 1
    GREY = 2


@contextlib.contextmanager
def terminal_color(color: TerminalColor):
    """Applies ANSI color codes to the text printed within the context."""

    def _get_code(color: TerminalColor) -> str:
        if color == TerminalColor.RED:
            return "31"
        elif color == TerminalColor.GREEN:
            return "32"
        elif color == TerminalColor.GREY:
            return "38;2;120;120;120"
        raise ValueError("Unreachable")

    sys.stdout.write(f"\033[{_get_code(color)}m")
    sys.stdout.flush()
    try:
        yield
    finally:
        sys.stdout.write("\033[0m")
        sys.stdout.flush()
