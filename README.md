# ECE 231 Embedded Systems

Embedded systems lab projects from E&C-ENG 231 (Intro to Embedded Systems) at UMass Amherst, Spring 2026. The BeagleBone labs run C on Linux using sysfs GPIO/PWM interfaces; the Lab 8 and thermometer projects are bare-metal AVR C for the Arduino Uno (ATmega328P), programming registers directly.

## Projects

### Lab 1 — Timing and input handling (`lab1/`)
C program that reads 15 distinct integers with input validation, timestamps the entry with `CLOCK_MONOTONIC`, and computes the integer mean. Run over three rounds.

### Lab 2 — BeagleBone LED timing (`lab2/`)
Toggles the BeagleBone Black USR1 LED every 800 ms through the sysfs LED interface and records 375 timing measurements to characterize sleep accuracy.

### Lab 3 — GPIO buttons and PWM (`lab3/`)
Two GPIO button inputs (P8_8, P8_9) trigger PWM output on P9_16: 100 Hz at 60% duty or 1000 Hz at 70% duty for five seconds. Includes software debounce and sysfs PWM configuration.

### Lab 4 — GPIO interrupts with epoll (`lab4/`)
A pthread waits on rising-edge GPIO interrupts (P8_9) using `epoll` instead of polling, capturing five interrupt timestamps with `CLOCK_MONOTONIC`.

### Lab 5 — Producer/consumer data acquisition (`lab5/`)
Multithreaded BeagleBone data acquisition system. A producer thread captures GPIO interrupts via `epoll`; a consumer thread logs 50 timestamped samples to a file. Threads share a circular buffer synchronized with a mutex and condition variables.

### Lab 8.1 — Button/LED logic (`lab8/lab8_1.c`)
Bare-metal AVR C: three buttons with internal pull-ups control three LEDs. Exactly one button pressed blinks its matching LED at 4 Hz; zero or multiple presses keep all LEDs off.

### Lab 8.3 — Ultrasonic distance display (`lab8/lab8_3.c`)
Bare-metal AVR C ultrasonic distance measurement (trigger/echo timing) shown on a multiplexed 4-digit 7-segment display, with segment/digit patterns driven directly from GPIO registers.

### Digital thermometer (`thermometer/`)
Bare-metal AVR C temperature monitor: TMP36 sensor read through the ADC, converted to Celsius/Fahrenheit, shown on an SSD1306 OLED over I2C and streamed over UART at 9600 baud. Note: the supporting headers (`SSD1306.h`, `i2c.h`, `my_adc_lib.h`, `my_uart_lib.h`) were not recovered with the submission, so this file is provided as-is.

## Skills demonstrated
C, Linux, BeagleBone Black, sysfs GPIO/PWM, epoll, pthreads, mutexes and condition variables, Make, bare-metal AVR register programming, ADC, I2C, UART.
