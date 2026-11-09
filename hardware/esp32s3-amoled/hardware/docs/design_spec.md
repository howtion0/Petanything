# KD017HVOSN005-C000 board design specification

## 1. Target

Build a board electrically equivalent to the Waveshare
ESP32-S3-Touch-AMOLED-1.8, retaining all of these functions:

- ESP32-S3R8, 8 MB in-package PSRAM, external 16 MB NOR flash
- Native USB-C
- AXP2101 power management and 3.7 V battery charge/discharge
- QMI8658C 6-axis IMU
- PCF85063ATL RTC with backup supply pads
- microSD
- ES8311 audio codec
- NS4150B speaker amplifier, 8 ohm/1 W speaker
- Analog microphone
- TCA9554 I/O expander
- BOOT and PWR buttons
- UART, I2C, USB and spare GPIO test/expansion pads

The display assembly changes to:

- Module: KD017HVOSN005-C000 Rev V1.1
- Display driver: CO5300
- Touch controller: FT3168
- Resolution: 368 x 448
- Display interface: QSPI
- Touch interface: I2C
- Module connector: OK-14GM024-04 male
- Required board mate: OK-14F024-04 female, 24 contacts, 0.4 mm pitch

```mermaid
flowchart LR
    USB["USB-C / 5 V"] --> PMIC["AXP2101"]
    BAT["3.7 V battery"] <--> PMIC
    PMIC --> R3V3["VCC3V3"]
    R3V3 --> MCU["ESP32-S3R8 + 16 MB flash"]
    R3V3 --> LCD["KD017 CO5300 + FT3168"]
    MCU -- "QSPI GPIO4/5/6/7/11/12" --> LCD
    MCU -- "I2C GPIO14/15" --> BUS["Shared I2C"]
    BUS --> LCD
    BUS --> PMIC
    BUS --> IOX["TCA9554"]
    BUS --> IMU["QMI8658C"]
    BUS --> RTC["PCF85063"]
    BUS --> CODEC["ES8311"]
    MCU -- "SDMMC 1-bit GPIO1/2/3" --> SD["microSD"]
    MCU -- "I2S GPIO8/9/10/16/45" --> CODEC
    CODEC --> AMP["NS4150B + speaker"]
    MIC["Analog microphone"] --> CODEC
    IOX -- "EXIO0/1/2" --> LCD
```

## 2. Source hierarchy

When sources disagree, use this order:

1. KD017HVOSN005-C000 Rev V1.1 module specification and its 4-QSPI
   initialization file.
2. CO5300 and FT3168 vendor documentation.
3. Waveshare reference schematic for every circuit not part of the display
   assembly.
4. Waveshare example firmware for GPIO naming and functional verification.

The Waveshare documentation now describes two shipped versions: V1 uses
SH8601 + FT3168, while V2 uses CO5300 + CST816. This design intentionally uses
the mixed combination CO5300 + FT3168 because that is what the supplied
KD017HVOSN005-C000 module contains.

## 3. Mechanical envelope

Measurements extracted from the official Waveshare STEP assembly:

| Item | Measurement |
|---|---:|
| Reference PCB solid X span | 33.0105 mm |
| Reference PCB solid Y span | 40.6246 mm |
| Reference PCB thickness | 1.1984 mm |
| Reference enclosure | 37.60 x 45.20 x 15.00 mm |
| KD017 module | 33.50 x 40.89 x 2.58 mm |
| KD017 active area | 28.70 x 34.94 mm |

The module is approximately 0.49 mm wider and 0.27 mm taller than the
reference PCB solid. Its active area matches the published reference display,
but enclosure and FPC clearances still require a physical stack-up check.

The PCB outline and component placement should be reconstructed from the
official Waveshare STEP, not from the enclosure photo. Before PCB release,
obtain a STEP or DXF of the KD017 assembly from the panel vendor and overlay it
with:

- Board outline
- OK-14F024-04 connector origin and pin 1
- FPC bend zone
- FPC and component keepouts
- Display adhesive area
- USB, SD, microphone, speaker and side-button openings

## 4. Display replacement

The ESP32 GPIO assignment is retained. Only the connector and display-side
power/control network change.

Key decisions:

- QSPI remains on GPIO4/5/6/7/11/12.
- Display reset remains TCA9554 EXIO0.
- The former `DSI_PWR_EN` signal on EXIO1 becomes `LCD_VCI_EN`.
- Touch reset remains TCA9554 EXIO2.
- Touch interrupt remains GPIO21.
- Touch I2C remains the shared GPIO14/GPIO15 bus.
- KD017 pin 14 `P_TE` is explicitly NC and must not be routed. GPIO13 is
  therefore freed and may be brought to a test pad.
- KD017 pin 10 `MTP` is an 8.25 V OTP programming input. It must not be tied to
  any normal board rail. Leave it unconnected or expose it only through an
  isolated, clearly labelled production test pad.

The complete 24-pin mapping is in
`hardware/netlists/display_connector.csv`.

## 5. Display power

The module specification allows:

- IOVCC: 1.65 to 3.3 V
- VBAT: 2.9 to 5.0 V
- VCI_EN high: 2.5 to 3.3 V
- Touch supply: 3.3 V

