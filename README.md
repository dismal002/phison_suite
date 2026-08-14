# Phison Suite & Write-Protect Unlocker for Linux

[ [English](#english) | [繁體中文](#繁體中文-traditional-chinese) ]

---

## English

### ⚠️ Disclaimer & Risk Warning
> **IMPORTANT NOTICE:**  
> This software is currently in an **early development stage** and is **untested**. It performs low-level SCSI hardware interactions and firmware operations on USB flash memory controllers.  
> **USE AT YOUR OWN RISK.** The developers accept no responsibility or liability for hardware damage, data loss, bricked flash drives, or any other consequences resulting from the use of these tools.

---

### Overview
`phison_suite` is a native Linux command-line and TUI application suite for Phison USB flash drive diagnostics, INI configuration editing, NAND sorting, and MPALL firmware flashing. It ports legacy Windows-based Phison manufacturing tools to POSIX/Linux environments without Win32 dependencies.

The repository includes two main tools:
1. **`phison_suite`**: An integrated factory suite for controller detection, configuration management, NAND sorting, and low-level firmware flashing.
2. **`phison_wp_unlocker`**: A standalone utility for querying and toggling drive write-protection status.

---

### Features

#### 1. Phison Suite (`phison_suite`)
* **`scan` / `getinfo`**: Query connected SCSI/USB drive status, Phison controller model (e.g., PS2251-07, PS2251-67), flash ID, and firmware metadata.
* **`edit` / `param`**: Read, edit, generate, and validate Phison MPALL INI configuration files.
* **`sort` / `pretest`**: Execute NAND flash pretesting, bad block scanning, and BIN classification.
* **`flash` / `mpall`**: Perform low-level ISP burner loading and firmware programming to Phison controllers via SCSI pass-through (`SG_IO`).
* **`auto` / `run`**: Run the complete automated factory flashing pipeline with controller safety checks.
* **`menu` / `tui`**: Interactive terminal UI for operator convenience.
* **Generation Safeguard Engine**: Enforces strict compatibility checks between hardware controller generations and firmware/burners to prevent cross-flashing incompatible code.

#### 2. Phison Write-Protect Unlocker (`phison_wp_unlocker`)
* Direct SCSI pass-through (`SG_IO`) interface to query and modify Phison hardware write-protect register states.
* **Status Query**: Check whether write-protection is enabled or disabled.
* **Unlock / Lock**: Clear (`OFF`) or set (`ON`) write-protection.

---

### Building & Usage

#### Prerequisites
* Linux Operating System
* GCC or Clang compiler
* GNU Make
* Root / `sudo` access (required for raw SCSI `SG_IO` ioctl operations on device nodes like `/dev/sdX` or `/dev/sgX`)

#### Compilation
Build all utilities:
```bash
make
```

This compiles:
* `phison_suite/phison_suite`
* `unlocker/phison_wp_unlocker`

#### Usage Examples

**Drive Scan & Diagnostic:**
```bash
sudo ./phison_suite/phison_suite getinfo --scan
```

**INI Parameter Validation:**
```bash
./phison_suite/phison_suite edit --ini ./MP_PS2251-07.ini --validate
```

**Interactive Terminal UI:**
```bash
sudo ./phison_suite/phison_suite menu
```

**Firmware Flashing:**
```bash
sudo ./phison_suite/phison_suite flash --ini ./MP_PS2251-07.ini --device /dev/sg1
```

**Write-Protect Unlocker:**
```bash
# Query WP Status
sudo ./unlocker/phison_wp_unlocker /dev/sdb

# Disable Write Protection (Unlock)
sudo ./unlocker/phison_wp_unlocker /dev/sdb OFF

# Enable Write Protection (Lock)
sudo ./unlocker/phison_wp_unlocker /dev/sdb ON
```

---

## 繁體中文 (Traditional Chinese)

### ⚠️ 免責聲明與風險警告
> **重要事項通知：**  
> 本軟體目前處於**早期開發階段**，且**尚未經過完整測試**。本工具包含對 USB 快閃記憶體主控晶片進行底層 SCSI 通訊與韌體刷寫操作。  
> **請自行承擔使用風險（Use at your own risk）。** 開發者對於因使用本工具所導致的硬體損壞、資料遺失、隨身碟損毀（變磚）或任何其他後果，概不負責。

---

### 專案簡介
`phison_suite` 是一套專為 Linux 平台設計的群聯（Phison）USB 隨身碟診斷、INI 設定檔編輯、NAND 分級篩選（Sorting）與 MPALL 韌體刷寫工具套件。本專案將原本僅支援 Windows 的群聯量產工具轉譯並移植至原生 POSIX/Linux 環境，完全脫離 Win32 依賴。

本儲存庫包含以下兩大核心工具：
1. **`phison_suite`**：整合型量產診斷與韌體刷寫主程式（支援 CLI 命令列與 TUI 介面）。
2. **`phison_wp_unlocker`**：獨立的群聯隨身碟寫入保護（唯讀狀態）解鎖工具。

---

### 主要功能

#### 1. 群聯量產套件 (`phison_suite`)
* **`scan` / `getinfo` (裝置掃描與資訊查詢)**：查詢已連接的 SCSI/USB 裝置狀態、群聯主控型號（例如 PS2251-07, PS2251-67）、Flash ID 與韌體中繼資料。
* **`edit` / `param` (設定檔編輯器)**：讀取、編輯、驗證或生成群聯 MPALL INI 量產設定檔。
* **`sort` / `pretest` (NAND 閃存預測與分級)**：執行 Flash 預測作業、壞塊掃描與 BIN 級別分類。
* **`flash` / `mpall` (韌體刷寫)**：透過 SCSI 指令直接載入 ISP Burner 並刷寫低階 MPALL 韌體。
* **`auto` / `run` (全自動量產流程)**：執行包含主控防呆保護的一鍵自動量產作業。
* **`menu` / `tui` (終端互動選單)**：提供生產線操作員直覺的終端圖形/文字選單介面。
* **主控世代防範引擎 (Generation Safeguard Engine)**：強制檢查主控型號與韌體/Burner 的相容性，防止因刷入不相容韌體而造成硬體損壞。

#### 2. 寫入保護解鎖工具 (`phison_wp_unlocker`)
* 透過 Linux 原生 SCSI 直通介面 (`SG_IO`) 與群聯主控晶片進行底層暫存器通訊。
* **狀態查詢**：查詢目標隨身碟當前是否開啟寫入保護（唯讀狀態）。
* **保護切換**：解除保護 (`OFF`) 或開啟保護 (`ON`)。

---

### 編譯與使用說明

#### 環境需求
* Linux 作業系統
* GCC 或 Clang 編譯器
* GNU Make
* Root / `sudo` 權限（透過 SCSI `SG_IO` 通訊存取 `/dev/sdX` 或 `/dev/sgX` 裝置節點時為必需）

#### 編譯步驟
執行以下命令即可編譯所有工具：
```bash
make
```

將生成以下可執行檔：
* `phison_suite/phison_suite`
* `unlocker/phison_wp_unlocker`

#### 使用範例

**裝置掃描與診斷：**
```bash
sudo ./phison_suite/phison_suite getinfo --scan
```

**INI 量產設定檔驗證：**
```bash
./phison_suite/phison_suite edit --ini ./MP_PS2251-07.ini --validate
```

**啟動互動式選單：**
```bash
sudo ./phison_suite/phison_suite menu
```

**執行韌體刷寫：**
```bash
sudo ./phison_suite/phison_suite flash --ini ./MP_PS2251-07.ini --device /dev/sg1
```

**寫入保護解鎖工具：**
```bash
# 查詢寫入保護狀態
sudo ./unlocker/phison_wp_unlocker /dev/sdb

# 解除寫入保護（解鎖唯讀）
sudo ./unlocker/phison_wp_unlocker /dev/sdb OFF

# 開啟寫入保護（設為唯讀）
sudo ./unlocker/phison_wp_unlocker /dev/sdb ON
```
