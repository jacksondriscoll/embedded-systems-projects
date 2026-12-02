#!/bin/bash

# ECE231 Lab 4
# Disable PWM on P9_14

PWMDIR="/sys/class/pwm/pwmchip4/pwm-4:0"

if [ -d "$PWMDIR" ]; then
    echo 0 > "$PWMDIR/enable"
fi

echo "PWM on P9_14 disabled"