For direct connection to ESP32-S3 GPIO, use 3.3 V IOVCC. Tie IM0 high to
IOVCC and IM1 low to GND through configurable 0 ohm/10 kohm straps. This keeps
the mode voltage within the selected I/O rail even though the pin table
describes the nominal high level as 1.8 V.

Recommended implementation:

- `LCD_IOVCC`: VCC3V3 through a 0 ohm or ferrite option, with 4.7 uF + 100 nF
  at the connector.
- `LCD_VBAT`: VCC3V3 through an independent 0 ohm/ferrite option, with at
  least 2 x 22 uF + 100 nF at pins 16/17.
- `TP_VCC_3V3`: VCC3V3 with 1 uF + 100 nF at pin 23.
- `LCD_VCI_EN`: EXIO1 plus a 100 kohm pulldown so the display power IC remains
  off while the I/O expander is in reset/default input state.
- `LCD_RESET`: EXIO0 plus a 100 kohm pulldown.
- `TP_RESET`: EXIO2 plus a 100 kohm pulldown.
- Place optional current-measurement jumpers on LCD_VBAT and TP_VCC_3V3 for
  first-article validation.

The supplied display document does not specify worst-case full-white current.
Do not release the DCDC1 thermal/current design until that value is supplied or
measured on a sample.

## 6. Shared I2C bus

GPIO14 is SCL and GPIO15 is SDA. Retain the reference 2.2 kohm pullups to
VCC3V3 and avoid adding another strong pullup pair on the display sheet.

Expected 7-bit addresses:

| Device | Address |
|---|---:|
| TCA9554 | 0x20 |
| AXP2101 | 0x34 |
| FT3168 | 0x38 |
| PCF85063 | 0x51 |
| QMI8658C | 0x6B |
| ES8311 | 0x18 |

Run an I2C scan on every first article before enabling the display and audio
power domains.

## 7. QSPI routing

Use the original GPIO assignment:

| Signal | ESP32-S3 |
|---|---:|
| QSPI_SIO0 | GPIO4 |
| QSPI_SIO1 | GPIO5 |
| QSPI_SIO2 | GPIO6 |
| QSPI_SIO3 | GPIO7 |
| QSPI_SCLK | GPIO11 |
| LCD_CS | GPIO12 |

Layout requirements:

- Route clock and four data lines as one short group on the same layer when
  practical.
- Keep stubs out of the QSPI group.
- Provide optional 0 ohm/22 ohm series footprints close to the ESP32 for
  first-article edge-rate tuning.
- Keep the group away from the antenna, crystal, microphone input and class-D
  speaker output.
- Use an uninterrupted ground reference below the group.

The CO5300 QSPI command frame uses instruction `0x02` and a 24-bit command
address `{0x00, CMD, 0x00}`. Pixel transfers use the quad-data instruction
`0x32`; RAM write starts with command `0x2C` and may continue with `0x3C`.

## 8. Power/reset sequence

At initial power-up:

1. Hold EXIO1 (`LCD_VCI_EN`), EXIO0 (`LCD_RESET`) and EXIO2 (`TP_RESET`) low.
2. Enable/stabilize VCC3V3.
3. Initialize the TCA9554 at 0x20.
4. Set `LCD_VCI_EN` high.
5. Drive display reset high for 1 ms, low for 10 ms, then high for at least
   120 ms.
6. Execute the KD017 CO5300 initialization table.
7. Keep FT3168 reset low for at least 5 ms after its supply is valid, release
   it, then wait at least 70 ms before the first I2C access.

The vendor initialization table is encoded in
`hardware/firmware/kd017_co5300_init.h`.

## 9. Circuits retained from the reference

Retain the reference implementation and layout intent for:

- ESP32-S3R8 core supply, 40 MHz crystal, RF matching and PCB antenna
- W25Q128JVSIQ external flash
- USB-C CC resistors, USB series resistors and ESD/TVS protection
- AXP2101 charger, battery thermistor, inductors, decoupling, RTC backup and
  PWRON/PWROK connections
- TCA9554 address straps and interrupt/control mapping
- QMI8658C, PCF85063ATL and 32.768 kHz crystal
- microSD socket and pullups
- ES8311 analog/digital grounding and I2S mapping
- NS4150B amplifier, differential input network and speaker EMI network
- Microphone bias/filter network
- BOOT/PWR buttons and all expansion/test pads

The reference PDF does not identify an orderable microphone MPN, USB-C socket
MPN, microSD socket MPN or every mechanical connector MPN. Those parts require
package matching against the STEP assembly or explicit approved alternates.

## 10. References

- Waveshare product documentation:
  https://docs.waveshare.net/ESP32-S3-Touch-AMOLED-1.8/
- Waveshare hardware resources:
  https://docs.waveshare.net/ESP32-S3-Touch-AMOLED-1.8/Resources-And-Documents/
- Waveshare reference schematic:
  https://www.waveshare.net/w/upload/b/bd/ESP32-S3-Touch-AMOLED-1.8.pdf
- Waveshare example repository:
  https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8
- OK-14GM/OK-14F connector drawing:
  https://forum.digikey.com/uploads/short-url/iY3vtItLCmgcy7ssgTvX8ehoMAy.pdf
