import dataclasses
import os
import pathlib
from collections.abc import Callable

import click
from pyocd.core import helpers, session
from pyocd.flash.file_programmer import FileProgrammer
from pyocd.probe import debug_probe
from python.runfiles import runfiles  # pyright: ignore[reportMissingImports]

WORKING_DIRECTORY = pathlib.Path(os.environ.get("BUILD_WORKING_DIRECTORY", os.getcwd()))


def get_default_base(target: str) -> int | None:
    """
    Returns the default starting address for common families. Or None if one
    isn't recorded. i.e.:
    get_default_base("STM32F446RE") -> 0x08000000
    get_default_base("STM32F401CE") -> 0x08000000
    """
    known_bases = {"STM32F4": 0x08000000}

    for prefix, base in known_bases.items():
        if target.upper().startswith(prefix):
            return base
    return None


@dataclasses.dataclass
class ProbeInfo:
    uid: str
    description: str
    name: str
    target: str
    probe: debug_probe.DebugProbe


def get_probe_infos() -> list[ProbeInfo]:
    """Gets a list of  `ProbeInfo` objects connected to this host."""
    out = []
    for probe in helpers.ConnectHelper.get_all_connected_probes():
        info = ProbeInfo(
            uid=probe.unique_id,
            description=probe.description,
            name="",
            target="",
            probe=probe,
        )
        if probe.associated_board_info:
            info.name = probe.associated_board_info.name
            if probe.associated_board_info.target:
                info.target = probe.associated_board_info.target
        out.append(info)
    return out


def get_probe(uid: str) -> debug_probe.DebugProbe:
    """Gets a probe reference for the probe with the provided uid"""
    for probe in helpers.ConnectHelper.get_all_connected_probes():
        if probe.unique_id == uid:
            return probe
    raise ValueError(f"Debug Probe with UID: {uid} does not exist.")


@dataclasses.dataclass
class FlashConfig:
    probe: debug_probe.DebugProbe
    binary: pathlib.Path
    flash_address: int
    target: str
    reset: bool = True
    verbose: bool = False
    # Called after programming while the target is still halted, immediately
    # before the final reset (if any).
    before_reset: Callable[[], None] | None = None

    def __str__(self):
        return (
            "FlashConfig {"
            f"\n\tbinary: '{self.binary!s}'"
            f"\n\taddress: 0x{self.flash_address:08X}"
            f"\n\ttarget: {self.target}"
            f"\n\treset: {self.reset}"
            "\n}"
        )


def flash(config: FlashConfig):
    if config.verbose:
        print(f"Connection to DebugProbe with config: {config}")

    binary_path = config.binary
    if not binary_path.is_absolute():
        binary_path = WORKING_DIRECTORY / binary_path
    binary_path = binary_path.resolve()

    # TODO: If multiple packs need to be added re-work this script to auto-discover.
    pack_path = runfiles.Create().Rlocation("stm32f4xx_dfp/file/STM32F4xx_DFP.pack")
    if pack_path is None:
        raise RuntimeError("Could not locate the STM32F4 CMSIS Device Family Pack.")

    probe_session = session.Session(
        config.probe,
        target_override=config.target,
        pack=[pack_path],
    )
    if probe_session is None:
        raise RuntimeError("Could not connect to provided debug probe.")

    with probe_session:
        board = probe_session.board
        if board is None:
            raise RuntimeError("Session has no board")

        target = board.target
        if config.verbose:
            print(f"Connected to probe with target {target.part_number}")

        target.reset_and_halt()

        programmer = FileProgrammer(probe_session)

        if config.verbose:
            print("Flashing binary")
        programmer.program(str(binary_path), base_address=config.flash_address)

        if config.verbose:
            print("Flashing Complete")

        if config.before_reset is not None:
            config.before_reset()

        if config.reset:
            if config.verbose:
                print("Resetting Target")
            target.reset()


def flash_from(
    binary_path: pathlib.Path,
    target: str,
    uid: str | None,
    before_reset: Callable[[], None] | None = None,
):
    """
    Flashes the binary at the provided path to the first debug probe found that
    matches the provided target.

    If provided, `before_reset` is called once the binary is programmed and the
    target is still halted, right before it is reset into the new binary.
    """

    probes = get_probe_infos()
    if uid is None:
        if len(probes) != 1:
            raise click.ClickException(
                f"Expected exactly one probe since no 'uid' was provided, got {len(probes)}"
            )
        info = probes[0]
    else:

        def find_probe():
            for probe in probes:
                if probe.uid == uid:
                    return probe
            raise click.ClickException(f"Probe with uid '{uid}' was not found.")

        info = find_probe()

    base_address = get_default_base(target)
    if base_address is None:
        raise click.ClickException(
            f"Could not detect base address for target '{target}', please explicitely provide one."
        )

    flash(
        FlashConfig(
            probe=info.probe,
            binary=binary_path,
            flash_address=base_address,
            target=target,
            reset=True,
            verbose=True,
            before_reset=before_reset,
        )
    )

    # assert_reset
    # reset


@click.command()
@click.argument(
    "binary_path",
    required=True,
    type=pathlib.Path,
)
@click.option(
    "--target",
    required=True,
    type=str,
    help="The target of the device to flash too.",
)
@click.option(
    "--uid",
    required=False,
    type=str,
    help="The uid of the flashing probe to select.",
)
def main(binary_path: pathlib.Path, target: str, uid: str | None):
    flash_from(binary_path, target, uid)


if __name__ == "__main__":
    main()
