# nl_i2ctst

This directory contains source for a testbench used in development of the I2C_Encoder project - find it over here: [I2C_Encoder](https://github.com/emeb/I2C_Encoder)

![](tst_setup.jpg)

The image above shows the lcd/nav board connected to three I2C Encoder boards via qwiic cables. On the display you can see three indicators displaying the status of the encoders along with their addresses, values and the colors sent to the RGB LEDs.

## Usage

Basically just connect some I2C Encoder boards via the Qwiic connection. You can connect up to 8 in the range 0x40-0x47 but only the three lowest addresses found will be displayed. Use the nav joystick to select up/down - the selected value will be highlighted and can be changed with the left/right joystick motion. You can change the steps/detent and direction of each encoder individually and see the results.
