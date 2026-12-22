#include "main/_main.h"
#include "tim.h"
#include "adc.h"
#include "HY_MOD/main/tim.h"
#include "HY_MOD/motor/basic.h"

#define MOTOR_ADC_I_IIR_FC  3000.0f // 電流: 100Hz 電頻率約落後 1.9°
#define MOTOR_ADC_V_IIR_FC  2000.0f // 電壓: 200Hz 電頻率約落後 5.7°
#define MOTOR_BEMF_LPF_FC   150.0f  // BEMF LPF 截止 (Hz), 約額定電頻率; 落後於 vec_ctrl_bemf() 以 atan(ωe/wc) 補償

MotorParam motor_h = {
    .system.const_h = {
        .model = &MOTOR_MODEL,
        .PWM_htimx          = &htim1,
        .PWM_tim_clk        = &tim_clk_APB2,
        .PWM_u = {
            // .pwm_gpio = { .GPIOx = GPIOA, .Pin = GPIO_PIN_8  },
            .pwmn_gpio = { .GPIOx = GPIOB, .Pin = GPIO_PIN_13 },
            .pwm_ch = TIM_CHANNEL_1,
            .pwmn_mode = {
                .MODEx = GPIO_MODER_MODE13,
                .MODEx_0 = GPIO_MODER_MODE13_0,
                .MODEx_1 = GPIO_MODER_MODE13_1,
            },
        },
        .PWM_v = {
            // .pwm_gpio = { .GPIOx = GPIOA, .Pin = GPIO_PIN_9  },
            .pwmn_gpio = { .GPIOx = GPIOB, .Pin = GPIO_PIN_14 },
            .pwm_ch = TIM_CHANNEL_2,
            .pwmn_mode = {
                .MODEx = GPIO_MODER_MODE14,
                .MODEx_0 = GPIO_MODER_MODE14_0,
                .MODEx_1 = GPIO_MODER_MODE14_1,
            },
        },
        .PWM_w = {
            // .pwm_gpio = { .GPIOx = GPIOA, .Pin = GPIO_PIN_10 },
            .pwmn_gpio = { .GPIOx = GPIOB, .Pin = GPIO_PIN_15 },
            .pwm_ch = TIM_CHANNEL_3,
            .pwmn_mode = {
                .MODEx = GPIO_MODER_MODE15,
                .MODEx_0 = GPIO_MODER_MODE15_0,
                .MODEx_1 = GPIO_MODER_MODE15_1,
            },
        },
        .PWM_mid_ch = TIM_CHANNEL_4,

        .Hall_htimx     = &htim2,
        .Hall_tim_clk   = &tim_clk_APB1,
        .Hall_a = {
            // .tim_ch = TIM_CHANNEL_1,
            .gpio = { .GPIOx = GPIOA, .Pin = GPIO_PIN_0  },
        },
        .Hall_b = {
            // .tim_ch = TIM_CHANNEL_2,
            .gpio = { .GPIOx = GPIOA, .Pin = GPIO_PIN_1  },
        },
        .Hall_c = {
            // .tim_ch = TIM_CHANNEL_3,
            .gpio = { .GPIOx = GPIOB, .Pin = GPIO_PIN_10 },
        },
        .Hall_tim_val_ch = TIM_CHANNEL_1,
        .Hall_Active_ch = HAL_TIM_ACTIVE_CHANNEL_1,
    },
    .rotor = {
        .tim_ar = 170000000,
    },
    .speed.save_stop_omega = 1.0f,
    // Yellow Green Blue (42BLF01)
    .adc = {
        .u_cur.adc = {
            .model = &adc_I_amc3302_R1m2,
            // ADC1 CH14 PB11 0.097
            .basic.const_h = {
                .hadcx = &hadc1,
                .rankx = ADC_INJECTED_RANK_1,
            },
        },
        .v_cur.adc = {
            .model = &adc_I_amc3302_R1m2,
            // ADC2 CH12 PB2
            .basic.const_h = {
                .hadcx = &hadc2,
                .rankx = ADC_INJECTED_RANK_1,
            },
        },
        .w_cur.adc = {
            .model = &adc_I_amc3302_R1m2,
            // ADC1 CH12 PB1
            .basic.const_h = {
                .hadcx = &hadc1,
                .rankx = ADC_INJECTED_RANK_2,
            },
        },
        .u_vol.adc = {
            .model = &adc_V_R_36to3V3,
            // ADC2 CH3 PA6
            .basic.const_h = {
                .hadcx = &hadc2,
                .rankx = ADC_INJECTED_RANK_2,
            },
        },
        .v_vol.adc = {
            .model = &adc_V_R_36to3V3,
            // ADC1 CH11 PB12
            .basic.const_h = {
                .hadcx = &hadc1,
                .rankx = ADC_INJECTED_RANK_3,
            },
        },
        .w_vol.adc = {
            .model = &adc_V_R_36to3V3,
            // ADC2 CH4 PA7
            .basic.const_h = {
                .hadcx = &hadc2,
                .rankx = ADC_INJECTED_RANK_3,
            },
        },
        // 一階 IIR 低通截止頻率 (Hz), 0 = 不濾波, 取樣率 = PWM 中斷頻率
        // 相位落後 = atan(f / fc): 電流需遠高於電流環頻寬, 電壓過零點會延後
        .u_cur.iir_fc = MOTOR_ADC_I_IIR_FC,
        .v_cur.iir_fc = MOTOR_ADC_I_IIR_FC,
        .w_cur.iir_fc = MOTOR_ADC_I_IIR_FC,
        .u_vol.iir_fc = MOTOR_ADC_V_IIR_FC,
        .v_vol.iir_fc = MOTOR_ADC_V_IIR_FC,
        .w_vol.iir_fc = MOTOR_ADC_V_IIR_FC,
    },
    .deg = {
        // Setting in HY_MCU_MOD/motor/ctrl_deg.c
        // .pi_omega = {},
        .pi_current = {
            .Kp = 0.005f,
            .Ki = 0.02f,
            .max = 1.0f,
            .min = 0.0f,
        },
    },
    .foc = {
        // Setting in HY_MCU_MOD/motor/ctrl_foc.c
        // .pi_omega = {},
        // .pi_Id_h = {},
        // .pi_Iq_h = {},
        .bemf.lpf_wc = PI_MUL(2) * MOTOR_BEMF_LPF_FC,
    },
};
