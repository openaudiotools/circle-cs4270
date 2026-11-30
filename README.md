# circle-cs4270

A driver for the Cirrus Logic **CS4270** 24-bit stereo audio codec, written for [Circle](https://github.com/rsta2/circle), the bare-metal C++ environment for the Raspberry Pi.

Circle's `CI2SSoundBaseDevice` moves the audio data over I2S, but its built-in codec probe only knows a few chips. The CS4270 is not one of them. This library adds the missing piece, the I2C control port: it releases reset, checks the chip ID, sets master/slave mode and the I2S format, and handles power, mute and attenuation.

It was written for [Enginornium](https://github.com/openaudiotools/enginornium), a bare-metal firmware for the Norns Shield XL. It does not depend on that project.

> **Status:** written against the datasheet and the Linux `cs4270` driver. It compiles for Pi 3, 4 and 5 but **has not been tested on hardware yet.**

## Usage

```cpp
#include <cs4270/cs4270.h>
#include <circle/sound/i2ssoundbasedevice.h>

CI2CMaster  m_I2CMaster (1, TRUE);              // I2C1, GPIO2/3
CCS4270     m_Codec (&m_I2CMaster, 0x48, 17);   // address, RST GPIO (or CCS4270::NoResetPin)

// ...after m_I2CMaster.Initialize ()
m_Codec.Initialize (CCS4270::ModeMaster);       // codec clocks from its own crystal

// Pi is I2S slave; pass no I2C master so Circle does not probe for a codec
auto *pSound = new CI2SSoundBaseDevice (&m_Interrupt, 48000, 256, TRUE, nullptr, 0,
                                        CI2SSoundBaseDevice::DeviceModeTXRX);
```

`ModeMaster` assumes single-speed operation with MCLK/LRCK = 256, for example a 12.288 MHz crystal at 48 kHz.

## Building

Configure and build Circle first. Then run:

```sh
make CIRCLEHOME=/path/to/circle
```

This builds `libcs4270.a`. In your application's Makefile, add `-I <this repo>/include` to `INCLUDE` and `libcs4270.a` to `LIBS`.

## License

GPL-3.0-or-later, the same as Circle.
