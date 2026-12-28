# Leonida Speedoworks 1.1

![Leonida Speedoworks: 290 vehicles, 290 different dials](images/01-cover.jpg)

**290 vehicles, 290 different dials. No two cars share one, and they all light up at night.**

| | |
|---|---|
| **Version** | 1.1 |
| **Game** | GTA VI 1.0.2.1, offline story mode |
| **Tested on** | Vodka Continued 1.1.3, VISE 1.1.0, 2560x1440, Xbox controller |
| **Needs** | VISE 1.1.0 or newer |

A '59 Devanity shouldn't have the same speedometer as a Tempesta. Leonida Speedoworks gives every vehicle its own dial: chrome and wood for the old cars, green digits for the eighties, glass screens for the new ones, knots for boats, and airspeed, height and heading for aircraft.

![In the game: six vehicles, six dials](images/02-in-the-game.jpg)

## What the dials show

![Dials moving](images/06-moving.gif)

- **Speed, rpm with the red zone, and gear,** with km/h or mph.
- **Fuel:** what is left and how big the tank is.
- **Nitro, and turbo or supercharger pressure,** only on cars that have them.
- **Lights for the handbrake, engine, headlights, siren and alarm.**
- **Engine temperature** on many of the dials.
- **Boats** show knots, **aircraft** airspeed, height and heading, and **bicycles** just their speed.

![Twenty of the dials, by day and by night](images/04-gallery.png)

### Day and night

The dials switch on with the evening. You can also keep the lighting always on or always off.

![The same car by day and by night](images/03-day-and-night.jpg)

### A boost gauge that matches the car

Cars with a turbo or a supercharger, from the factory or fitted by you, get a small extra gauge: a needle, a bar, arrows or a ring of light, in the style of the dial beside it. It fills with the pedal and the revs, also when you rev on the spot. A turbo needs some revs to wake up, a supercharger pushes at once. When the gear changes, a turbo loses its pressure and builds it up again; a supercharger only dips. Off the gas, both drop quickly.

![Boost gauges in the style of each dial](images/05-boost.png)

### Out of the way when you don't need it

The dial hides on foot, with the engine off, in the mod shops, with the phone in your hand, while you look around with the d-pad, and in cutscenes and cinematic views. It moves up when a message or a call comes in, and it stands beside the game's button hints, not on top of them.

## Install

1. Download `Leonida-Speedoworks-1.1.zip` from the [Releases](../../releases) page.
2. Copy `LeonidaSpeedoworks.asi` into the `plugins` folder of your game.
3. Take other speedometer mods out, or you will see both.
4. Start the game and get into something.

To remove it, delete `LeonidaSpeedoworks.asi` and `LeonidaSpeedoworks.ini` from `plugins`.

## Settings

`plugins\LeonidaSpeedoworks.ini` is made at the first start. Save it while you play and the change shows within two seconds.

| Setting | What it does | Default |
|---|---|---|
| `units` | `kmh` or `mph` (mph also shows fuel in gallons) | `kmh` |
| `scale` | size, 0.5 to 2.0 | `1.0` |
| `position` | `right`, `middle` or `left` of the lower edge | `right` |
| `margin_side`, `margin_bottom` | distance from the edges | `300`, `40` |
| `opacity` | 0.2 to 1.0 | `1.0` |
| `lighting` | `auto` (at night), `always` or `never` | `auto` |
| `fps` | how often the dial is drawn, 15 to 60 | `40` |

## Vehicles from other mods

They get a standard dial that fits: modern car, old car, truck, motorcycle, bicycle, boat, plane or helicopter. To give one the dial of a vehicle of the game, write a line under `[Addons]` in the ini:

```ini
[Addons]
its_model_name = tailgater2
```

## Known limits

- **Other game builds:** on anything but 1.0.2.1 the dials still work, but gear, nitro, turbo and temperature are missing or simpler.
- **Boost is worked out** from the pedal, the revs and the turbo's sound. The game has no pressure value to read.
- **Not every vehicle was driven.** All 290 dials were drawn and tested outside the game, and a part of them in it. If one looks wrong, please open an issue with your `vise.log`: after each drive the mod writes one line with what the dial showed.

## Good to know

- The mod only reads the game. It changes nothing in it or in your save, and it doesn't use the internet.
- All dials are our own drawings, in the spirit of real instruments. No real maker's logo or name is used. Leonida Speedoworks is not connected with any car maker, Rockstar Games or Take-Two.

## Thanks

- [VISE](https://github.com/letilav0/vise) by letilav0, which makes the mod possible.
- ViceHook and Kerosene, whose authors found out where the game keeps its engine, gearbox and turbo values.
- The font makers. All their licenses are in [LICENSES.txt](LICENSES.txt).

## Support

The mod is free and stays free. If you like my work and want to buy me a coffee: [buymeacoffee.com/wnonymoux](https://buymeacoffee.com/wnonymoux). It is never needed and unlocks nothing. Thank you!

## Building it yourself

On Linux with mingw-w64 and Python 3, `sh build.sh` makes `build/LeonidaSpeedoworks.asi`. `sh tests/run.sh` runs the tests under Wine, with a pretend game.

Each vehicle is one line in `cars.txt`: its model name, the layout, font and colours of the dial, and the scales. `gen.py` turns that into code. To give a vehicle from another mod its own dial, add a line there.

## License

MIT License, see [LICENSE](LICENSE). The parts by others keep their own licenses, see [LICENSES.txt](LICENSES.txt).

**Contains no game files.** Offline single player only.
