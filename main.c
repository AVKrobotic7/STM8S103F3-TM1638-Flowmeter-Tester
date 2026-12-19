#include "stm8s.h"

// 1. Макроси GPIO
#define STB_LOW()   GPIOD->ODR &= ~(1 << 3)
#define STB_HIGH()  GPIOD->ODR |= (1 << 3)
#define CLK_LOW()   GPIOD->ODR &= ~(1 << 2)
#define CLK_HIGH()  GPIOD->ODR |= (1 << 2)

#define DIO_LOW()   GPIOC->ODR &= ~(1 << 3)
#define DIO_HIGH()  GPIOC->ODR |= (1 << 3)
#define DIO_READ()  (GPIOC->IDR & (1 << 3))

// Налаштування DIO на вхід або вихід для читання кнопок
#define DIO_INPUT()  GPIOC->DDR &= ~(1 << 3)
#define DIO_OUTPUT() GPIOC->DDR |= (1 << 3)

// Макрос для читання імпульсів на PC6
#define PULSE_PIN_READ() (GPIOC->IDR & (1 << 6))

const uint8_t num_map[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
const uint8_t text_map[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x77, 0x3E, 0x76, 0x50, 0x3F, 0x7C, 0x3F, 0x78, 0x06, 0x39, 0x6D, // AVHROB0tiCS
    0x00, 0x3D, 0x79, 0x37, 0x77, 0x00, 0x5B, 0x3F, 0x5B, 0x7D,       // GENA 2026
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// --- Базові функції TM1638 ---
void tm1638_shift_out(uint8_t data) {
    uint8_t j;
    for (j = 0; j < 8; j++) {
        CLK_LOW();
        if (data & 0x01) DIO_HIGH(); else DIO_LOW();
        data >>= 1;
        CLK_HIGH();
    }
}

void tm1638_send_cmd(uint8_t cmd) {
    STB_LOW();
    tm1638_shift_out(cmd);
    STB_HIGH();
}

// Функція читання кнопок S1-S8 (повертає номер натиснутої кнопки від 1 до 8, або 0)
uint8_t tm1638_read_keys(void) {
    uint8_t keys = 0;
    uint8_t i, b;
    volatile uint8_t delay;

    STB_LOW();
    tm1638_shift_out(0x42); // Команда читання кнопок
    
    DIO_INPUT(); // Перемикаємо DIO на вхід
    
    for (i = 0; i < 4; i++) {
        b = 0;
        for (b = 0; b < 8; b++) {
            CLK_LOW();
            // Невелика пауза для стабілізації сигналу на шині
            for(delay=0; delay<2; delay++); 
            if (DIO_READ()) {
                keys |= (1 << i);
            }
            CLK_HIGH();
        }
    }
    
    STB_HIGH();
    DIO_OUTPUT(); // Повертаємо DIO у режим виходу
    
    // Декодування матриці TM1638 у зрозумілий номер кнопки (1-8)
    if (keys & 0x01) return 1; // S1
    if (keys & 0x02) return 2; // S2
    if (keys & 0x04) return 3; // S3
    if (keys & 0x08) return 4; // S4
    if (keys & 0x10) return 5; // S5
    if (keys & 0x20) return 6; // S6
    if (keys & 0x40) return 7; // S7
    if (keys & 0x80) return 8; // S8
    
    return 0;
}

void tm1638_show_data(uint16_t rate, uint16_t total) {
    STB_LOW();
    tm1638_shift_out(0xC0); 
    
    // Ліва частина — Розхід (Імпульси в хвилину)
    tm1638_shift_out(num_map[(rate / 1000) % 10]); tm1638_shift_out(0x00);
    tm1638_shift_out(num_map[(rate / 100) % 10]);  tm1638_shift_out(0x00);
    tm1638_shift_out(num_map[(rate / 10) % 10]);   tm1638_shift_out(0x00);
    tm1638_shift_out(num_map[rate % 10]);          tm1638_shift_out(0x00);
    
    // Права частина — Загальна кількість імпульсів (Total)
    tm1638_shift_out(num_map[(total / 1000) % 10]); tm1638_shift_out(0x00);
    tm1638_shift_out(num_map[(total / 100) % 10]);  tm1638_shift_out(0x00);
    tm1638_shift_out(num_map[(total / 10) % 10]);   tm1638_shift_out(0x00);
    tm1638_shift_out(num_map[total % 10]);         tm1638_shift_out(0x00);
    
    STB_HIGH();
}

void tm1638_update_scroll(uint8_t off) {
    uint8_t i;
    STB_LOW();
    tm1638_shift_out(0xC0);
    for (i = 0; i < 8; i++) {
        tm1638_shift_out(text_map[off + i]);
        tm1638_shift_out(0x00);
    }
    STB_HIGH();
}

void main(void) {
    uint8_t off;
    uint16_t total_pulses = 0;      
    uint16_t pulses_per_second = 0; 
    uint16_t current_rate = 0;      
    
    uint8_t last_pulse_state = 1; 
    uint8_t pressed_key = 0;
    unsigned long timer_loop, sec_timer, d;

    CLK->CKDIVR = 0x00; // 16 MHz
    
    // Ініціалізація GPIO
    GPIOD->DDR |= (1 << 3) | (1 << 2);
    GPIOD->CR1 |= (1 << 3) | (1 << 2);
    GPIOC->DDR |= (1 << 3);
    GPIOC->CR1 |= (1 << 3);
    
    GPIOC->DDR &= ~(1 << 6); 
    GPIOC->CR1 |= (1 << 6);  

    STB_HIGH(); CLK_HIGH();

    tm1638_send_cmd(0x40); 
    tm1638_send_cmd(0x8F); 

    while (1) {
        // 1. Скролінг вітання
        for (off = 0; off < 32; off++) {
            tm1638_update_scroll(off);
            for (d = 0; d < 60000; d++) _asm("nop");
        }

        tm1638_show_data(0, 0);

        // 2. Безкінечний режим вимірювання (Керується кнопками)
        while(1) {
            
            // Опитування кнопок на початку кожної секунди вимірювань
            pressed_key = tm1638_read_keys();
            
            // Якщо натиснуто кнопку S1 — скидаємо загальний лічильник в нуль!
            if (pressed_key == 1) {
                total_pulses = 0;
                current_rate = 0;
                tm1638_show_data(0, 0);
            }
            
            pulses_per_second = 0; 

            // Внутрішній цикл на 1 секунду (значення відкориговано до 195)
            for (timer_loop = 0; timer_loop < 195; timer_loop++) {
                
                uint8_t current_state = PULSE_PIN_READ() ? 1 : 0;
                
                if (last_pulse_state == 1 && current_state == 0) {
                    total_pulses++;
                    pulses_per_second++;
                    tm1638_show_data(current_rate, total_pulses);
                }
                last_pulse_state = current_state;

                for (d = 0; d < 500; d++) _asm("nop"); 
            }

            // Розрахунок імпульсів за хвилину
            current_rate = pulses_per_second * 60;
            tm1638_show_data(current_rate, total_pulses);
        }
    }
}
