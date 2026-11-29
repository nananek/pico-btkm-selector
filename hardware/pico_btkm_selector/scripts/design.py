"""Single source of truth for the Pico BTKM Selector board.

Coordinates are millimetres in KiCad PCB space: x grows right, y grows down.
The board outline is (0, 0) to (85, 80).
"""

BOARD_WIDTH_MM = 85.0
BOARD_HEIGHT_MM = 80.0
BOARD_THICKNESS_MM = 1.6

# Net classes used by the router and the PCB setup.
NET_WIDTH_MM = {
    "VBUS_5V": 0.5,
    "VBUS_A": 0.5,
    "VBUS_B": 0.5,
    "+3V3": 0.5,
    "GND": 0.5,
}
DEFAULT_WIDTH_MM = 0.2
CLEARANCE_MM = 0.2

# Reference, symbol, footprint, value, placement, pin -> net.
# Placement is the footprint origin, rotation in degrees (KiCad convention).
COMPONENTS = [
    {
        "ref": "J3",
        "symbol": "Connector_Generic:Conn_02x20_Odd_Even",
        "footprint": "PicoBTKM:RaspberryPi_Pico_Common_THT",
        "value": "Pico WH socket",
        "x": 19.3,
        "y": 54.89,
        "rot": 90,
        "schematic": (155, 145),
        "pins": {
            "1": "UART_TX",
            "2": "UART_RX",
            "3": "GND",
            "4": "USBA_DP",
            "5": "USBA_DM",
            "6": "USBB_DP",
            "7": "USBB_DM",
            "8": "GND",
            "9": "BTN_PASS",
            "10": "BTN_BT1",
            "11": "BTN_BT2",
            "12": "BTN_BT3",
            "13": "GND",
            "14": "BTN_BT4",
            "15": "LED1_GPIO",
            "16": "LED2_GPIO",
            "17": "LED3_GPIO",
            "18": "GND",
            "19": "LED4_GPIO",
            "20": "SLIDE_MODE",
            "21": None,
            "22": None,
            "23": "GND",
            "24": None,
            "25": None,
            "26": None,
            "27": None,
            "28": "GND",
            "29": None,
            "30": None,
            "31": None,
            "32": None,
            "33": "GND",
            "34": None,
            "35": None,
            "36": "+3V3",
            "37": None,
            "38": "GND",
            "39": None,
            "40": "VBUS_5V",
        },
    },
    {
        "ref": "J1",
        "symbol": "Connector:USB_A",
        "footprint": "Connector_USB:USB_A_Molex_67643_Horizontal",
        "value": "USB-A keyboard",
        # Molex 67643: opening is at local +Y. Rotate 180 so it faces the
        # top board edge; the body sits inside the board.
        "x": 25.5,
        "y": 12.99,
        "rot": 180,
        "schematic": (45, 35),
        "pins": {
            "1": "VBUS_A",
            "2": "USBA_DM_CONN",
            "3": "USBA_DP_CONN",
            "4": "GND",
            "5": "GND",
        },
    },
    {
        "ref": "J2",
        "symbol": "Connector:USB_A",
        "footprint": "Connector_USB:USB_A_Molex_67643_Horizontal",
        "value": "USB-A mouse",
        # Same orientation as J1.
        "x": 55.5,
        "y": 12.99,
        "rot": 180,
        "schematic": (85, 35),
        "pins": {
            "1": "VBUS_B",
            "2": "USBB_DM_CONN",
            "3": "USBB_DP_CONN",
            "4": "GND",
            "5": "GND",
        },
    },
    {
        "ref": "ESD1",
        "symbol": "Power_Protection:USBLC6-2SC6",
        "footprint": "PicoBTKM:SOT-23-6_Handsoldering",
        "value": "USBLC6-2SC6",
        # Connector-side ESD clamp for port A. Pins 1/6 are I/O1 and
        # pins 3/4 are I/O2 on the flow-through package.
        "x": 22.0,
        "y": 17.7,
        "rot": 0,
        "schematic": (55, 60),
        "pins": {
            "1": "USBA_DP_CONN",
            "6": "USBA_DP_CONN",
            "3": "USBA_DM_CONN",
            "4": "USBA_DM_CONN",
            "5": "VBUS_A",
            "2": "GND",
        },
    },
    {
        "ref": "ESD2",
        "symbol": "Power_Protection:USBLC6-2SC6",
        "footprint": "PicoBTKM:SOT-23-6_Handsoldering",
        "value": "USBLC6-2SC6",
        "x": 52.0,
        "y": 17.7,
        "rot": 0,
        "schematic": (95, 60),
        "pins": {
            "1": "USBB_DP_CONN",
            "6": "USBB_DP_CONN",
            "3": "USBB_DM_CONN",
            "4": "USBB_DM_CONN",
            "5": "VBUS_B",
            "2": "GND",
        },
    },
    {
        "ref": "J4",
        "symbol": "Connector_Generic:Conn_01x04",
        "footprint": "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical",
        "value": "UART debug",
        "x": 11.0,
        "y": 8.0,
        "rot": 0,
        "schematic": (25, 75),
        "pins": {"1": "GND", "2": "UART_TX", "3": "UART_RX", "4": "+3V3"},
    },
    {
        "ref": "SW6",
        "symbol": "Switch:SW_SPDT",
        "footprint": "Button_Switch_THT:SW_Slide_SPDT_Straight_CK_OS102011MS2Q",
        "value": "SEQ/MULTI",
        "x": 3.5,
        "y": 22.0,
        "rot": 0,
        "schematic": (25, 110),
        "pins": {"1": "GND", "2": "SLIDE_MODE", "3": None},
    },
    {
        "ref": "C6",
        "symbol": "Device:C",
        "footprint": "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm",
        "value": "100nF",
        "x": 10.5,
        "y": 31.0,
        "rot": 90,
        "schematic": (45, 110),
        "pins": {"1": "SLIDE_MODE", "2": "GND"},
    },
    {
        "ref": "F1",
        "symbol": "Device:Fuse",
        # MF-R050 has inline 5.1 mm leads. The KiCad MF-RHT050 footprint
        # uses staggered leads and does not fit this BOM part.
        "footprint": "PicoBTKM:Fuse_Bourns_MF-R050",
        "value": "0.5A",
        "x": 18.0,
        "y": 21.0,
        "rot": 0,
        "schematic": (65, 75),
        "pins": {"1": "VBUS_5V", "2": "VBUS_A"},
    },
    {
        "ref": "F2",
        "symbol": "Device:Fuse",
        "footprint": "PicoBTKM:Fuse_Bourns_MF-R050",
        "value": "0.5A",
        "x": 48.0,
        "y": 21.0,
        "rot": 0,
        "schematic": (85, 75),
        "pins": {"1": "VBUS_5V", "2": "VBUS_B"},
    },
    {
        "ref": "C9",
        "symbol": "Device:C_Polarized",
        "footprint": "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm",
        "value": "10uF",
        "x": 34.0,
        "y": 17.0,
        "rot": 0,
        "schematic": (65, 95),
        "pins": {"1": "VBUS_A", "2": "GND"},
    },
    {
        "ref": "C10",
        "symbol": "Device:C_Polarized",
        "footprint": "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm",
        "value": "10uF",
        "x": 64.0,
        "y": 17.0,
        "rot": 0,
        "schematic": (85, 95),
        "pins": {"1": "VBUS_B", "2": "GND"},
    },
    {
        "ref": "C7",
        "symbol": "Device:C",
        "footprint": "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm",
        "value": "100nF",
        "x": 18.0,
        "y": 24.8,
        "rot": 0,
        "schematic": (65, 115),
        "pins": {"1": "VBUS_A", "2": "GND"},
    },
    {
        "ref": "C8",
        "symbol": "Device:C",
        "footprint": "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm",
        "value": "100nF",
        "x": 48.0,
        "y": 24.8,
        "rot": 0,
        "schematic": (85, 115),
        "pins": {"1": "VBUS_B", "2": "GND"},
    },
    {
        "ref": "C11",
        "symbol": "Device:C_Polarized",
        "footprint": "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm",
        "value": "100uF",
        "x": 3.0,
        "y": 30.0,
        "rot": 0,
        "schematic": (105, 75),
        "pins": {"1": "VBUS_5V", "2": "GND"},
    },
    {
        "ref": "R1",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "22",
        "x": 14.0,
        "y": 28.0,
        "rot": 0,
        "schematic": (25, 145),
        "pins": {"1": "USBA_DP_CONN", "2": "USBA_DP"},
    },
    {
        "ref": "R2",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "22",
        "x": 27.0,
        "y": 28.0,
        "rot": 0,
        "schematic": (55, 145),
        "pins": {"1": "USBA_DM_CONN", "2": "USBA_DM"},
    },
    {
        "ref": "R3",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "22",
        "x": 40.0,
        "y": 28.0,
        "rot": 0,
        "schematic": (85, 145),
        "pins": {"1": "USBB_DP_CONN", "2": "USBB_DP"},
    },
    {
        "ref": "R4",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "22",
        "x": 53.0,
        "y": 28.0,
        "rot": 0,
        "schematic": (115, 145),
        "pins": {"1": "USBB_DM_CONN", "2": "USBB_DM"},
    },
    {
        "ref": "R5",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "15k",
        "x": 14.0,
        "y": 32.0,
        "rot": 0,
        "schematic": (25, 165),
        "pins": {"1": "USBA_DP", "2": "GND"},
    },
    {
        "ref": "R6",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "15k",
        "x": 27.0,
        "y": 32.0,
        "rot": 0,
        "schematic": (55, 165),
        "pins": {"1": "USBA_DM", "2": "GND"},
    },
    {
        "ref": "R7",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "15k",
        "x": 40.0,
        "y": 32.0,
        "rot": 0,
        "schematic": (85, 165),
        "pins": {"1": "USBB_DP", "2": "GND"},
    },
    {
        "ref": "R8",
        "symbol": "Device:R",
        "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
        "value": "15k",
        "x": 53.0,
        "y": 32.0,
        "rot": 0,
        "schematic": (115, 165),
        "pins": {"1": "USBB_DM", "2": "GND"},
    },
]

