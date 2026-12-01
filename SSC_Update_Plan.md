# RTA-SUM SSC: Specification Analysis & Repository Update Plan

## 1. Executive Summary

This document captures the comparative analysis between the older specification baseline (**GB8002 Issue 167** from VIP26) and the latest implementation and specification baselines (**SDV-8002 Issue 27.27.185.0p0 / 27.27.205 / 29.29.215** from SDV 2.0 PI25–PI26) for the **Security Service Coordinator (SSC)** module.

It details all functional, architectural, diagnostic, and interface changes in SSC, highlights the gaps in the current `TrainingSUM` workspace, and provides an actionable four-phase roadmap to bring the training portal and engineering assets up to date.

---

## 2. Specification Baseline Comparison

| Dimension | Older Baseline (`GB8002_167`) | Newer Baseline (`SDV-8002` / SDV 2.0 PI25–PI26) |
|:---|:---|:---|
| **Primary Specification** | `GB8002: AUTOSAR Standard Utility Modules Specification` (Issue 167, Global B / VIP26) | `SDV-8002: AUTOSAR Standard Utility Modules Specification` (Issue `27.27.185.0p0` / `27.27.205` / `29.29.215`) |
| **SecOC & Freshness** | `GB8002` + early `CYS5402` (primarily CAN, 4-byte FV) | `CYS5402` (Issue `27.27.184.1p0`): 5-byte `SecOCFreshnessValueID`, Ethernet SOME/IP, truncated FV |
| **ECU Unlock** | `GB4001` / `CYS4001` (v23.x–v25.x) | `CYS4001` (Issue `27.27.171`): Decoupled from APSRKP; RMEC integration |
| **Regional Provisioning** | Legacy SHE key provisioning | `CYS2407` (`27.27.179`): Dual flash CysInfoBlocks (`0x2000`, `0x4000`), up to 255 key slots |
| **Secure Boot & Bypass** | Generic Seed & Key unlock | `CYS2310` / `CYS2320`: SBAT (Signature Bypass Authorization Ticket) V1 & full V2 state machines |
| **Diagnostic Infra** | `GB6003` / `GB6001` | `SDV-6001` (`27.27.184.1p0`), `SDV-6000` (`27.27.178.3p1`), `CYS4008` (`27.27.179`) |
| **Calibration / XCP** | Not integrated in SSC | `SDV-6020` (`27.27.181.0p0`): Integrated XCP security checking & runtime enable/disable |
| **Platform Target** | Older RTA-CAR / AUTOSAR 4.x | RTA-CAR 12.3.x / AUTOSAR 20.11–22.11 (`AUTOSAR_Platform` types) |

---

## 3. What Changed in Module SSC

### A. Architecture & Scope Realignment (Removal of Legacy Features)
- **Non-Authenticated Message Handling Removed:** Under `GB8002_167`, SSC was responsible for signal aggregation and ARC (Alive Rolling Count), PV (Protection Value), CS (Checksum), and CRC generation/verification. In SDV 2.0, this was entirely removed from SSC and migrated to SSFM and standard AUTOSAR E2E / Com.
- **Legacy Communication Modes Removed:** Legacy **Burst Mode** and **Asynchronous Bulk Mode** were deleted (`GMSUM-7120`).
- **Legacy APIs Deprecated:** The proprietary `RB_She` API was replaced with standard AUTOSAR `Csm` APIs (`GMSUM-7298`). The legacy `Key_Storage` port was replaced by the AUTOSAR `KeySetValid` API (`GMSUM-9285`).
- **Container Realignment:** `SscDiagReferences` moved into `SscConfigSet` and was renamed `SscDcmReferences`.

