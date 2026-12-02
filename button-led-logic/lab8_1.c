#include <avr/io.h>
#include <util/delay.h>

/*
 * Jackson Driscoll
 * ECE231 Lab 8.1
 *
 * Three buttons control the three LEDs on the Arduino Uno.
 * If exactly one button is pressed, its matching LED blinks at 4 Hz.
 * If no buttons or more than one button is being pressed all LEDs stay off.
 */

int main(void)
{
    // Set D8, D9, and D10 as outputs for the LEDs
    DDRB |= (1 << PB0) | (1 << PB1) | (1 << PB2);

    // Set D2, D3, and D4 as inputs for the buttons
    DDRD &= ~((1 << PD2) | (1 << PD3) | (1 << PD4));

    // Turns on internal pull up resistors for the buttons pins
    PORTD |= (1 << PD2) | (1 << PD3) | (1 << PD4);

    while (1)
    {
        // Buttons are wired to ground so pressed reads low and gets filpped to 1
        unsigned char b1 = !(PIND & (1 << PD2));
        unsigned char b2 = !(PIND & (1 << PD3));
        unsigned char b3 = !(PIND & (1 << PD4));

        unsigned char count = b1 + b2 + b3;

        if (count == 1)
        {
            if (b1)
            {
                PORTB = (1 << PB0);
                _delay_ms(125);
                PORTB = 0;
                _delay_ms(125);
            }
            else if (b2)
            {
                PORTB = (1 << PB1);
                _delay_ms(125);
                PORTB = 0;
                _delay_ms(125);
            }
            else if (b3)
            {
                PORTB = (1 << PB2);
                _delay_ms(125);
                PORTB = 0;
                _delay_ms(125);
            }
        }
        else
        {
            // Keep all LEDs off if none or more than one button is pressed
            PORTB = 0;
        }
    }

    return 0;
}