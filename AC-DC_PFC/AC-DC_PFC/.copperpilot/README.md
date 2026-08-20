# Project: 3-Phase 3-Level T-Type PFC / Inverter

## Overview
This repository contains the Altium Designer schematic (`AC-DC_PFC.SchDoc`) and project definition (`AC-DC_PFC.PrjPcb`) for a 3-Phase 3-Level T-Type bidirectional AC-DC PFC / inverter power stage.

## Architecture Summary
- **Power Stage**: 3-Phase 3-Level T-Type Neutral Point Clamped (TNPC) converter.
- **Power Devices**:
  - High-side & Low-side: Wolfspeed C3M0022120K (1200V, 22mΩ SiC MOSFETs in TO-247-4).
  - Bidirectional Neutral Clamp: Wolfspeed C3M0045065K (650V, 45mΩ SiC MOSFETs in TO-247-4).
- **Gate Drivers**: Texas Instruments UCC21710QDWQ1 isolated gate drivers with active Miller clamp and DESAT/OC protection.
- **Gate Driver Supplies**: Murata MGJ2D121505SC 2W isolated DC/DC converters (+12V in, +15V/-5V out).
- **Voltage Sensing**: Texas Instruments AMC3330DWE precision isolated amplifiers with internal isolated DC/DC converter.
- **Reference & Signal Conditioning**: Texas Instruments REF2033 (3.3V / 1.65V) and STMicroelectronics TSV914IPT quad op-amps.

## Design Review Status
Comprehensive schematic and netlist review completed on 2026-08-20. See `.copperpilot/DESIGN_REVIEW.md` for full detailed report.
