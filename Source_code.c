/*
 * Water level sensing and automatic pump control
 * PIC16F877A, HI-TECH PICC, 20 MHz HS oscillator
 * Inputs: RB0-RB3 = 25%, 50%, 75%, 100%, active high
 * LEDs: RB4-RB7, active high
 * RC0 = relay driver, RC1 = active buzzer driver
 * LCD: RD2=RS, RD3=E, RD4-RD7=D4-D7, RW=GND.
 *
 * Pump starts at 0 or 25%; stops at 100% or invalid inputs.
 * At 50/75% the previous pump state is retained.
 * At startup the pump is OFF. Three matching samples are required.
 * Demonstration firmware; not a certified overflow safety controller.
 */
#include <pic.h>
#define _XTAL_FREQ 20000000UL

static unsigned char pump = 0;

static void lcd_nibble(unsigned char nibble, unsigned char rs)
{
    unsigned char data;
    data = ((nibble & 0x0F) << 4) | (rs ? 0x04 : 0);
    PORTD = data;
    __delay_us(1);
    PORTD = data | 0x08;
    __delay_us(2);
    PORTD = data;
    __delay_us(50);
}

static void lcd_write(unsigned char value, unsigned char rs)
{
    lcd_nibble(value >> 4, rs);
    lcd_nibble(value & 0x0F, rs);
    if (!rs && (value == 0x01 || value == 0x02))
        __delay_ms(2);
}

static void lcd_init(void)
{
    __delay_ms(20);
    __delay_ms(20);
    lcd_nibble(0x03, 0);
    __delay_ms(5);
    lcd_nibble(0x03, 0);
    __delay_us(150);
    lcd_nibble(0x03, 0);
    __delay_us(150);
    lcd_nibble(0x02, 0);
    lcd_write(0x28, 0); /* 4-bit, 2 lines */
    lcd_write(0x0C, 0); /* display on, cursor off */
    lcd_write(0x06, 0); /* increment cursor */
    lcd_write(0x01, 0); /* clear display */
}

static void lcd_line(unsigned char address, const char *message)
{
    unsigned char i;
    lcd_write(address, 0);
    for (i = 0; i < 16; i++)
    {
        if (*message)
            lcd_write((unsigned char)*message++, 1);
        else
            lcd_write(' ', 1);
    }
}

static void update_level(unsigned char sensors)
{
    unsigned char alarm = 0;
    unsigned char leds = sensors;
    const char *message;

    switch (sensors)
    {
        case 0x00:
            message = "LEVEL: 0%";
            pump = 1;
            break;
        case 0x01:
            message = "LEVEL: 25%";
            pump = 1;
            break;
        case 0x03:
            message = "LEVEL: 50%";
            break;
        case 0x07:
            message = "LEVEL: 75%";
            break;
        case 0x0F:
            message = "LEVEL: 100%";
            pump = 0;
            alarm = 1;
            break;
        default:
            message = "SENSOR ERROR";
            pump = 0;
            alarm = 1;
            leds = 0;
            break;
    }

    PORTB = (unsigned char)(leds << 4);
    PORTC = pump | (alarm << 1);
    lcd_line(0x80, message);
    lcd_line(0xC0, pump ? "PUMP: ON" : "PUMP: OFF");
}

void main(void)
{
    unsigned char candidate = 0xFF;
    unsigned char applied = 0xFF;
    unsigned char samples = 0;
    unsigned char raw;

    ADCON1 = 0x06; /* digital I/O */
    /* External 10k pull-downs are used; internal pull-ups are off at reset. */

    PORTB = 0x00;
    PORTC = 0x00;
    PORTD = 0x00;

    TRISB = 0x0F; /* RB0-RB3 input, RB4-RB7 output */
    TRISC = 0xFC; /* RC0/RC1 output */
    TRISE = 0x07; /* disable parallel slave port */
    TRISD = 0x00; /* LCD outputs */

    lcd_init();
    lcd_line(0x80, "WATER MONITOR");
    lcd_line(0xC0, "INITIALIZING");

    while (1)
    {
        raw = PORTB & 0x0F;

        if (raw != candidate)
        {
            candidate = raw;
            samples = 1;
        }
        else if (samples < 3)
        {
            samples++;
        }

        if (samples == 3 && candidate != applied)
        {
            update_level(candidate);
            applied = candidate;
        }

        __delay_ms(50);
    }
}
//Water level sensing and automatic pump control//