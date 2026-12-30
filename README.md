# Very Complicated Digital Clock

The Very Complicated Digital Clock is the product of an effort to design a clock using lovely old multi-segment LED displays, with high-precision watch-like complications.

![prototype-front](etc/prototype-front.jpg)

The clock is controlled by a Raspberry Pi Pico, either version 1 or 2. The 14-segment LED displays are driven by twelve Maxim MAX6954s which are connected to the Pico via a 12-bit parallel SPIO-like bus driven by PIOs.[^1]

The complications currently include

- Sunrise and Sunset
- Solstice and Equinox

For a given latitude and longitude, each of these are calculated to a precision of one second using the [1987 Variations Séculaires des Orbites Planétaires](https://en.wikipedia.org/wiki/VSOP_model) model of planetary motion and the [1980 IAU Theory of Nutation](https://scixplorer.org/abs/1982CeMec..27...79S/abstract).

This repository includes

- KiCAD schematics and PCBs for
    - the display board
    - the control board
- FreeCAD designs for all parts of the enclosure
- Pico SDK C source for firmware

## Prototype

The initial PCBs were designed with development and debugging flexibility in mind, not ease of construction. The driver PCB even works to adapt an SSOP (like the MAX6954) to a breadboard. While great for design, they are not optimized for production.

> [!CAUTION]
> The fabrication of this prototype revealed several design flaws. First, the MAX6954's daisy-chain capability was abandoned as non-performant, and replaced with a custom 12-bit parallel bus. More importantly, the digital bus ground return impedance is woefully high, requiring a beefy ground bodge.

The prototype is 42.6cm by 13.3cm. It was printed in two halves on a Bambu Lab H2. The dovetailed split is optional and included in the FreeCAD file.

![prototype-back](etc/prototype-back.jpg)

This photo shows the twelve display boards and driver boards. The controller is a Pico 1 with a plug-in header. This is later replaced by a Pico 2W with the harness hard-wired. Note the 18 AWG ground bodge. The DC supply jack, toggle switch, and rotary encoders are completely arbitrary.

Power is wired to work off either the USB connector, the DC supply, or both at the same time. At 5V, the clock draws 150–200mA under normal usage, but can draw up to 6.5A with all LEDs illuminated at highest intensity.[^2]

This project will likely see a re-spin.

[^1]: Which are awesome.
[^2]: Which is really dang bright.
