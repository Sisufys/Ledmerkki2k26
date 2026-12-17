## Ledmerkki2k26
The quest for the coolest led overall patch continues....

Ever since seeing it for the Sähköinsinöörikilta's [Led-merkki](https://github.com/Elektroniikkakerho/Led-merkki) for first time  wanted to make my own version of it, and here it is. 
## Design
This version uses addressable LEDs (ws2812b-2020), which made designing the PCB pretty straightforward as the LEDs are basically just an addressable led strip. 

The PCB shape was inspired by the original Led-merkki, with some changes. I also included a microphone module, though this is not implemented in any way in software as did not find any easy way to implement beat detection, which was the original purpose. The module can just be omitted from the device.

I wanted the effects to be as smooth as possible so a person looking could not tell the LEDs apart, which was achieved by using a 2mm clear acrylic sheet and a 2mm opal acrylic sheet over it. By letting the light travel a couple of millimeters before the opal acrylic, the LEDs diffuse much better. This is just my preference though, if the clear acrylic is omitted, the LEDs don't blend in with each other this well. I cut the patch in the shape of the acrylic, so the light gets through the patch. Surprisingly I had no problems whatsoever with the fabric fraying.

## Software
As I was already familiar with the arduino framework, i decided to just use it inside PlatformIO. I used the fastLED library to drive the led strip. The effects were mostly copied from my Ledmerkkiplus software. All animations except pendulumwave animation programmed without AI assistance. 

The 2d animations were implemented by importing the KiCad PCB as a canvas into geogebra, scaling it for uint8 x and y (max 255) and manually mapping every led position by placing points on top of LEDs. I probably could have gotten the coordinates from KiCad PCB somehow, but thought that this would be quicker. After placing all points, I copied the point data from GeoGebra, and made a quick python script that would parse the points into a C array. After I had the array, I could make any f(x, y) = z function in GeoGebra using the z value to represent for example brightness or color or both. Getting the scaling right took some time, though. 

As the LEDs blend together well, slow changing sine wave animations look really good. For animations that have sudden color changes, the colors blend together, and the animation does not look the way you would except it to.

Left: [Led-merkki](https://github.com/Elektroniikkakerho/Led-merkki) with [ledmerkki+](https://github.com/Sisufys/ledmerkkiplus) firmware, right: Ledmerkki2k26

https://github.com/user-attachments/assets/a9e018e6-cdde-4d37-a423-fb7de3224c91

another test animation that i did not use in the end program using faster color change

https://github.com/user-attachments/assets/0cc538ab-0240-4130-b5cd-2a965f457558

# NOTE!!
Right now the code will not work with the PCB in the files as I added a button on the programming header. This button changes the global brightness of the LEDs. If anyone is planning to build this, the PCB should be modified to include this button, or the code for the second button should be commented out so button inputs are not read from a floating pin. While my solution works, it is not great. Also, while the LEDs theoretically draw 60ma at max brightness full white per led, I found the current draw to be much smaller, and currently the device wont keep normal power banks from shutting off (at least under 40% or 100 brightness), so a 100 ohm resistor should be added. The microcontroller has lots of performance left, so a smarter current spike system could be also designed on the PCB itself.

TLDR:
If planning to build one
1. Add resistor to draw more current to keep power bank on (or some smarter switching setup using transistors)
2. Add a second button somewhere using one of the free gpios of the atmega328pb-au (change brightness button code accordingly, current button is PULL-UP and using one of the programming header pins) OR uncomment code implementing second button (comment out #define BUTTON_BRG at line 7)
