/*
#include "main/config.h"
*/
#pragma once

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <float.h>
#include <string.h>

// ! SYSTEM config, Change CAREFULLY --------------------
// ! Also CHECK ALL basic.c file
#include "arm_math.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

#include "stm32g431xx.h"
#include "stm32g4xx_hal.h"

#define STM32_DEVICE
#define STM32G431RB
#define MCU_MOTOR_CTRL

#define HY_MOD_STM32_MOTOR
// #define MOTOR_FOC_SPIN_DEBUG
#define MOTOR_PI_RPM
// #define MOTOR_AUTO_SPIN
// PWM_f(20k) / (10~20) * PI_MUL(2)
#define MOTOR_I_BW_INDEX    10.0f
// 母線電壓 (V), 須與實際電源一致: 決定 V_base (電流環 Kp / BEMF 電壓模型)
#define MOTOR_VBUS          30.0f
// 零向量 T0 = T7 = (1 - m) / 2 * 50us, 須容納 ADC 取樣 1.12us + 切換餘裕 -> m <= 0.95
#define MOTOR_MAX_MODULATION_INDEX 0.95f
// SVPWM: 1 = min–max 零序注入, 0 = 扇區 + T1/T2 七段式
#define MOTOR_SVPWM_MINMAX  1
#define MOTOR_MODEL         motor_agv // motor_42BLF01
#define MOTOR_HISTORY_LEN   100
// 20kHz 50us pwm
#define TIM1_PSC        0
#define TIM1_ARR        4250 // Max: 65535
// ADC 在中點 (CNT 頂點) 前觸發: CH4 PWM1 + ADC 下降緣觸發, 上數到 ARR - DL 時觸發
// 取樣 47.5 ADC clk / 42.5MHz = 1.118us, 前移一半 0.559us * 170MHz ≈ 95 TIM1 tick
// 使第一組電流 (u / v) 取樣窗口以中點為中心
#define TIM1_ADC_TRI_DL 95
// Motor Time Calculate
#define TIM2_PSC        0
#define TIM2_ARR        UINT32_MAX // Max: 4294967295
// Fdcan Time Calculate
#define TIM16_PSC       169
#define TIM16_ARR       99 // Max: 65535
// PWM Dead Time
#define TIM_DTG_200ns   0x22
#define TIM_DTG_300ns   0x33
#define TIM_DTG_500ns   0x55
#define TIM_DTG_1us     0x95

#define HY_MOD_STM32_ADC

#define HY_MOD_STM32_FDCAN
// TDC = Data_Prescaler / (1 + Data_Time_Seg1)
#define MY_FDCAN_TDCR 26
#define FDCAN_TX_FIFO_SIZE 3
// #define ENABLE_CON_PKT_TEST
#include "HY_MOD/cmds.h"
#define FDCAN_FIFO0_FILTER0_ID_MIN  0x148
#define FDCAN_FIFO0_FILTER0_ID_MAX  0x14F
#define FDCAN_FIFO1_FILTER0_ID_MIN  0x140
#define FDCAN_FIFO1_FILTER0_ID_MAX  0x147
// #define FDCAN_FIFO1_FILTER0_ID_MIN  0x000
// #define FDCAN_FIFO1_FILTER0_ID_MAX  0x7FF
#define MOTOR_LEFT
#ifdef MOTOR_LEFT
// 739
#define CAN_ID_WHEEL_RET        CAN_ID_WHEEL_LEFT_RET
#define CAN_ID_WHEEL_SET_RPM    CAN_ID_WHEEL_LEFT_SET_RPM
#else
// 734
#define CAN_ID_WHEEL_RET        CAN_ID_WHEEL_RIGHT_RET
#define CAN_ID_WHEEL_SET_RPM    CAN_ID_WHEEL_RIGHT_SET_RPM
#endif
#define FDCAN_STD_FILTER_NBR    0
#define FDCAN_EXT_FILTER_NBR    2
// #define FDCAN_RX0_NBR           16
// #define FDCAN_RX1_NBR           16
// #define FDCAN_RX_BUF_NBR        0
// #define FDCAN_TX_BUF_NBR        4
// #define FDCAN_TX_FIFO_NBR       16
// #define FDCAN_TX_EVT_NBR        (FDCAN_TX_BUF_NBR+FDCAN_TX_FIFO_NBR)
#define FDCAN_PKT_LEN           64
#define FDCAN_TRSM_BUF_CAP      16
#define FDCAN_RECV_BUF_CAP      16
#define FDCAN_MOTOR_BUF_CAP     4   // 馬達回報封包 (需為 2 的冪次)

// ! Also CHECK ALL basic.c file
// ! SYSTEM config END ------------------------------
