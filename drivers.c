/*******************************************************************************
  驱动实现 - 基于PSoC 5LP硬件
 *******************************************************************************
*/
#include "project.h"
#include "drivers.h"
#include "config.h"

/* ===== LED PWM 驱动实现 ===== */
void LED_SetBrightness(uint8_t led_id, uint8_t brightness)
{
    /* 将亮度值映射到PWM占空比 */
    uint16_t pwm_value = (brightness * 255) / 255;

    switch(led_id)
    {
        case 1:
            /* LED1 PWM控制 - 假设使用PWM_1 */
            PWM_1_WriteCompare(pwm_value);
            break;
        case 2:
            /* LED2 PWM控制 - 假设使用PWM_2 */
            PWM_2_WriteCompare(pwm_value);
            break;
        case 3:
            /* LED3 PWM控制 - 假设使用PWM_3 */
            PWM_3_WriteCompare(pwm_value);
            break;
        case 4:
            /* LED4 PWM控制 - 假设使用PWM_4 */
            PWM_4_WriteCompare(pwm_value);
            break;
        default:
            break;
    }
}

void LED_On(uint8_t led_id)
{
    LED_SetBrightness(led_id, 255);
}

void LED_Off(uint8_t led_id)
{
    LED_SetBrightness(led_id, 0);
}

/* ===== ADC 驱动实现 ===== */
uint16_t ADC_ReadPotentiometer(void)
{
    /* 启动ADC转换 */
    ADC_1_StartConvert();
    
    /* 等待转换完成 */
    while(!ADC_1_IsEndConversion(ADC_1_RETURN_STATUS));
    
    /* 返回转换结果 (0-4095，映射为0-255) */
    uint16_t adc_result = ADC_1_GetResult16();
    return (adc_result >> 4);  /* 12位转8位 */
}

/* ===== 按键驱动实现 ===== */
static uint8_t button_state[5] = {0};  /* 按键状态缓冲 */

uint8_t Button_IsPressed(uint8_t button_id)
{
    uint8_t pin_level = 0;

    switch(button_id)
    {
        case BUTTON_SW2:
            pin_level = SW2_Read();
            break;
        case BUTTON_SW3:
            pin_level = SW3_Read();
            break;
        case BUTTON_CSB1:
            /* 电容按键 - 需要通过CapSense API读取 */
            pin_level = CapSense_1_GetButtonState(0);
            break;
        case BUTTON_CSB2:
            pin_level = CapSense_1_GetButtonState(1);
            break;
        default:
            return 0;
    }

    return pin_level;
}

/* ===== 旋转编码器驱动实现 ===== */
static int8_t encoder_delta = 0;

int8_t Encoder_GetDelta(void)
{
    /* 读取编码器状态 */
    uint8_t encoder_state = Encoder_Read();  /* 假设硬件提供 */
    
    /* 简单的编码器处理（需要根据实际硬件调整） */
    static uint8_t last_state = 0;
    int8_t delta = 0;

    if(encoder_state != last_state)
    {
        if(encoder_state > last_state)
            delta = 1;
        else
            delta = -1;
        last_state = encoder_state;
    }

    return delta;
}

void Encoder_Reset(void)
{
    encoder_delta = 0;
}

/* ===== 电容感应滑条驱动实现 ===== */
static uint8_t slider_last_pos = 0;
static uint8_t flick_detected = 0;
static int8_t flick_direction = 0;

uint8_t Slider_GetPosition(void)
{
    /* 读取电容滑条位置 */
    uint8_t position = CapSense_1_GetSliderPos(0);  /* 返回0-255 */
    return (position * 100) / 255;  /* 转换为0-100 */
}

uint8_t Slider_IsFlicking(void)
{
    uint8_t current_pos = Slider_GetPosition();
    uint8_t pos_delta = (current_pos > slider_last_pos) ? 
                        (current_pos - slider_last_pos) : 
                        (slider_last_pos - current_pos);

    /* 检测快速移动（flick） */
    if(pos_delta > SLIDER_FLICK_THRESHOLD)
    {
        flick_detected = 1;
        flick_direction = (current_pos > slider_last_pos) ? 1 : -1;
    }
    else
    {
        flick_detected = 0;
    }

    slider_last_pos = current_pos;
    return flick_detected;
}

int8_t Slider_GetFlickDirection(void)
{
    return flick_direction;
}

/* ===== LCD 驱动实现 ===== */
void LCD_Init(void)
{
    /* 初始化LCD显示 */
    LCD_Start();
    LCD_ClearDisplay();
    LCD_PrintString("PSoC5LP LED Ctrl");
}

void LCD_DisplayLED_Status(
    uint8_t led1_brightness,
    uint8_t led2_brightness,
    uint8_t led3_brightness,
    uint8_t led4_brightness,
    uint16_t gesture_param)
{
    char buf[32];

    LCD_ClearDisplay();

    /* 第一行：LED1-2 */
    sprintf(buf, "L1:%3d L2:%3d", led1_brightness, led2_brightness);
    LCD_PrintString(buf);

    /* 第二行：LED3-4 */
    sprintf(buf, "L3:%3d L4:%3d", led3_brightness, led4_brightness);
    LCD_PrintString(buf);

    /* 第三行：手势参数 */
    sprintf(buf, "Gesture:%5d", gesture_param);
    LCD_PrintString(buf);
}

/* ===== 驱动初始化 ===== */
void Drivers_Init(void)
{
    /* 初始化PWM */
    PWM_1_Start();
    PWM_2_Start();
    PWM_3_Start();
    PWM_4_Start();

    /* 初始化ADC */
    ADC_1_Start();

    /* 初始化CapSense */
    CapSense_1_Start();

    /* 初始化LCD */
    LCD_Init();

    /* 设置默认亮度 */
    LED_SetBrightness(1, LED_DEFAULT_BRIGHTNESS);
    LED_SetBrightness(2, LED_DEFAULT_BRIGHTNESS);
    LED_SetBrightness(3, LED_DEFAULT_BRIGHTNESS);
    LED_SetBrightness(4, LED_DEFAULT_BRIGHTNESS);
}

/* [] END OF FILE */
