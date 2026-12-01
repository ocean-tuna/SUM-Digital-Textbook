# RTA-SUM (Real-Time Application - Standard Utility Modules)

## Project Overview

**RTA-SUM** is the ETAS / Bosch automotive software suite of standard utility modules and system underlying modules designed for AUTOSAR Classic platforms (specifically targeting General Motors / GM SUM architectures, version 8.x).

This workspace (`TrainingSUM`) serves as the centralized training hub, documentation suite, architectural reference, and core engineering baseline for the **10 RTA-SUM software components (SW-Cs)**. It integrates:
- **Interactive Web Training Portal:** `SUM_Training.html` and the deep-dive modules in `Modules/` providing rich visual architecture diagrams, SWC port/runnable specifications, and EcucParamDef configuration guides.
- **AUTOSAR SW-C Implementations:** Embedded C source files (`src/`), public APIs (`api/`), and RAM/variable definitions.
- **Model-Based Code Generation:** openArchitectureWare (oAW) workflows, Xtend (`.ext`), Check (`.chk`), BAMF configurations, and Xpand (`.xpt`) templates for AUTOSAR BCT code generators.
- **Formal Specifications & User Documentation:** LaTeX design documents, Doxygen detailed design specifications, and Sphinx DocsAsCode (Sphinx-Needs) requirements.

---

## The 10 RTA-SUM Modules

| Module | Full Name | Category | Primary Responsibility |
|:---|:---|:---|:---|
| **SUSD** | Start Up / Shut Down Coordinator | Lifecycle | Central ECU lifecycle manager (Init, Run, Sleep, Off, Reset, Boot); coordinates wakeup source handling, execution permission (`PermitExecution`), shutdown voting, battery voltage classification, and vehicle power mode. |
| **SSC** | Security Service Coordinator | Security | Secure onboard communication coordinator: MAC verification via SecOC, cryptographic operations via CSM/HSM, SHE key provisioning, anti-replay freshness value management, SBAT validation, and ECU unlock. |
| **SPM** | Software / Power Manager | Service / CDD | Split into **Software Manager (SM)** (application-layer SOME/IP service lifecycle, power profiles, shutdown coordination) and **Power Manager (PM)** (Complex Device Driver handling physical wakeup TC10/ETH/CAN WUF/GPIO, heartbeats, WUF rolling buffer). |
| **SSFM** | Signal Status & Fault Monitor | Communication | Monitors quality and availability of bus signals (CAN, LIN, Ethernet); evaluates SecOC authentication, E2E Alive Counter (ARC), and CRC; handles DTC reporting and debouncing. |
| **PNC** | Partial Network Coordinator | Communication | Controls Partial Network (PN) communication; manages a 6-state FSM per PN; evaluates activation criteria; coordinates PDU group enabling/disabling via BswM and ComM. |
| **LNM** | LIN Network Manager | Communication | LIN master/commander manager: coordinates network activation/deactivation, schedule table switching, responder node loss detection, MSCL, and CyberFill (DID 0xF1BE). |
| **SUM_SOH** | State of Health Manager | Diagnostics | ECU health metrics monitor: counts faults, resets, communication anomalies, and OS protection violations; persists records in NvM; exposes metrics via DIDs 0xF08F–0xF094 and RID 0x02C0. |
| **SUM_DIAG** | Diagnostic Application Service | Diagnostics | Gatekeeper for UDS diagnostic requests (Services 0x10, 0x11, 0x22, 0x28, 0x2E, 0x31, 0x85); manages Manufacturer Enable Counter (MEC), ECU reset requests, comm control, and OTA programming flags. |
| **SrvcMgr** | Service Manager | Service | Bridges diagnostic tools, AUTOSAR Service Discovery (Sd), and SUM modules for SOME/IP service lifecycle management and client/server activation. |
| **TCS** | Timing Client Service | Timing | ECU clock keeper: synchronizes global vehicle time from master clock over CAN/Ethernet, maintains local tick counter, persists timestamps to NvM, and supplies timestamps to Dem and Dcm (DID 0xF129). |

### Interfacing AUTOSAR BSW Modules
- **NvM:** Persistent storage for MEC, health metrics, DIDs, and configuration states.
- **Dem:** Fault reporting via `Dem_SetEventStatus()` and DTC management.
- **Dcm:** UDS diagnostic dispatching via RTE Client/Server ports.
- **Com & ComM:** PDU group enable/disable and communication state control.
- **BswM:** Mode arbitration and action list execution.
- **SecOC & CSM:** Cryptographic MAC verification, encryption/decryption, and key management.
- **WdgM:** Watchdog supervision and alive checkpoint reporting.

---

## Directory Structure & Conventions

