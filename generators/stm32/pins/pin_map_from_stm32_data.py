import dataclasses
import pathlib
import re

import click
import jinja2

from generators.stm32.pins import stm32_data_parser

PORT_PIN_REGEX = re.compile(r"^P(?P<port>\w)(?P<pin>\d+).*$")
UART_REGEX = re.compile(r"^U(S|)ART(?P<idx>\d+)$")
I2C_REGEX = re.compile(r"^I2C(?P<idx>\d+)$")
TIMER_REGEX = re.compile(r"^TIM(?P<idx>\d+)$")
ADC_REGEX = re.compile(r"^ADC(?P<idx>\d+)$")
ADC_CHANNEL_REGEX = re.compile(r"^IN(?P<channel>\d+)$")
DAC_REGEX = re.compile(r"^DAC(?P<idx>\d+)$")
DAC_CHANNEL_REGEX = re.compile(r"^OUT(?P<channel>\d+)$")


def get_enum_name(pin_name: str):
    """Gets the enum name for a given pin name."""
    match = re.search(PORT_PIN_REGEX, pin_name)
    if not match:
        raise click.ClickException(f"Got unexpected pin name: '{pin_name}'")
    port = match.group("port")
    pin_idx = int(match.group("pin"))
    return f"kP{port.capitalize()}{pin_idx}"


@dataclasses.dataclass
class Pin:
    enum_name: str
    full_name: str
    output: bool
    port_enum: str
    port: str
    pin_idx: int

    @staticmethod
    def from_data(pin: stm32_data_parser.Stm32Data.GpioPin) -> Pin:
        match = re.search(PORT_PIN_REGEX, pin.name)
        if not match:
            raise click.ClickException(f"Got unexpected pin name: '{pin.name}'")
        port = match.group("port")
        pin_idx = int(match.group("pin"))

        return Pin(
            enum_name=get_enum_name(pin.name),
            full_name=pin.name,
            # stm32-data does not track per-pin IO modes. Every STM32 GPIO can be
            # configured as an output, though some (ex. PC13-15) have reduced drive.
            output=True,
            port_enum=f"k{port.capitalize()}",
            port=port.capitalize(),
            pin_idx=pin_idx,
        )


@dataclasses.dataclass
class EnumValue:
    enum_name: str
    enum_value: int


@dataclasses.dataclass
class Uart:
    enum: EnumValue
    tx_pins: list[EnumValue]  # value is AF.
    rx_pins: list[EnumValue]  # value is AF.


@dataclasses.dataclass
class I2c:
    enum: EnumValue
    scl_pins: list[EnumValue]  # value is AF.
    sda_pins: list[EnumValue]  # value is AF.


@dataclasses.dataclass
class Timer:
    enum: EnumValue
    pins: list[EnumValue]  # value is AF.


@dataclasses.dataclass
class Adc:
    enum: EnumValue
    pins: list[EnumValue]  # value is the ADC input channel.


@dataclasses.dataclass
class Dac:
    enum: EnumValue
    pins: list[EnumValue]  # value is the DAC output channel.


def _get_af_pin(pin: stm32_data_parser.Stm32Data.PeripheralPin) -> EnumValue:
    """Gets the pin enum paired with the AF that routes it to its peripheral."""
    if pin.af is None:
        raise click.ClickException(f"Expected an AF for pin '{pin.pin}' ({pin.signal}), got none.")
    return EnumValue(get_enum_name(pin.pin), pin.af)


def _parse_i2cs(data: stm32_data_parser.Stm32Data) -> list[I2c]:
    i2cs: list[I2c] = []
    for i2c in data.get_peripherals("i2c"):
        match = re.search(I2C_REGEX, i2c.name)
        if not match:
            raise click.ClickException(f"Got unexpected i2c name: '{i2c.name}'")
        idx = int(match.group("idx"))
        entry = I2c(EnumValue(f"k{i2c.name}", idx), [], [])

        for pin in i2c.pins:
            if pin.signal == "SDA":
                entry.sda_pins.append(_get_af_pin(pin))
            if pin.signal == "SCL":
                entry.scl_pins.append(_get_af_pin(pin))

        if len(entry.sda_pins) == 0:
            raise click.ClickException(f"Expected at least 1 SDA pin for {i2c.name}, got 0.")

        if len(entry.scl_pins) == 0:
            raise click.ClickException(f"Expected at least 1 SCL pin for {i2c.name}, got 0.")

        i2cs.append(entry)

    return i2cs


def _parse_uarts(data: stm32_data_parser.Stm32Data) -> list[Uart]:
    """Parses all UARTs and USARTs into their enum equivelents and pin lists."""
    uarts: list[Uart] = []
    for uart in data.get_peripherals("usart") + data.get_peripherals("uart"):
        match = re.search(UART_REGEX, uart.name)
        if not match:
            raise click.ClickException(f"Got unexpected uart name: '{uart.name}'")
        idx = int(match.group("idx"))
        entry = Uart(EnumValue(f"k{uart.name}", idx), [], [])

        for pin in uart.pins:
            if pin.signal == "TX":
                entry.tx_pins.append(_get_af_pin(pin))
            if pin.signal == "RX":
                entry.rx_pins.append(_get_af_pin(pin))

        if len(entry.tx_pins) == 0:
            raise click.ClickException(f"Expected at least 1 TX pin for {uart.name}, got 0.")

        if len(entry.rx_pins) == 0:
            raise click.ClickException(f"Expected at least 1 RX pin for {uart.name}, got 0.")

        uarts.append(entry)

    return uarts


