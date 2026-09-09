# Project Proposal - Portable Vaccine Temperature Monitor

**Abstract**

I'm building a portable temperature monitor for a vaccine cold chain storage. Vaccines need to stay in the designated 2 to 8 range degree Celsius if it goes outside of that range they tend to go bad.
My device will sit next to or inside of the fridge, shows the current temperature on a SPI display, and if something goes wrong it will alert the responsible person using LEDs and buzzer. The whole things needs to run on a battery power so it can work without being plugged into anything else.

**Hardware**
In this project I will be using the STM32G031K8 as my microcontroller, It's a 32 pin LQFP package. It has I2C,SPI, and USART which covers everything I need for this project.

For the temperature sensor I'm going with the TMP117 from Texas Instruments, It communicated over I2C and has plus or minus 0.1 degree accuracy which is more than good enough for a vaccine monitoring, It also has Alert pin that can trigger an interrupt on the STM32 when the temperature goes outside of the programmed range. Which is exactly what I need for detecting if it goes outside of the range.

The Display will be ST7735S LCD using SPI 1.8 inch, It will shows the current temperature and the system status. This is an SPI device so it'll use SCL,MOSI,CS,DC, and RST pins.

I'll have 3 LEDs green for safe, yellow for warning, red for alarm. Each one gets a current limiting resistor. There's also a buzzer for the alarm, It will be driven through NPN transistor since the GPIO can't push enough current on it's own.

For the power I'm planning to use LiHV battery (around 3.8 to 3.9V). The problem will be the STM32 can only handle up to 3.6v on the VDD, so I need a 3.3v regulator between the battery and everything else. Will choose it later. The battery gets charged through a TP4056 USB charger module. I'll also have a power switch so the battery doesn't just drain when the device is sitting around. Sits between the positive terminal of the battery and the rest of the PCB's power circuit.

**Research**
Things I don't know, that I will need to do research on:
- The TMP117 register map and how to read/write its 16-bit registers over I2C. Specifically the temperature result register, configuration register, and the high/low limit registers for setting the 2 to 8 degree window. 
- The TMP117 has two alert modes : Alert Mode and Therm Mode. I need to understand the difference and pick which one makes more sense for my application.
- ST7735S initialization and command set over SPI.
- The ALERT pin needs a pull-up resistor and connects to an EXTI interrupt on the STM32. I need to figure out the EXTI configuration on the G031.
- The LDO regulator selection, I will need to figure out which regulator will work for my current draw.

**Proof of Concept**

For the breadboard prototype I'll use the STM32G031K8 on a development board. The TMP117 Adafruit breakout has header pins so that plugs right into the breadboard. Same with the ST7735S display module.

I'll start with getting the MCU running, blinking an LED, and getting USART debug output going through the programmer's virtual com port. Then I'll bring up I2C and try to read the TMP117's Device register to confirm the bus is working. After that I'll work on actually reading temperature and getting the display going.

**Stretch Goals**

if I have time, I'd like to implement low power mode where the STM32 goes into Stop mode between readings and wakes up on the TMP117 ALERT interrupt. This would extend battery life significantly since the MCU would only be active when something actually needs attention.

If I were to take this further beyond the course, a custom PCB with all components on board would be the way to go. But for now, breadboard is the target.

**Final Build**
For the final build I'm planning to design a custom PCB and have JLCPCB assemble most of it. The chips and the smaller resistors and caps I'll leave for them to place since that stuff is hard to solder by hand. The easier things like headers, switches, and connectors I'll solder myself.

I also want to 3D print a case for it. I'll design it in a free CAD program and use the school's 3D printer to make it. The case just needs to hold the PCB and leave openings for the display, LEDs, switch, and USB charging port.

The whole thing should be small enough to sit inside or near a vaccine fridge without getting in the way.

**Schedule**

Week 1-2
- Finalize Design
- Procure proof-of-life components (MCU carrier, battery options)

Week 3-4
- Assemble proof-of-life components
- Master toolchain, begin software development

Week 5-6
- Finalize design, complete initial software design

Week 7-9
- Complete PCB design, software essentially complete
- Complete dimensions for case know, begin 3D case design around PCB dimensions

Week 10
- Send out PCB design for manufacture

When PCBs arrive
- assemble, program, and test with current software.
- complete added features, assemble into case

Check-off!
