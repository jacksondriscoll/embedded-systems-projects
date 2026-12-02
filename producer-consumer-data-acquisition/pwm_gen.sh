#!/bin/bash

PWMDIR="/sys/class/pwm/pwmchip4/pwm-4:0"

config-pin P9_14 pwm
sleep 0.2

echo "Current mode for P9_14 is:"
config-pin -q P9_14
echo

# FORCE clean export every time
if [ -d "$PWMDIR" ]; then
    echo 0 > "$PWMDIR/enable"
    echo 0 > /sys/class/pwm/pwmchip4/unexport
    sleep 0.5
fi

echo 0 > /sys/class/pwm/pwmchip4/export
sleep 0.5

echo 0 > "$PWMDIR/enable"
echo 100000000 > "$PWMDIR/period"
echo 50000000 > "$PWMDIR/duty_cycle"
echo 1 > "$PWMDIR/enable"

echo "PWM on P9_14 enabled"