BUTTONS = [
    ("SW1", "PASS", 22.0, "BTN_PASS", "C1"),
    ("SW2", "1", 32.0, "BTN_BT1", "C2"),
    ("SW3", "2", 42.0, "BTN_BT2", "C3"),
    ("SW4", "3", 52.0, "BTN_BT3", "C4"),
    ("SW5", "4", 62.0, "BTN_BT4", "C5"),
]

# Debounce caps sit under the Pico socket, clear of the button front edge.
# The row stops before the Pico antenna keep-out at x=59.8.
CAP_ORIGINS = [24.5, 31.7, 38.9, 46.1, 53.3]

for index, (ref, label, center_x, net, cap_ref) in enumerate(BUTTONS):
    COMPONENTS.append(
        {
            "ref": ref,
            "symbol": "Switch:SW_Push",
            "footprint": "Button_Switch_THT:SW_PUSH_6mm_H4.3mm",
            "value": label,
            "x": center_x - 3.25,
            "y": 69.25,
            "rot": 0,
            "schematic": (25 + index * 25, 205),
            "pins": {"1": net, "2": "GND"},
        }
    )
    # Put the debounce caps under the Pico socket. The front edge stays clear
    # so the parts do not sit in front of the buttons.
    COMPONENTS.append(
        {
            "ref": cap_ref,
            "symbol": "Device:C",
            "footprint": "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm",
            "value": "100nF",
            "x": CAP_ORIGINS[index],
            "y": 46.0,
            "rot": 0,
            "schematic": (25 + index * 25, 225),
            "pins": {"1": net, "2": "GND"},
        }
    )

