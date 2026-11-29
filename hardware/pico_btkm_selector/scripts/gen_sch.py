#!/usr/bin/env python3
"""Generate the flat, label-connected KiCad schematic from design.py."""

from pathlib import Path
import sys

import kicad_sch_api as ksa

sys.path.insert(0, str(Path(__file__).resolve().parent))
import design


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    output = root / "pico_btkm_selector.kicad_sch"

    schematic = ksa.create_schematic("Pico BTKM Selector")
    schematic.set_paper_size("A3")
    schematic.set_title_block(
        title="Pico BTKM Selector",
        rev="v1",
        company="",
        comments={1: "USB/BLE keyboard and mouse selector"},
    )
    schematic.add_text(
        "J3 pin numbers are the Pico WH physical pins 1-40.\n"
        "Pins 1-20 are one row and pins 21-40 the other.\n"
        "This is a flat schematic: same-name labels are connected.",
        (110, 105),
        size=1.2,
    )

    for component in design.COMPONENTS:
        schematic.components.add(
            component["symbol"],
            component["ref"],
            component["value"],
            position=component["schematic"],
            footprint=component["footprint"],
        )

    for component in design.COMPONENTS:
        for pin, net in component["pins"].items():
            if net is None:
                position = schematic.get_component_pin_position(
                    component["ref"], pin
                )
                if position is not None:
                    schematic.no_connects.add(position)
            else:
                schematic.add_label(net, pin=(component["ref"], pin), size=0.8)

    # All Pico pins are passive in the generic 2x20 symbol, so drive each
    # power net with a PWR_FLAG for ERC.
    for index, net in enumerate(design.power_nets()):
        ref = f"PWR{index + 1:02d}"
        schematic.components.add(
            "power:PWR_FLAG",
            ref,
            "PWR_FLAG",
            position=(25 + index * 30, 265),
        )
        schematic.add_label(net, pin=(ref, "1"), size=0.8)

    schematic.save(str(output))
    print(f"wrote {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
