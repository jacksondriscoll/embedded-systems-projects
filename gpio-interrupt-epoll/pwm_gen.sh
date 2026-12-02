#!/bin/bash

# ECE231 Lab 4
# Configure P9_14 as PWM
# Set period = 1 second
# Set duty cycle = 50%
# Enable PWM

PWMDIR="/sys/class/pwm/pwmchip4/pwm-4:0"

config-pin P9_14 pwm

if [ ! -d "$PWMDIR" ]; then
    echo 0 > /sys/class/pwm/pwmchip4/export
    sleep 0.2
fi

echo 0 > "$PWMDIR/enable" 2>/dev/null
echo 1000000000 > "$PWMDIR/period"
echo 500000000 > "$PWMDIR/duty_cycle"
echo 1 > "$PWMDIR/enable"

echo "PWM on P9_14 enabled"