```
TrainingSUM/
├── GEMINI.md                                  # Repository instructions and context
├── SUM_Training.html                          # Main interactive training portal (open in browser)
├── Modules/                                   # Standalone interactive training HTML guides
│   ├── SUM_Architecture.html                 # Interactive SVG architecture & RTE port diagram
│   ├── SUM_SWC_Diagrams.html                 # Component runnables, ports, IRVs, and interfaces
│   ├── SUM_ParamDef_Guide.html                # EcucParamDef configuration guide & common patterns
│   └── <MODULE>_Training_Documentation.html   # Comprehensive technical guide per module
│
├── <Module_Dirs>/                             # Component source trees (DIAG, LNM, PNC, SOH, spm,
│                                              # SrvcMgr, SSC, SSFM, Susd, TCS)
│   ├── 10_Documents/                          # Requirements and Sphinx DocsAsCode (e.g. spm)
│   ├── 20_Design/                             # Detailed design: LaTeX or Doxygen
│   │   ├── chapters/ or pages/                # Source content (.tex or .md)
│   │   ├── config.py                          # Metadata and LaTeX variable bindings
│   │   ├── build_design_document.bat          # LaTeX / Doxygen compilation script
│   │   └── Doxyfile                           # Doxygen configuration (when applicable)
│   ├── 20_Implementation/                     # Core software implementation
│   │   ├── api/                               # Public header files (SUM_<Mod>.h, *_Types.h, *_Ram.h)
│   │   ├── src/                               # C source files (SUM_<Mod>.c, *_Runnables.c, etc.)
│   │   └── scripts/
│   │       ├── paramdef/                      # AUTOSAR parameter definitions (*EcucParamDef.arxml)
│   │       └── templates/                     # oAW workflows (.oaw), checks (.chk), Xpand (.xpt)
│   ├── 60_User_Guide/ or 70_UserGuide/        # User guides (LaTeX)
│   └── 80_ArchitectureDesign/                 # Architecture design specifications (LaTeX)
```

---

## Building and Running

### 1. Interactive Training Documentation
- Open `SUM_Training.html` directly in any modern browser (Chrome, Edge, Firefox).
- Navigation: Use the collapsible left sidebar to load individual modules or use `Ctrl+B` to toggle sidebar view.
- Sub-views:
  - Architecture: Click modules to filter AUTOSAR port connections (Sender/Receiver, Client/Server, Mode, Callbacks).
  - SWC Diagrams: Inspect runnables, triggers (INIT, PERIODIC, EVENT), IRVs, and port mappings.
  - ParamDef Guide: Search Ecuc parameter types, containers, and multiplicities.

### 2. LaTeX Document Generation (Design Documents & User Guides)
Building LaTeX documentation requires local ETAS doc tools (`MiKTeX` portable, `SumatraPDF`, `sum_tools`):
- **Prerequisites / Environment Variables:**
  ```cmd
  setx SUM_DOC_TOOLS "C:\path\to\sum_doc_tools"
  setx SUM_TOOLS "C:\path\to\sum_tools"
  ```
- **Build Commands:**
  Run the batch script inside the respective directory:
  ```cmd
  # Build module design document (e.g. DIAG)
  cd DIAG\20_Design
  build_design_document.bat [silent]

  # Build module user guide (e.g. DIAG)
  cd DIAG\60_User_Guide
  build_user_guide.bat [silent]
  ```

### 3. Doxygen Documentation (SrvcMgr, SSFM, PNC, SOH)
For modules utilizing Doxygen detailed designs:
```cmd
cd SrvcMgr\20_Design
rename_to_md.bat          # Prepares markdown files if needed
doxygen Doxyfile          # Generates HTML output in .\output\html\index.html
```

### 4. Code Generation (openArchitectureWare / BCT)
Code generation is driven by Bosch Configuration Tool (BCT) / ISOLAR and openArchitectureWare:
- **Workflows:** `<Mod>_Generate.oaw`, `<Mod>_Validate.oaw` located in `20_Implementation/scripts/templates/`.
- **Validation Rules:** `<Mod>.chk` checks Ecuc configuration constraints (e.g., MEC > 0, valid references).
- **Templates:** `.xpt` files expand ARXML configurations into generated files:
  - `SUM_<Mod>_Cfg.h` & `SUM_<Mod>_Cfg.c` (Compile-time pre-compile configuration)
  - `SUM_<Mod>_Cfg_SWCD.arxml` (AUTOSAR Software Component Description)
  - `SUM_<Mod>_Runnables.c` (RTE runnable skeletons and dispatchers)

---

## Development & Coding Conventions

### Embedded C (AUTOSAR Classic & MISRA C)
- **Standard Types:** Always use AUTOSAR standard types (`uint8`, `uint16`, `uint32`, `boolean`, `Std_ReturnType`). Never use raw primitive types like `int` or `char`.
- **Compiler Abstraction Macros:**
  - Function declarations: `FUNC(rettype, memclass) FunctionName(void);`
  - Variable declarations: `VAR(type, memclass) VariableName;`
  - Pointer declarations: `P2VAR(type, ptrclass, memclass)` or `P2CONST(type, ptrclass, memclass)`.
- **Static Scoping:** Local functions and internal module state variables must always be declared `static`.
- **MISRA / PRQA Annotations:** Document PRQA suppressions explicitly using inline pragmas:
  ```c
  /* PRQA S 0380 1 # header included from RTE */
  #include "Rte_SUM_DIAG.h"
  ```
- **Requirements Traceability:** Trace functions and macros to Software Detailed Design (SDD) or System Requirements Specification (SRS) tags:
  ```c
  /* [$Satisfies $SDD_DIAG 071] */
  #define DIAG_PERMITEXECUTION_MASK  1u
  ```
- **Banner Headers:** Maintain standard ETAS copyright banners and administrative information at the top of every `.c` and `.h` file.

### openArchitectureWare (oAW) & Xpand (`.xpt`)
- Use proper guillemet formatting (`«` `»` / ISO-8859-1 or UTF-8).
- Keep requirements traceability blocks: `«REM»[$Satisfies $SDD_<MOD> <id>]«ENDREM»`.
- Structure templates with `«DEFINE Root FOR Autosar»` and delegate through sub-defines (`«EXPAND ...»`).

### Git & Workspace Standards
- Do not commit generated build artifacts (PDFs, Doxygen output directories, temporary `.docm` files).
- Keep HTML training documentation in sync when altering module APIs, parameters, or architecture models.
