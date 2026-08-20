# Design Review Report: 3-Phase 3-Level T-Type PFC / Inverter

## Executive Summary
A comprehensive schematic and netlist audit was performed on `AC-DC_PFC.SchDoc` (Altium Designer project `AC-DC_PFC.PrjPcb`). The design implements a 3-Phase 3-Level T-Type (TNPC) converter topology utilizing 1200V / 650V SiC MOSFETs, Texas Instruments UCC21710 isolated gate drivers, Murata MGJ2D isolated DC-DC supplies, and Texas Instruments AMC3330 isolated voltage sensing amplifiers.

While the fundamental component selection, silicon ratings, and local decoupling networks are well chosen, critical copy-paste schematic wiring defects currently short isolated driver grounds together, parallel op-amp and sensing signals across phases, leave Phase 2/3 MOSFET gates floating, and short all 3 AC sensing inputs together.

---

## 1. What Is Done Well

| Design Aspect | Implementation Detail | Technical Merit |
| :--- | :--- | :--- |
| **Power Stage Topology** | 3-Phase 3-Level T-Type bridge with Wolfspeed C3M0022120K (1200V, 22mΩ) and C3M0045065K (650V, 45mΩ) | High-efficiency 3-level switching with low conduction and switching losses; reduced filter inductor requirements. |
| **Kelvin Source Usage** | TO-247-4 packages utilized with dedicated Driver Source (pin 3) separate from Power Source (pin 2) | Eliminates source inductance feedback from the power loop, minimizing gate ringing and turn-on loss. |
| **Isolated Gate Drive** | Texas Instruments UCC21710QDWQ1 with Active Miller Clamp (`CLMPI`) and split `OUTH`/`OUTL` | Dedicated pull-up/pull-down damping (5Ω + 3Ω turn-on, 5Ω + 3Ω turn-off) with low-impedance clamp against dV/dt false turn-on. |
| **Isolated Asymmetric Supplies** | Murata MGJ2D121505SC 2W DC-DC converters (+12V in to +15V / -5V out) per channel | Optimal gate drive rails (+15V for full SiC channel enhancement, -5V for fast, noise-immune turn-off). |
| **Isolated Sensing Architecture** | Texas Instruments AMC3330DWE precision isolated amplifiers with internal isolated DC-DC converters | Eliminates the need for external secondary isolated power supplies; integrated reinforced isolation. |
| **High-Voltage Resistor Divider Strings** | Series strings of 3x 301kΩ resistors (total 903kΩ per branch) | Distributes voltage stress (~270V max per 0805/1206 resistor) to prevent voltage breakdown and dielectric breakdown. |
| **Split DC-Link Decoupling** | High-voltage electrolytic capacitors (3x 470uF 550V per rail) in parallel with low-ESL film capacitors (4.7uF 630V & 5uF 900V) | Provides bulk energy storage with high-frequency ripple suppression directly adjacent to switching cells. |
| **Reference Generation & EMI Filtering** | TI REF2033 (3.3V / 1.65V) with Murata BLM21PG221SN1D ferrite beads | Low-noise biasing for differential-to-single-ended op-amp translation and zero-crossing detection. |

---

## 2. Prioritized Fix List

