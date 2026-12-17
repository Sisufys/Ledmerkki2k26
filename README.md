The quest for the coolest led overall patch continues....

I always wanted to make my own version of the Sähköinsinöörikilta's [led-merkki](https://github.com/Elektroniikkakerho/Led-merkki), so here it is. This version uses addressable LEDs (ws2812b-2020), which made designing the PCB pretty straightforward as the leds are basically just an addressable led strip. As I was already familiar with the arduino framework, i decided to just use it inside platformIO. I wanted the effects to be as smooth as possible so a person looking could not tell the LEDs apart, which was achieved by using a 2mm clear acrylic sheet and a 2mm opal acrylic sheet over it. By letting the light travel a couple of millimeters before the opal acrylic, the LEDs diffuse much better. This is just my preference though, if the clear acrylic is omitted, the LEDs don't blend in with each other this well.

Left: Led-merkki with [ledmerkki+](https://github.com/Sisufys/ledmerkkiplus) firmware, right: Ledmerkki2k26

https://github.com/user-attachments/assets/a9e018e6-cdde-4d37-a423-fb7de3224c91

another test animation that i did not use in the end program using faster color change

https://github.com/user-attachments/assets/0cc538ab-0240-4130-b5cd-2a965f457558

NOTE!!
Right now the code will not work with the PCB in the files as I added a button on the programming header. This button changes the global brightness of the LEDs. If anyone is planning to build this, the PCB should be modified to include this button, or the code for the second button should be removed so button inputs are not read from a floating pin. While my solution works, it is not great. Also, while the LEDs theoretically draw 60ma at max brightness full white per led, I found the current draw to be much smaller, and currently the device wont keep normal power banks from shutting off (at least under 40% or 100 brightness), so a 100 ohm resistor should be added. The microcontroller has lots of performance left, so a smarter current spike system could be also designed on the PCB itself.

TLDR:
If planning to build one
1. Add resistor to draw more current to keep power bank on (or some smarter switching setup using transistors)
2. Add a second button somewhere using one of the free gpios of the atmega328pb-au (change brightness button code accordingly, current button is PULL-UP and using one of the programming header pins) OR remove code implementing second button