### B. SecOC & Freshness Value Management (FVM) Enhancements
- **Ethernet (SOME/IP) Support:** Added full support for Ethernet service-based authenticated communication alongside CAN/CAN-FD (`GMSUM-7288`, `GMSUM-7312`, `GMSUM-7290`).
- **5-Byte Freshness Value IDs:** Transitioned from legacy 4-byte IDs to 5-byte `SecOCFreshnessValueID` (`GMSUM-7371`–`7375`). Parameter `AuthenticationId` unifies `AuthenticationIdByte0-4` into one configuration (`GMSUM-7882`).
- **Truncated Freshness Value & Concurrency Safety:** Added support for truncated FV (`Runnable_SSC_SecOC_GetTxFreshnessTruncData`). Added `Ssc_TxMsg_Increment_Counter_State` array to eliminate race conditions between truncated FV provisioning and PCSM transmission (`GMSUM-7643`).
- **Dynamic Csm Job Callout:** Implemented `Ssc_GetCsmJobId()` callout to dynamically provide the `CsmJobId` to SecOC (`GMSUM-7369`).
- **Authentication Bypass:** Implemented `SecOC_VerifyStatusOverride` via client/server interface `SecOC_VerifyStatusConfiguration` (`GMSUM-7996`).
- **Startup Counter Rollback:** First MAC-verified counter post-initialization is treated as authoritative, allowing safe handling of post-reset state discrepancies (`GMSUM-10518`).
- **IVMAS Publishing:** Added P-Port `IF_SUM_SSC_IVMAS` for SSC to publish the In-Vehicle Message Authentication Status (`GMSUM-7998`).
- **SPM Integration:** Added R-Port `SPM_ServiceActivationStatusNotification` so SSC derives the "DTC Allowed" flag from SPM for service-based communication (`GMSUM-7861`, `GMSUM-7879`).

### C. SBAT (Signature Bypass Authorization Ticket) V1 & V2
- **Full SBAT V2 Workflow:** Implemented the complete "Determine Signature Bypass V2" flowchart (Part A in the absence of Secure Boot, Part B in the presence of Secure Boot) (`GMSUM-9159`, `GMSUM-9539`, `GMSUM-9540`, `GMSUM-9625`).
- **Dual DID Ingestion:** Support for receiving SBAT data via DID `0xF0F4` and DID `0xE0B5`, held in RAM buffer `Ssc_SBAT_Image` during processing before committing to NvM (`GMSUM-9155`, `GMSUM-9158`, `GMSUM-9470`).
- **Signer Verification & Cryptography:** RSA-2048 PKCS v1.5 and Ed25519 EdDSA signature verification via CSM, certificate extraction, and root signature verification via `SetHWIO_e_SP_RegionInfo` (`GMSUM-9407`, `GMSUM-9425`, `GMSUM-10230`).
- **Independent NvM Storage:** Reorganized `SBATV2Flags` into separate NvM blocks for Additional Authentication and Back Office Counter Valid flags (`GMSUM-8860`).
- **GHSM (Green Hills Security Module) Integration:** Added checks for GHS library initialization when Secure Boot is supported (`GMSUM-9697`, `GMSUM-9724`, `GMSUM-10761`).
- **Configurability:** Added explicit "NO SBAT" configuration support for ECUs without security peripherals (`GMSUM-9498`).

### D. Key Provisioning & Regional Key Management (APSRKP)
- **Redundant CysInfoBlocks:** Flash-based reading of two redundant blocks at `0x00002000` (Primary) and `0x00004000` (Backup) to retrieve Region ID, ECU ID, and Root Public Key hashes (`CYS2407`).
- **Key Slots Scalability:** Parameter `SscNumberOfKeyslotSupport` expanded to support up to 255 key slots (`GMSUM-8505`).
- **Bulk SHE Key Load FSM:** Added Bulk SHE Key Load Finite State Machine to commit multiple SHE keys in a single operation (`GMSUM-9853`, `GMSUM-9546`).
- **Routine Control Realignment:**
  - **RID `0x03D9` (Bulk SHE Key Load):** Made **mandatory** for any number of key slots if IVMAS is enabled; converted to asynchronous execution (`GMSUM-10528`, `GMSUM-9994`).
  - **RID `0x0200` (Legacy Single Key Provisioning):** Made **optional**; only generated if explicitly configured and `< 50` key slots (`GMSUM-10528`, `GMSUM-8512`).
  - **RID `0x0272`:** Updated for asynchronous execution (`GMSUM-9993`).
  - **RID `0x0613` (formerly `0x5F7`):** APSRKP Root Public Key Update (`GMSUM-8513`).
  - **RID `0x0614` (formerly `0x5F8`):** Back-office security counter management; now dependent on SBAT V2 instead of standalone APSRKP (`GMSUM-8514`, `GMSUM-8783`).
  - **Counter Resets:** RIDs `0x03D9`, `0x0200`, and `0x0272` now atomically reset tentative, temporary, and active counters upon completion (`GMSUM-9136`).
