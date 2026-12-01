// uKick2032 by Bass Estrada
//stc8g1k17 dip 16 pin microcontroller (STCmicro) + xs9871 red amplifier board + cr2032 battery as a power source 
// my portfolio www.linktr.ee/bassestrada
//contact: tornadonoise@gmail.com
//Author: Gregoriy Igorevich Fadeev
//uKick.ihx - sdcc compiled firmware file to flash the stc8g1k17 chip directly.

#include <stdint.h>

__sfr __at (0x87) PCON;
__sfr __at (0x88) TCON;
__sbit __at (0x88) IT0;

__sfr __at (0x90) P1;
__sfr __at (0x91) P1M1;
__sfr __at (0x92) P1M0;

__sfr __at (0xA2) P_SW1;

__sfr __at (0xA8) IE;
__sbit __at (0xA8) EX0;
__sbit __at (0xAF) EA;

__sfr __at (0xB0) P3;
__sfr __at (0xB1) P3M1;
__sfr __at (0xB2) P3M0;
__sbit __at (0xB2) BTN_PIN;   // Нога 12 (DIP-16): Кнопка на GND
__sbit __at (0xB5) PWM_PIN;   // Нога 15 (DIP-16): kick sound OUTput pin (Выход звука) -> RC-фильтр -> IN
__sbit __at (0xB6) MUTE_PIN;  // Нога 16 (DIP-16): pin MUTE (1 = сон 3 мкА, 0 = sound) mute enable control pin on xs9871 amplifier

__sfr __at (0xC8) P5;
__sfr __at (0xC9) P5M1;
__sfr __at (0xCA) P5M0;

__sfr __at (0xD8) CCON;
__sbit __at (0xDE) CR;
__sfr __at (0xD9) CMOD;
__sfr __at (0xDA) CCAPM0;
__sfr __at (0xE9) CL;
__sfr __at (0xEA) CCAP0L;
__sfr __at (0xF2) PCA_PWM0;
__sfr __at (0xF9) CH;
__sfr __at (0xFA) CCAP0H;

// 64 точки волны бочки со стартовым щелчком ~1.5 кГц
__code const uint8_t kick_wave[] = {
    128, 165, 215, 175, 240, 195, 252, 225,
    218, 227, 234, 241, 246, 250, 253, 255,
    255, 255, 253, 250, 246, 241, 234, 227,
    218, 209, 199, 188, 177, 165, 153, 140,
    128, 115, 102,  90,  78,  67,  56,  46,
     37,  28,  21,  14,   9,   5,   2,   0,
      0,   0,   2,   5,   9,  14,  21,  28,
     37,  46,  56,  67,  78,  90, 102, 115
};

void int0_isr(void) __interrupt (0) {
}

// Калибровано под заводские 11.0592 МГц (stc8prog) -> 1 цикл = 62.5 мкс (16 кГц)
void delay_sample(void) {
    uint8_t i = 86;
    while (--i);
}

void pwm_start(void) {
    P_SW1 = (P_SW1 & 0xCF) | 0x10; // CCP0 (PWM) на P3.5
    CCON = 0x00;
    CMOD = 0x08;                   // SysClk (11.0592 МГц -> ШИМ ~43.2 кГц)
    CL = 0x00;
    CH = 0x00;
    CCAPM0 = 0x42;                 // 8-битный ШИМ
    PCA_PWM0 = 0x00;
    CCAP0L = 128;
    CCAP0H = 128;
    CR = 1;
}

void pwm_stop(void) {
    CR = 0;
    CCAPM0 = 0x00;
    PWM_PIN = 0;                   // Жёстко в 0 В (ноль утечки через RC-фильтр)
}

void play_kick(void) {
    uint16_t phase = 0;
    uint16_t freq_step = 720;      // Старт ~175 Гц
    uint8_t env = 255;             // Амплитуда 100% -> 0%
    uint16_t sample_cnt;
    uint8_t idx, raw, out_pwm;

    MUTE_PIN = 0;                  // 0V ON — будим усилитель XS9871!

    // Ждем ~160 мс (640 * 62.5 мкс) полного выхода усилителя XS9871 из сна
    for (sample_cnt = 0; sample_cnt < 2560; sample_cnt++) {
        delay_sample();
    }

    pwm_start();                   // Включаем ШИМ строго в момент готовности усилителя

    // 2800 сэмплов (~175 мс плотного удара бочки)
    for (sample_cnt = 0; sample_cnt < 2800; sample_cnt++) {
        idx = (phase >> 10) & 0x3F;
        raw = kick_wave[idx];

        if (sample_cnt > 110 && idx < 8) {
            raw = 128 + (idx * 13);
        }

        out_pwm = 128 + (((int16_t)(raw - 128) * (int16_t)env) >> 8);
        CCAP0H = out_pwm;

        phase += freq_step;

        if ((sample_cnt & 0x0F) == 0) {
            if (freq_step > 215) freq_step -= 10;
            if (env > 1) env -= 2;
            else env = 0;
        }

        delay_sample();
    }

    pwm_stop();
    MUTE_PIN = 1;                  // VCC OFF — усыпляем усилитель (3 мкА)!
}

void main(void) {
    P1 = 0xFF; P1M0 = 0x00; P1M1 = 0x00;
    P5 = 0xFF; P5M0 = 0x00; P5M1 = 0x00;

    // P3.2 (кнопка) = 1 (подтяжка), P3.5 (PWM) = 0, P3.6 (MUTE) = 1 (СОН усилителя!)
    P3 = 0xDF;                     // Биты 5 в 0, бит 6 (MUTE) в 1!
    P3M0 = 0x60;                   // P3.5 и P3.6 в режиме Push-Pull
    P3M1 = 0x00;

    IT0 = 1;
    EX0 = 1;
    EA = 1;

    while (1) {
        PCON = 0x02;               // Глубокий сон Power-Down (~2-3 мкА)
        __asm
            nop
            nop
            nop
        __endasm;

        play_kick();

        while (BTN_PIN == 0);
        for (uint8_t d = 0; d < 240; d++) delay_sample();
    }
}
