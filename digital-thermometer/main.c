#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>

#include "SSD1306.h"
#include "i2c.h"
#include "my_adc_lib.h"
#include "my_uart_lib.h"

#define hot 80.0

// Initializes UART for 9600 baud serial output 
void uartinit(void) {
    unsigned int ubrr = 103;
    UBRR0H = (unsigned char)(ubrr >> 8);
    UBRR0L = (unsigned char)ubrr;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

// Send character over UART
void uartchar(char c) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

// Sends full string over UART
void uartstring(char *s) {
    while (*s != '\0') {
        uartchar(*s);
        s++;
    }
}

void adcinit(void) {
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

// Reads one ADC channel and return the digital value
unsigned int adcread(unsigned char channel) {
    channel = channel & 0x07;
    ADMUX = (ADMUX & (0xF8)) | channel;
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

int main(void) {
    char line[32];
    char oled[20];
    unsigned int adcval;
    double volts;
    double tempc;
    double tempf;
    unsigned char pressed;

    // PC1 pushbutton input
    DDRC &= ~(1 << PC1);
    PORTC |= (1 << PC1);

    // PD2 controls the red TOO_HOT LED
    DDRD |= (1 << PD2);
    PORTD &= ~(1 << PD2);

    uartinit();
    adcinit();

    // Initializes I2C and OLED display
    i2c_init();
    OLED_Init();
    OLED_Clear();

    while (1) {
        // Reads TMP36 output on ADC0/A0
        adcval = adcread(0);

        // Converts ADC reading to voltage then to Celsius and Fahrenheit
        volts = (adcval * 5.0) / 1023.0;
        tempc = (volts - 0.5) * 100.0;
        tempf = (tempc * 9.0 / 5.0) + 32.0;

        // Button pressed means display Celsiusm if not Fahrenheit
        pressed = !(PINC & (1 << PC1));

        // LED turns on whenever Fahrenheit temperature exceeds the number above
        if (tempf > hot) {
            PORTD |= (1 << PD2);
        } else {
            PORTD &= ~(1 << PD2);
        }

        // Builds one string for serial monitor and one for the OLED display
        if (pressed) {
            snprintf(line, sizeof(line), "%.1fC\r\n", tempc);
            snprintf(oled, sizeof(oled), "%.1fC", tempc);
        } else {
            snprintf(line, sizeof(line), "%.1fF\r\n", tempf);
            snprintf(oled, sizeof(oled), "%.1fF", tempf);
        }

        uartstring(line);

        OLED_Clear();
        OLED_GoToLine(0);
        OLED_DisplayString("Temperature");
        OLED_GoToLine(2);
        OLED_DisplayString(oled);

        _delay_ms(500);
    }

    return 0;
}