- **MAC Suspension During Key Provisioning:** Added `Csm_CustomSync` calls before and after provisioning to prevent concurrent MAC generation/verification during key updates (`GMSUM-10255`).
- **Completion Notification:** Added P-Port `SSC_KeyProvisioned` to notify other SW-Cs upon successful key provisioning (`GMSUM-10536`).

### E. DIDs, DTCs & Diagnostic Security
- **Renamed DIDs & DTCs:**
  - Port `U3000_56` renamed to **`U19A3_57`** (reported when no valid `CsmJobId` is found) (`GMSUM-8473`, `GMSUM-8497`).
  - DID `0x198C` renamed to **`0x198C_54`** (`GMSUM-8324`).
  - DID `0x198D` renamed to **`0x198C_8A`** (adds support for reading Vehicle Region via service-based comms) (`GMSUM-8321`, `GMSUM-9518`).
  - DID `0x1960` renamed to **`0x19A3_54`** (`GMSUM-8471`).
- **New DIDs & Diagnostics:**
  - Added **DID `0xE010`** per `SDV-6001` (`GMSUM-9552`).
  - **DID `0xE0B4`** supported across all ECUs via parameter `SscE0B4_APSRKPS` (`GMSUM-8504`).
  - Added **RMEC (Read Memory Enable Counter)** support for `CYS4008` secure diagnostics (`GMSUM-9551`).
  - New **DTC `U198C 49`** (forwards Keys Provisioned flag changes to SSFM) (`GMSUM-9152`).
  - Updated **DTC `U198C 54`** (configurable periodicity, test criteria updated) (`GMSUM-9520`).
  - Renamed port interface `SSC_DIAG_GetMEC` to **`DIAG_GetMEC`** (`GMSUM-9009`).

### F. XCP Services & Functionality (SDV-6020)
- Added module **`Sum_Ssc_XcpHandling`** (`.c` and `.h` templates) to handle activation/deactivation and security verification of XCP connections per `SDV-6020` (`GMSUM-10351`).

### G. 100% Template-Generated Implementation & RTA-CAR 12.3 Migration
- Unlike other SUM modules with static `.c` files, SSC's implementation in `sum_ssc` is **100% generated from Xpand templates (`.xpt`)**:
  - `Sum_Ssc_Main_c.xpt`, `Sum_Ssc_MsgProc_c.xpt`, `Sum_Ssc_FreshnessValueManager_c.xpt`, `Sum_Ssc_SBAT_Validation_c.xpt`, `Sum_Ssc_KeyProvisioning_c.xpt`, `Sum_Ssc_APSRKP_Support_c.xpt`, `Sum_Ssc_EcuUnlock_c.xpt`, `Sum_Ssc_XcpHandling_c.xpt`, `Sum_Ssc_Counters_c.xpt`, `Sum_Ssc_Csm_c.xpt`, etc.
- Migration to RTA-CAR 12.3.x (`AUTOSAR_Platform` types instead of `AUTOSAR_PlatformTypes`).

---

## 4. Current Gaps in the `TrainingSUM` Repository

1. **Missing Module Root Directory:**
   - In `TrainingSUM`, 9 modules (`DIAG`, `LNM`, `PNC`, `SOH`, `spm`, `SrvcMgr`, `SSFM`, `Susd`, `TCS`) have full directory structures (`20_Design`, `20_Implementation`, user guides).
   - **`SSC` currently has no folder at the root of `TrainingSUM`.**
2. **`Modules/SSC_Training_Documentation.html` Inconsistencies:**
   - Missing SDV-6020 XCP security integration section.
   - Outdated key provisioning routine description (RID `0x03D9` is not marked as mandatory; RID `0x0200` is not marked as optional).
   - Missing `Csm_CustomSync` MAC suspension handling during key provisioning.
   - Missing startup counter rollback explanation.
   - Specification references need updating from `GB8002_167` to `SDV-8002` (`27.27.185.0p0` / `27.27.205` / `29.29.215`), `CYS5402 27.27.184.1p0`, `SDV-6020`, etc.
