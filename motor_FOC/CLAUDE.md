# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 專案概要

NUCLEO-G431RB (STM32G431RB, Cortex-M4F, 170 MHz) 上的 BLDC 馬達 FOC 控制韌體，跑 FreeRTOS (CMSIS-RTOS v2)，以 FDCAN 接收轉速命令並回報 RPM / Id·Iq。屬於 AGV 輪子驅動器 (左 / 右輪由 `MOTOR_LEFT` 切換)。

## 建置與燒錄

- 專案由 **STM32CubeIDE** 管理 (`.project` / `.cproject`)，周邊設定在 `motor_FOC.ioc` (CubeMX)。建置設定 `Debug` / `Release`，除錯啟動設定為 `motor_FOC.launch`。
- `Debug/makefile` 是 CubeIDE 自動產生的，可在 CubeIDE 工具鏈 (`arm-none-eabi-gcc`、`make`，系統 PATH 預設沒有) 加入 PATH 後執行 `make -C Debug all`；但新增 / 刪除原始檔後必須由 CubeIDE 重新產生 makefile。
- 沒有單元測試或 lint。驗證方式只有編譯成功與實機測試。
- 連結 CMSIS-DSP 預編譯庫 `Middlewares/ST/ARM/DSP/Lib/libarm_cortexM4lf_math.a` (`arm_math.h`)。

## 程式架構 (跨兩個 repo)

核心邏輯**不在此 repo**，而在共用模組庫 `../../HY_MCU_MOD/STM32` (另一個 git repo，VS Code workspace 中名為 `HY_MOD`)：
- `.project` 以 linked resource 把它掛成專案內的 `STM32/` 資料夾並一起編譯；include 路徑為 `STM32/Inc`，故寫 `#include "HY_MOD/motor/basic.h"`。
- 模組：`motor/` (FOC、120 度方波、Hall 轉子估測、PI、Clarke/Park/SVPWM 於 `math/`)、`fdcan/` (封包收發)、`adc/`、`main/` (tim、buffer、typedef 等共用)，另有許多此專案未啟用的模組。
- 每個模組的 `.c` 都以 `#ifdef HY_MOD_STM32_<MODULE>` 包住，**由本專案的 `Core/Inc/main/config.h` 決定啟用哪些模組**。
- 模組 `.c` 會反向 `#include "main/_main.h"`，以取得本專案的設定與 `motor_h` / `fdcan_h` 等全域實例。修改 HY_MOD 會影響其他使用它的 MCU 專案。
- 模組大量使用 `__weak` 函式 (例如 `motor_start_spin`)，本專案可覆寫以客製行為。
- `HY_MOD/motor/README.md` 有 `MotorParam` 結構樹的中文說明。

本專案自己的程式碼集中在：
- `Core/Inc/main/config.h`：**系統設定中心**。MCU / 模組啟用巨集、馬達型號 (`MOTOR_MODEL`)、母線電壓、TIM1 PWM (20 kHz, ARR 4250) / ADC 觸發延遲、死區、FDCAN filter 與 CAN ID、左右輪選擇。註解要求修改時一併檢查各模組的 `basic.c`。
- `Core/Inc/main/_main.h`：所有使用者碼的共同入口 header (先 include `config.h`，再宣告 `motor_h`、`fdcan_h`)。
- `Core/Src/main/motor.c`、`fdcan.c`：以 designated initializer 定義 `motor_h` / `fdcan_h` 實例，把硬體 (TIM 句柄、PWM/Hall/ADC 腳位、ADC 感測模型、IIR 截止頻率) 綁到 HY_MOD 的參數結構。換腳位或感測器改這裡。
- `Core/Src/main/_main.c`：
  - HAL callback 的實作，各自轉呼叫 HY_MOD 提供的 `*_CB_CALL(instance, handle)` 巨集 (巨集內以 `INSTANCE_CHK` 比對是哪個周邊)。
  - 覆寫 CubeMX 產生的 `__weak StartDefaultTask`：初始化 motor / fdcan 後以 idle 優先權迴圈執行 `fdcan_main` / `motor_main`。

### 執行時序

- `main.c` 在 `MX_*_Init()` 後呼叫 `hymod_init()` (HY_MOD 計時器時脈初始化)，再啟動 FreeRTOS。
- 即時控制都在中斷：TIM1 觸發 ADC injected 轉換 → `HAL_ADCEx_InjectedConvCpltCallback` 跑電流環 / FOC；TIM2 為 32-bit Hall 輸入捕捉 (`HAL_TIM_IC_CaptureCallback`)，其溢位即停轉保護；TIM16 為 FDCAN 週期時基。
- `HAL_TIM_PeriodElapsedCallback` 在 `main.c` 中由 CubeMX 保留給 HAL timebase，USER CODE 區轉呼叫 `HAL_TIM_PeriodElapsedCallback_OWN` (定義於 `_main.c`)。
- 使用 CORDIC 硬體加速三角函數。

## 注意事項

- CubeMX 產生的檔案 (`Core/Src/*.c`、`Core/Inc/*.h`) 只能在 `/* USER CODE BEGIN */ … /* USER CODE END */` 內修改，否則從 `.ioc` 重新產生時會被覆蓋。自訂碼優先放在 `Core/*/main/`。
- CAN ID 常數 (`CAN_ID_WHEEL_*`) 定義在 HY_MOD 的 `HY_MOD/cmds.h`，與其他節點共用。
- 程式註解以繁體中文為主。