LEDS = [
    ("LED1", "R9", 32.0, "LED1_GPIO", "LED1_A", 18.0),
    ("LED2", "R10", 42.0, "LED2_GPIO", "LED2_A", 30.5),
    ("LED3", "R11", 52.0, "LED3_GPIO", "LED3_A", 43.0),
    ("LED4", "R12", 62.0, "LED4_GPIO", "LED4_A", 55.5),
]

for index, (led_ref, res_ref, center_x, gpio_net, anode_net, res_x) in enumerate(LEDS):
    COMPONENTS.append(
        {
            "ref": led_ref,
            "symbol": "Device:LED",
            "footprint": "LED_THT:LED_D3.0mm",
            "value": "Green",
            "x": center_x - 1.27,
            "y": 64.0,
            "rot": 0,
            "schematic": (25 + index * 25, 185),
            "pins": {"1": "GND", "2": anode_net},
        }
    )
    COMPONENTS.append(
        {
            "ref": res_ref,
            "symbol": "Device:R",
            "footprint": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal",
            "value": "1k",
            "x": res_x,
            "y": 59.5,
            "rot": 0,
            "schematic": (25 + index * 25, 195),
            "pins": {"1": gpio_net, "2": anode_net},
        }
    )

MOUNTING_HOLES = [
    ("H1", 5.0, 5.0),
    ("H2", 80.0, 5.0),
    ("H3", 5.0, 75.0),
    ("H4", 80.0, 75.0),
]

for ref, x, y in MOUNTING_HOLES:
    COMPONENTS.append(
        {
            "ref": ref,
            "symbol": "Mechanical:MountingHole",
            "footprint": "MountingHole:MountingHole_3.2mm_M3",
            "value": "M3",
            "x": x,
            "y": y,
            "rot": 0,
            "schematic": (25 + (int(x) // 90) * 40, 245 + (int(y) // 90) * 15),
            "pins": {},
        }
    )


def components_by_ref():
    return {component["ref"]: component for component in COMPONENTS}


def net_pads():
    """Return net name -> list of (ref, pin) pairs."""
    nets = {}
    for component in COMPONENTS:
        for pin, net in component["pins"].items():
            if net is None:
                continue
            nets.setdefault(net, []).append((component["ref"], pin))
    return nets


def power_nets():
    return ["GND", "VBUS_5V", "VBUS_A", "VBUS_B", "+3V3"]
