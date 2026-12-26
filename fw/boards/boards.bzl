"""Index of every board in //fw/boards, keyed by board name."""

load("//fw/boards/blackpill:board.bzl", _BLACKPILL = "BOARD")
load("//fw/boards/nucleo_f446re:board.bzl", _NUCLEO_F446RE = "BOARD")

# Starlark cannot load a file chosen at evaluation time, so each board's board.bzl
# must be listed here to be found by name.
_BOARDS = {
    "blackpill": _BLACKPILL,
    "nucleo_f446re": _NUCLEO_F446RE,
}

# The name of every known board.
BOARD_NAMES = sorted(_BOARDS)

def get_board(name):
    """Gets the facts about a board, as defined in its board.bzl.

    Args:
      name: The name of the board's package, i.e. "nucleo_f446re" for
        //fw/boards/nucleo_f446re.

    Returns:
      The `BOARD` struct from the board's board.bzl.
    """
    if name not in _BOARDS:
        fail("Unknown board '%s'. Add its board.bzl to //fw/boards:boards.bzl. Known boards: %s" %
             (name, ", ".join(BOARD_NAMES)))
    return _BOARDS[name]
