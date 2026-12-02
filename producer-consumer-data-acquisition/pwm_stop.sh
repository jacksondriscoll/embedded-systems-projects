#!/bin/bash

# Jackson Driscoll
# ECE231 Lab 5
# Disable PWM

PWMDIR="/sys/class/pwm/pwmchip4/pwm-4:0"

if [ -d "$PWMDIR" ]; then
    echo 0 > "$PWMDIR/enable"
fi

echo "PWM on P9_14 disabled"