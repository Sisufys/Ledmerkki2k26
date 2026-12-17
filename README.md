The quest for the coolest led overall patch continues....

Right now the code will not work with the PCB in the files as I added a button on the programming header. This button changes the global brightness of the LEDs. While I am officially done with this project (except maybe some documentation and software additions and fixes), if anyone is planning to build this, a second button should be added on the PCB itself. While my solution works, it is not optimal. Also, while the LEDs theoretically draw 60ma at max brightness full white per led, I found the current draw to be much smaller, and currently the device wont keep normal power banks from shutting off, so a 100 ohm resistor should be added. The microcontroller has lots of performance left, so a smarter current spike system could be also designed on the PCB itself.

TLDR:
If planning to build one
1. Add resistor to draw more current to keep power bank on (or some smarter switching setup using transistors)
2. Add a second button somewhere using one of the free gpios of the atmega328pb-au (change brightness button code accordingly, current button is PULL-UP and using one of the programming header pins)