def _parse_timers(data: stm32_data_parser.Stm32Data) -> list[Timer]:
    timers: list[Timer] = []
    for timer in data.get_peripherals("timer"):
        match = re.search(TIMER_REGEX, timer.name)
        if not match:
            raise click.ClickException(f"Got unexpected timer name: '{timer.name}'")
        idx = int(match.group("idx"))
        entry = Timer(EnumValue(f"k{timer.name}", idx), [])

        for pin in timer.pins:
            pin_enum = _get_af_pin(pin)
            if pin_enum not in entry.pins:
                entry.pins.append(pin_enum)

        if len(entry.pins) > 0:
            timers.append(entry)

    return timers


def _parse_adcs(data: stm32_data_parser.Stm32Data) -> list[Adc]:
    """Parses all ADCs into their enum equivalents, and the channel of each input pin."""
    adcs: list[Adc] = []
    for adc in data.get_peripherals("adc"):
        match = re.search(ADC_REGEX, adc.name)
        if not match:
            raise click.ClickException(f"Got unexpected adc name: '{adc.name}'")
        idx = int(match.group("idx"))
        entry = Adc(EnumValue(f"k{adc.name}", idx), [])

        for pin in adc.pins:
            channel = re.search(ADC_CHANNEL_REGEX, pin.signal)
            if channel:
                entry.pins.append(EnumValue(get_enum_name(pin.pin), int(channel.group("channel"))))

        if len(entry.pins) == 0:
            raise click.ClickException(f"Expected at least 1 input pin for {adc.name}, got 0.")

        adcs.append(entry)

    return adcs


def _parse_dacs(data: stm32_data_parser.Stm32Data) -> list[Dac]:
    """
    Parses all DACs into their enum equivalents, and the channel of each output pin. Empty
    for chips without a DAC.
    """
    dacs: list[Dac] = []
    for dac in data.get_peripherals("dac"):
        match = re.search(DAC_REGEX, dac.name)
        if not match:
            raise click.ClickException(f"Got unexpected dac name: '{dac.name}'")
        idx = int(match.group("idx"))
        entry = Dac(EnumValue(f"k{dac.name}", idx), [])

        for pin in dac.pins:
            channel = re.search(DAC_CHANNEL_REGEX, pin.signal)
            if channel:
                entry.pins.append(EnumValue(get_enum_name(pin.pin), int(channel.group("channel"))))

        if len(entry.pins) == 0:
            raise click.ClickException(f"Expected at least 1 output pin for {dac.name}, got 0.")

        dacs.append(entry)

    return dacs


def _parse_pins(data: stm32_data_parser.Stm32Data) -> tuple[list[Pin], list[EnumValue]]:
    """Parses the raw data pins into a listt of Pin objects, and a list of Port enums."""

    pins = sorted(
        [Pin.from_data(pin) for pin in data.get_gpio_pins()], key=lambda pin: pin.full_name
    )
    ports = sorted(list(set(pin.port for pin in pins)))
    for port in ports:
        if len(port) > 1 or ord(port[0]) < ord("A") or ord(port[0]) > ord("Z"):
            raise click.ClickException(f"Got unsupported port name {port}")
    port_enums = [EnumValue(f"k{port}", ord(port[0]) - ord("A")) for port in ports]
    return (pins, port_enums)


@click.command()
@click.option("--path", required=True, type=pathlib.Path)
@click.option("--template_h", required=True, type=pathlib.Path)
@click.option("--output_h", required=True, type=pathlib.Path)
@click.option("--namespace", required=True, type=str)
def main(
    path: pathlib.Path,
    template_h: pathlib.Path,
    output_h: pathlib.Path,
    namespace: str,
):
    data = stm32_data_parser.Stm32Data(path)

    env = jinja2.Environment(
        loader=jinja2.FileSystemLoader(template_h.parent), trim_blocks=True, lstrip_blocks=True
    )
    j2_h_template = env.get_template(template_h.name)

    data = stm32_data_parser.Stm32Data(path)
    t_pins, t_ports = _parse_pins(data)
    uarts = _parse_uarts(data)
    i2cs = _parse_i2cs(data)
    timers = _parse_timers(data)
    adcs = _parse_adcs(data)
    dacs = _parse_dacs(data)

    content_h = j2_h_template.render(
        namespace=namespace,
        pins=t_pins,
        ports=t_ports,
        uarts=uarts,
        i2cs=i2cs,
        timers=timers,
        adcs=adcs,
        dacs=dacs,
    )
    output_h.write_text(content_h)


if __name__ == "__main__":
    main()
