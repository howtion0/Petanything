# ESP32-S3 + KD017HVOSN005-C000 hardware

This workspace contains the source-of-truth design package for a board that
keeps the Waveshare ESP32-S3-Touch-AMOLED-1.8 peripherals and GPIO assignment,
while replacing the display assembly with the KD017HVOSN005-C000
(CO5300 + FT3168).

Current status: electrical architecture and pin mapping are complete. The
production schematic and PCB layout have not been captured yet because the EDA
target (KiCad or Altium) and the panel-side mechanical CAD have not been
selected/provided.

Start here:

- [Hardware design specification](hardware/docs/design_spec.md)
- [Display connector netlist](hardware/netlists/display_connector.csv)
- [ESP32/expander GPIO map](hardware/netlists/gpio_map.csv)
- [Major BOM](hardware/bom/major_bom.csv)
- [Firmware pin map](hardware/firmware/pin_config.h)
- [CO5300 initialization table](hardware/firmware/kd017_co5300_init.h)
- [Pre-fabrication review checklist](hardware/docs/review_checklist.md)

