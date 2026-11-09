#!/usr/bin/env python3
"""Preserve the original S31 UART component's ESP-IDF 6.1 GDMA API correction."""
import argparse
from pathlib import Path
import re

OLD = """    // Get RX alignment constraints
    gdma_get_alignment_constraints(rx_dma_chan_, &rx_int_mem_align_, &rx_ext_mem_align_);"""
NEW = """    // Get RX alignment constraints (ESP-IDF 6.1+ API)
    gdma_channel_alignment_info_t rx_align_info = {};
    ESP_RETURN_ON_ERROR(gdma_get_channel_alignment_constraints(rx_dma_chan_, &rx_align_info), kTag, "Get RX DMA alignment failed");
    rx_int_mem_align_ = rx_align_info.int_mem_alignment;
    rx_ext_mem_align_ = rx_align_info.ext_enc_mem_alignment;"""


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--component", type=Path, default=root / "components/78__uart-uhci")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    manifest = args.component / "idf_component.yml"
    source = args.component / "src/uart_uhci.cc"
    if not manifest.is_file() or not source.is_file():
        parser.error("missing local UART component; see INTEGRATION.md")
    if not re.search(r"(?m)^version:\s*['\"]?0\.3\.3['\"]?\s*$", manifest.read_text()):
        parser.error("this patch supports only uart-uhci 0.3.3")
    content = source.read_text()
    if content.count(NEW) == 1 and OLD not in content:
        print("UART GDMA patch: PASS (already applied)")
        return
    if args.check:
        parser.error("UART GDMA patch is not applied")
    if content.count(OLD) != 1 or NEW in content:
        parser.error("unexpected source; refusing an ambiguous patch")
    source.write_text(content.replace(OLD, NEW))
    print("UART GDMA patch: applied")


if __name__ == "__main__":
    main()