| Priority | Category | Issue Description | Root Cause & Impact | Corrective Action |
| :--- | :--- | :--- | :--- | :--- |
| **CRITICAL** | Gate Drive | **Gate Driver Outputs & Isolated Grounds Shorted Across Channels 3, 4, 5, 6** | Channels 3, 4, 5, 6 share identical ports (`GATE_1_1`, `GATE_1_2`, `SOURSE_1`). This shorts the gate drive outputs and isolated 0V reference grounds of four separate drivers together. | Rename ports on Driver 3 to `GATE_2_1_1`/`GATE_2_1_2`, `SOURSE_2_1`; Driver 4 to `GATE_2_2_1`/`GATE_2_2_2`, `SOURSE_2_2`; Driver 5 to `GATE_3_1_1`/`GATE_3_1_2`, `SOURSE_3_1`; Driver 6 to `GATE_3_2_1`/`GATE_3_2_2`, `SOURSE_3_2`. |
| **CRITICAL** | Power Stage | **Phase 2 and Phase 3 MOSFET Gates Floating** | MOSFETs Q11, Q12, Q13, Q14, Q15, Q16, Q17, Q18 gates and Kelvin sources have net names matching `GATE_2_x` and `GATE_3_x`, which do not connect to any driver. | Correcting the driver ports (above) will establish gate connections to all phase MOSFETs. |
| **CRITICAL** | Power Stage | **T-Type Neutral Bidirectional Switches Unconnected (Floating Gates)** | MOSFETs Q2, Q3, Q7, Q8, Q9, Q10 (650V neutral clamping switches) have floating gates and sources with no driver channels assigned. | Add 3 or 6 isolated gate driver channels to control the bidirectional neutral midpoint switches. If operated as a standard 2-level inverter, remove these switches. |
| **CRITICAL** | Sensing | **AC Voltage Sensing Inputs Shorted Together (`PH_A`)** | The high-voltage input port on all three AMC3330 sensing divider networks is labeled `PH_A`. | Rename Phase B sensing input to `PH_B` and Phase C sensing input to `PH_C`. |
| **CRITICAL** | Protection | **DESAT Diode Cathodes Floating** | Cathodes of D1..D6 (US1Q-TP) connect to floating ports `DESAT_1_1`/`DESAT_1_2` and not to MOSFET Drains. | Connect the cathode of each high-side DESAT diode to the corresponding MOSFET Drain (+DC / Phase Node), and low-side diodes to their respective Phase switching nodes. |
| **HIGH** | Gate Drive | **PWM Input Ports Duplicated Across Phases** | `PWM_1_1` is tied to Drivers 1, 3, 5; `PWM_1_2` is tied to Drivers 2, 4, 6. | Assign independent PWM ports: `PWM_1_1`/`PWM_1_2` (Ph A), `PWM_2_1`/`PWM_2_2` (Ph B), `PWM_3_1`/`PWM_3_2` (Ph C). |
| **HIGH** | Sensing | **Voltage Sensing Output Signals Paralleled Across Channels** | Ports `OUT_P_A`, `OUT_N_A`, `V_SENS_A`, `ZVD_A` are duplicated on Channels 1, 2, and 3. | Rename Channel 2 outputs to `OUT_P_B`, `OUT_N_B`, `V_SENS_B`, `ZVD_B` and Channel 3 outputs to `OUT_P_C`, `OUT_N_C`, `V_SENS_C`, `ZVD_C`. |
| **HIGH** | Signal Chain | **AMC3330 Output to Op-Amp Signal Disconnection (Coordinate Gap)** | Ports `OUT_P_A` and `OUT_N_A` next to resistors R89/R90 (and Ph B/C equivalents) have a 119 mil coordinate gap with no connecting wire. | Draw wires between the AMC3330 output ports and the filter input resistors R89/R90. |
| **HIGH** | Signal Chain | **9 Op-Amp ICs Have Floating Power Pins** | Op-amps U10, U11, U12, U16, U17, U18, U22, U23, U24 have pin 4 (VDD) and pin 11 (VSS) floating. | Connect Pin 4 to `+3V3_REF_x` and Pin 11 to `GND` on all op-amp ICs. |
| **MEDIUM** | Signal Chain | **TSV914 Quad Op-Amp Channel Paralleling** | Multi-unit TSV914 op-amps have inputs and outputs of all 4 internal units (A, B, C, D) wired in parallel. | Wire only one unit per gain/filter stage, and properly terminate unused op-amp channels as unity-gain buffers tied to mid-rail. |
| **MEDIUM** | Schematic | **Unannotated Component Designators** | All 329 components in the schematic use question mark designators (`U?`, `C?`, `R?`, `VT?`, `J?`, `Q?`). | Run schematic annotation (`Tools -> Annotate Schematics`) to assign unique reference designators. |
| **LOW** | Schematic | **Stray Unconnected Component U7** | UCC5350MCDWVR (U7) is floating at schematic coordinates (1682, 3682) with all 8 pins unconnected. | Delete U7 or wire it into the neutral switch gate drive circuit. |
