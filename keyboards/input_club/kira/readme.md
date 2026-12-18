# Input Club Kira

The 99-key Kira uses a 6 × 19 matrix and a 12 MHz crystal. This experimental port provides a dedicated 6KRO USB boot keyboard. Lighting and nonvolatile settings are disabled. Hardware testing is pending.

* Keyboard Maintainer: [QMK Community](https://github.com/qmk)
* Hardware Supported: Input Club Kira, SAM4S8C or SAM4S8B
* Hardware Availability: [Input Club PCB files](https://github.com/kiibohd/pcb/tree/master/Kira)

Build the default application for an existing Kiibohd loader with

    qmk compile -kb input_club/kira -km default

The application starts at 0x00404000 and has a 464 KiB limit. Hold Escape at power-on for Bootmagic. The legacy Kiibohd loader enters DFU directly when the recessed reset switch asserts NRST. The offset build writes the Kiibohd backup-register marker before resetting into the loader. A signed loader also requires its normal signing and packaging process.

Build a standalone SWD image with

    qmk compile -kb input_club/kira -km default -e KIRA_STANDALONE=yes

**The standalone image starts at 0x00400000 and overlaps the bootloader.** Both builds use the same output filenames. Check the ELF vector address before use. Bootmagic is disabled in standalone mode.

The schematic symbol identifies an 8C, while the manufacturer part number and factory firmware indicate an 8B. Confirm the package or chip ID before bring-up. The default targets the 8C and uses only pins shared with the 8B. For an 8B-specific build append `-e MCU=ATSAM4S8B` to either command.

The custom scanner drives one column high at a time. It drains the six pulled-down sense lines for 1 µs between strobes and samples them after 3 µs. Verify scan timing, adjacent-key isolation, lock LED output reports and BIOS/GRUB protocol switching on hardware.