3. **Architecture Diagrams & ParamDef Guide Alignment:**
   - `Modules/SUM_Architecture.html` and `Modules/SUM_SWC_Diagrams.html` require updated SSC ports (`IF_SUM_SSC_IVMAS`, `SPM_ServiceActivationStatusNotification`, `SecOC_VerifyStatusConfiguration`, `DIAG_GetMEC`, `SSC_KeyProvisioned`, `U19A3_57`).
   - `Modules/SUM_ParamDef_Guide.html` requires latest SSC containers (`SscSBAT`, `SscNumberOfKeyslotSupport` up to 255, `AuthenticationId`, `SscE0B4_APSRKPS`, `SscImproperShutdownIncrement`).

---

## 5. Four-Phase Update Action Plan

### Phase 1: Establish the `SSC/` Module Directory in `TrainingSUM`
Integrate the engineering baseline from `C:\Workspace\Local_repo\rta-sum_integrationplatform\implementation\Config\RTACAR_SDV_MCU1\RTA_SUM\sum_ssc` into `TrainingSUM\SSC\` to match repository conventions:
1. **`SSC/20_Design/`:**
   - Copy LaTeX design sources (`RTA-SUM_SSC_Design_Document.tex`, `config.py`, `build_design_document.bat`, `chapters/`, `tables/`, `images/`, `diagrams/`).
2. **`SSC/20_Implementation/`:**
   - `scripts/paramdef/`: `Sum_Ssc_EcucParamDef.arxml`.
   - `scripts/templates/`: All oAW workflows, `.chk` validation rules, and `.xpt` code generation templates.
   - `api/` & `src/`: Copy the generated C code and public headers from `30_Generation\RTA-CAR_SSC_Project\src\sum\` (`Sum_Ssc.h`, `Sum_Ssc_Main.c`, `Sum_Ssc_SBAT_Validation.c`, `Sum_Ssc_XcpHandling.c`, etc.) so the module has ready-to-inspect reference C source like DIAG, LNM, and SUSD.
3. **`SSC/60_User_Guide/`:**
   - Copy LaTeX user guide sources (`SUM_SSC_User_Guide.tex`, `config.py`, `build_user_guide.bat`, `chapters/`, `tables/`, `images/`).

### Phase 2: Update `Modules/SSC_Training_Documentation.html`
Update the interactive HTML training guide to reflect the latest SDV-8002 / RTA-SUM 8.0.1_Pr38 / 8.0.2 baseline:
1. **Add Section on XCP Security Integration (`SDV-6020`):** Explain `Sum_Ssc_XcpHandling`, activation/deactivation criteria, and connection authorization.
2. **Update Key Provisioning & APSRKP:**
   - Update RID table: document RID `0x03D9` as mandatory for IVMAS, RID `0x0200` as optional/legacy, RID `0x0272` as asynchronous, and RIDs `0x0613`/`0x0614`.
   - Add explanation of `Csm_CustomSync` MAC suspension during key provisioning.
   - Add `SSC_KeyProvisioned` notification interface.
3. **Update SecOC & FVM Section:**
   - Document startup counter rollback behavior.
   - Detail the `Ssc_TxMsg_Increment_Counter_State` race condition prevention mechanism.
   - Detail `IF_SUM_SSC_IVMAS` and `SPM_ServiceActivationStatusNotification` interactions.
4. **Update DIDs & DTCs:**
   - Detail DID `0xE010`, DID `0xE0B4` configuration via `SscE0B4_APSRKPS`, DTC `U198C 49`, and DTC `U198C 54`.
5. **Update Specification References:**
   - Update references table to list `SDV-8002` (`27.27.185.0p0` / `27.27.205` / `29.29.215`), `CYS5402` (`27.27.184.1p0`), `CYS4001` (`27.27.171`), `CYS2407` (`27.27.179`), `CYS4008` (`27.27.179`), and `SDV-6020`.

### Phase 3: Cross-Module Training Synchronization
1. **`Modules/SUM_Architecture.html`:**
   - Update SSC box description and SVG connection list to include `IF_SUM_SSC_IVMAS`, `SPM_ServiceActivationStatusNotification`, `SecOC_VerifyStatusConfiguration`, and `DIAG_GetMEC`.
2. **`Modules/SUM_SWC_Diagrams.html`:**
   - Ensure SSC component diagram details new runnables (e.g., `Runnable_SSC_ServiceActivationStatusReceived`, XCP runnables, async RID handlers) and latest port names.
3. **`Modules/SUM_ParamDef_Guide.html`:**
   - Update SSC parameter tree with `SscSBAT`, `AuthenticationId`, `SscNumberOfKeyslotSupport` (up to 255), `SscE0B4_APSRKPS`, and `SscImproperShutdownIncrement`.

### Phase 4: Portal & Repository Context (`SUM_Training.html` & `GEMINI.md`)
1. **`SUM_Training.html`:** Synchronize sidebar sections for SSC with newly added chapters (e.g. XCP, updated RID workflows).
2. **`GEMINI.md`:** Update module tables and file tree to document the newly added `SSC/` module directory.

---

## 6. Execution Status & Implementation Log

| Phase | Description | Status | Verification & Deliverables |
|:---|:---|:---|:---|
| **Phase 1** | Establish `SSC/` Module Directory | **COMPLETED** | Created `SSC/20_Design`, `SSC/20_Implementation` (`api/`, `src/`, `scripts/paramdef/`, `scripts/templates/`), and `SSC/60_User_Guide` populated from `sum_ssc`. Added reference C implementations (`Sum_Ssc_Main.c`, `Sum_Ssc_XcpHandling.c`, etc.). |
| **Phase 2** | Update `Modules/SSC_Training_Documentation.html` | **COMPLETED** | Added Feature 20 (XCP Security / SDV-6020), updated Key Provisioning RID table (0x03D9 mandatory, 0x0200 optional, `Csm_CustomSync`), added SecOC 5-byte FV, counter race condition guards, startup counter rollback, corrected ParamDef tree to true SSC containers, and fixed `RUNNABLE_DB`. |
| **Phase 3** | Cross-Module Synchronization | **COMPLETED** | Updated `SUM_Architecture.html` (ports `IF_SUM_SSC_IVMAS`, `SPM_ServiceActivationStatusNotification`, `DIAG_GetMEC`, `SSC_KeyProvisioned`, `Csm_CustomSync`), updated `SUM_SWC_Diagrams.html` with new runnables/ports, and integrated `mod-ssc` with 10-module tree into `SUM_ParamDef_Guide.html`. |
| **Phase 4** | Portal & Repository Context | **COMPLETED** | Added `F20: XCP Security` and `SSC ParamDef` links in `SUM_Training.html` sidebar; updated `GEMINI.md` directory trees and module mapping. |

---

## 7. Key Source File Locations

- **Reference Master Specifications:**
  - Older baseline: `C:\Workspace\00_Master_Specification\VIP26\GB8002_AUTOSAR_Standard_Utility_Modules_Specification_167.pdf`
  - SDV 2.0 PI25–PI26 baselines: `C:\Workspace\00_Master_Specification\SDV2.0\`
    - `PI26.2\SDV-8002_AUTOSAR_Standard_Utility_Modules_Specification_27.27.205.pdf`
    - `PI26.4\SDV-8002_AUTOSAR_Standard_Utility_Modules_Specification_29.29.215.pdf`
- **Implementation & Source Repository:**
  - `C:\Workspace\Local_repo\rta-sum_integrationplatform\implementation\Config\RTACAR_SDV_MCU1\RTA_SUM\sum_ssc`
  - Requirements & Sphinx-Needs: `10_Documents\10_Requirements\source\index.rst`
  - LaTeX Design Document: `10_Documents\20_Design\`
  - Release Notes & Change History: `10_Documents\50_Release\Release_Notes\`
  - User Guide: `10_Documents\60_User_Guide\`
  - Generator Templates: `20_Implementation\scripts\templates\`
  - Reference Generated C Code: `30_Generation\RTA-CAR_SSC_Project\src\sum\`
