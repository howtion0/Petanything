# Pre-fabrication review checklist

## Blocking items

- [ ] Select the production EDA target: KiCad or Altium.
- [ ] Obtain KD017 module STEP/DXF and confirm FPC bend direction.
- [ ] Confirm the physical module uses OK-14GM024-04 and procure the mating
      OK-14F024-04 board socket.
- [ ] Mate physical connector samples and continuity-check pin 1 through pin 24.
- [ ] Confirm OK-14F024-04 land pattern against the current manufacturer
      drawing; do not rely on a generic 0.4 mm board-to-board footprint.
- [ ] Confirm 3.3 V IOVCC operation and IM0=IOVCC/IM1=GND with the panel vendor.
- [ ] Obtain or measure maximum LCD_VBAT current at full-white, HBM and maximum
      brightness.
- [ ] Identify approved MPNs for the microphone, USB-C socket, microSD socket,
      battery connector and speaker.

## Schematic review

- [ ] `P_TE` is no-connect with an explicit no-connect marker.
- [ ] `MTP` is isolated from all normal rails.
- [ ] Both VBAT pins are connected with short, wide copper.
- [ ] LCD_VCI_EN, LCD_RESET and TP_RESET have defined power-up states.
- [ ] Only one 2.2 kohm pullup pair is fitted on the shared I2C bus.
- [ ] TCA9554 address straps resolve to 0x20.
- [ ] QMI8658C address strap resolves to 0x6B.
- [ ] Native USB D+/D- map to GPIO20/GPIO19 with 22 ohm series resistors.
- [ ] ESP32 strapping pins have no conflicting external pulls.
- [ ] AXP2101 rail defaults and firmware enable sequence are documented.

## PCB review

- [ ] Board outline is imported from the official STEP-derived geometry.
- [ ] New display/FPC/connector keepouts pass a mechanical overlay.
- [ ] ESP32 antenna keepout is copper/component-free on every required layer.
- [ ] QSPI has no stubs and uses a continuous ground reference.
- [ ] USB is routed as a differential pair.
- [ ] Crystal networks are compact and isolated.
- [ ] Class-D speaker outputs are kept away from RF, QSPI, I2C and microphone
      nets.
- [ ] Analog ground return around ES8311/microphone follows the reference
      topology and joins system ground at the intended point.
- [ ] LCD_VBAT and VCC3V3 copper widths satisfy measured peak current.
- [ ] All power IC exposed pads have thermal vias per package guidance.
- [ ] Test points remain accessible after the display is installed.

## First article

- [ ] Check all rails with the display disconnected.
- [ ] Scan I2C before and after each switched domain is enabled.
- [ ] Validate LCD reset and QSPI frames on a logic analyzer.
- [ ] Verify FT3168 reset timing, address 0x38 and interrupt polarity.
- [ ] Measure inrush, full-white, HBM, Wi-Fi TX and speaker-load current.
- [ ] Run USB, SD, IMU, RTC, microphone, speaker, charging and battery tests.
- [ ] Run a 2.4 GHz antenna sanity check with the final enclosure/display stack.

