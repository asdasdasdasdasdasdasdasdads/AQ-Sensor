# Wiring

Everything runs on the display board's I2C header. The SEN66, touch controller
(0x5D) and IO expander (0x24/0x38) share the bus; the SEN66 is at 0x6B.

```
Waveshare I2C header ──► Grove screw terminal ──► Adafruit SEN6x breakout ──► SEN66
(VCC GND SDA SCL)          + 470 µF across           (STEMMA/JST side)          (its own cable)
                             VCC/GND
```

## Display board → screw terminal

The board's I2C header order is **VCC, GND, SDA, SCL**.

| Display lead | Signal | Screw terminal |
|---|---|---|
| Red | VCC | VCC |
| Black | GND | GND |
| Yellow | SDA | D2 |
| White | SCL | D1 |

The 470 µF capacitor goes across **VCC and GND** at the terminal. The leg on the
side with the stripe (the shorter leg) is negative and goes to **GND**.

## Screw terminal → breakout

| Screw terminal | Breakout lead |
|---|---|
| VCC | Red (VCC) |
| GND | Black (GND) |
| D2 (SDA) | Blue |
| D1 (SCL) | Yellow |

## Assembly tip

Plug the SEN66 cable into the sensor before clicking the sensor into its
retainer. Fit the sensor before screwing the breakout down: the retainer's
fingers flex outwards as the sensor goes in and need the room. To remove the
sensor later, unscrew the breakout first.
