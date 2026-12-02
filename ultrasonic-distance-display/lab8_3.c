#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#define COMMONCATHODE 1

#define DASH 10
#define BLANK 11

// Array stores the four values currently being shown on the 4 digit display
volatile uint8_t shown[4] = {DASH, DASH, DASH, DASH};

// Each byte represents which 7 segment LEDs should turn on for digits 0-9 and dash.
const uint8_t patterns[12] = {
    0b00111111, // 0
    0b00000110, // 1
    0b01011011, // 2
    0b01001111, // 3
    0b01100110, // 4
    0b01101101, // 5
    0b01111101, // 6
    0b00000111, // 7
    0b01111111, // 8
    0b01101111, // 9
    0b01000000, // dash
    0b00000000  // blank
};

void setupPins(void);
void setSegment(uint8_t segment, uint8_t state);
void setDigit(uint8_t digit, uint8_t state);
void allDigitsOff(void);
void writePattern(uint8_t value);
void refreshDisplay(void);
uint16_t readDistance(void);
void setNumber(uint16_t value);
void setDashes(void);

int main(void)
{
    setupPins();

    setDashes();

    uint16_t count = 0;

    while (1)
    {
        // The display has to be constantly refreshed because only one digit is lit at a time.
        refreshDisplay();

        count = count + 1;

        // A new sensor measurement is taken every few display refreshes
        if (count >= 25)
        {
            count = 0;

            uint16_t distance = readDistance();

            // Dashes for any measured distance greater than 50 cm
            if (distance > 50)
            {
                setDashes();
            }
            else
            {
                setNumber(distance);
            }
        }
    }

    return 0;
}

void setupPins(void)
{
    // Arduino pins D2-8 are used for the 7 dsipaly segmetns a-g
    DDRD |= (1 << PD2); // segment a, D2
    DDRD |= (1 << PD3); // segment b, D3
    DDRD |= (1 << PD4); // segment c, D4
    DDRD |= (1 << PD5); // segment d, D5
    DDRD |= (1 << PD6); // segment e, D6
    DDRD |= (1 << PD7); // segment f, D7

    DDRB |= (1 << PB0); // segment g, D8
    DDRB |= (1 << PB1); // decimal point, D9

    // These pins select which digit of display is active currently
    DDRB |= (1 << PB2); // digit 1, D10
    DDRB |= (1 << PB3); // digit 2, D11

    DDRC |= (1 << PC0); // digit 3, A0
    DDRC |= (1 << PC1); // digit 4, A1

    // D12 sends the trigger pulse and D13 reads the echo pulse from the HC-SR04.
    DDRB |= (1 << PB4);  // trig, D12
    DDRB &= ~(1 << PB5); // echo, D13

    PORTB &= ~(1 << PB4);

    allDigitsOff();
}

void setSegment(uint8_t segment, uint8_t state)
{
#if COMMONCATHODE
    uint8_t on = state;
#else
    uint8_t on = !state;
#endif

    if (segment == 0)
    {
        if (on) PORTD |= (1 << PD2);
        else PORTD &= ~(1 << PD2);
    }
    else if (segment == 1)
    {
        if (on) PORTD |= (1 << PD3);
        else PORTD &= ~(1 << PD3);
    }
    else if (segment == 2)
    {
        if (on) PORTD |= (1 << PD4);
        else PORTD &= ~(1 << PD4);
    }
    else if (segment == 3)
    {
        if (on) PORTD |= (1 << PD5);
        else PORTD &= ~(1 << PD5);
    }
    else if (segment == 4)
    {
        if (on) PORTD |= (1 << PD6);
        else PORTD &= ~(1 << PD6);
    }
    else if (segment == 5)
    {
        if (on) PORTD |= (1 << PD7);
        else PORTD &= ~(1 << PD7);
    }
    else if (segment == 6)
    {
        if (on) PORTB |= (1 << PB0);
        else PORTB &= ~(1 << PB0);
    }
    else if (segment == 7)
    {
        if (on) PORTB |= (1 << PB1);
        else PORTB &= ~(1 << PB1);
    }
}

void setDigit(uint8_t digit, uint8_t state)
{
#if COMMONCATHODE
    uint8_t on = !state;
#else
    uint8_t on = state;
#endif

    if (digit == 0)
    {
        if (on) PORTB |= (1 << PB2);
        else PORTB &= ~(1 << PB2);
    }
    else if (digit == 1)
    {
        if (on) PORTB |= (1 << PB3);
        else PORTB &= ~(1 << PB3);
    }
    else if (digit == 2)
    {
        if (on) PORTC |= (1 << PC0);
        else PORTC &= ~(1 << PC0);
    }
    else if (digit == 3)
    {
        if (on) PORTC |= (1 << PC1);
        else PORTC &= ~(1 << PC1);
    }
}

void allDigitsOff(void)
{
    setDigit(0, 0);
    setDigit(1, 0);
    setDigit(2, 0);
    setDigit(3, 0);
}

void writePattern(uint8_t value)
{
    uint8_t pattern = patterns[value];
    uint8_t i = 0;

    // Each bit in the pattern controls one segment of the current digit.
    for (i = 0; i < 7; i = i + 1)
    {
        if (pattern & (1 << i))
        {
            setSegment(i, 1);
        }
        else
        {
            setSegment(i, 0);
        }
    }

    // The decimal point stays off.
    setSegment(7, 0);
}

void refreshDisplay(void)
{
    static uint8_t digit = 0;

    allDigitsOff();

    writePattern(shown[digit]);
    setDigit(digit, 1);

    // This short delay gives the selected digit time to light before switching digits.
    _delay_ms(2);

    setDigit(digit, 0);

    digit = digit + 1;

    if (digit >= 4)
    {
        digit = 0;
    }
}

uint16_t readDistance(void)
{
    uint32_t count = 0;
    uint32_t echoTime = 0;

    PORTB &= ~(1 << PB4);
    _delay_us(2);

    // The HC-SR04 starts measuring after receiving a 10 microsecond trigger pulse.
    PORTB |= (1 << PB4);
    _delay_us(10);
    PORTB &= ~(1 << PB4);

    count = 0;

    // Wait for the echo pin to go high meaning the sensor has started the return pulse.
    while (!(PINB & (1 << PB5)))
    {
        count = count + 1;

        if (count > 30000)
        {
            return 999;
        }
    }

    echoTime = 0;

    // Measure how long the echo pin stays high.
    while (PINB & (1 << PB5))
    {
        _delay_us(1);
        echoTime = echoTime + 1;

        if (echoTime > 30000)
        {
            return 999;
        }
    }

    // Dividing the echo time by about 58 converts microseconds to centimeters.
    return echoTime / 58;
}

void setNumber(uint16_t value)
{
    shown[0] = value / 1000;
    shown[1] = (value / 100) % 10;
    shown[2] = (value / 10) % 10;
    shown[3] = value % 10;
}

void setDashes(void)
{
    shown[0] = DASH;
    shown[1] = DASH;
    shown[2] = DASH;
    shown[3] = DASH;
}