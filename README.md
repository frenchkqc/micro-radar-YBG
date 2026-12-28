# 📡 Micro Radar YBG

### A tiny open-source flight radar for your desk, enhanced in Saguenay, Québec 🇨🇦

Based on [Micro Radar by AnthonySturdy](https://github.com/AnthonySturdy/micro-radar).

![Original Micro Radar](https://github.com/user-attachments/assets/2ccb2063-d15c-4180-8e3c-ae3a81c814ff)

Micro Radar YBG is a customized ESP32-C3 aircraft radar with a 1.28-inch round GC9A01 display. It tracks nearby aircraft using OpenSky Network and enriches selected flights with departure and destination airport information from ADSBDB.

This fork adds multicolored aircraft, matching flight trails, geographic distance rings, airport markers and a BOOT-button-controlled flight details screen.

**Default configuration:** Saguenay, Québec, Canada, with a 200 km radar radius.

## Features

### Live aircraft radar

- Live aircraft tracking using OpenSky Network
- 240 × 240 circular IPS display
- Aircraft silhouettes rotated according to heading
- Yellow aircraft nose markers
- 16-color aircraft palette, assigned consistently by ICAO24
- Matching colored flight trails
- Matching directional edge indicators
- N, E, S and W compass markers
- 50 km, 100 km and 200 km radar rings
- Flight callsigns displayed beside aircraft
- Red airport markers for YBG and YQB

### Interactive aircraft details

Press the BOOT button to view individual aircraft.

- Callsign and ICAO24 identifier
- Departure and destination airport codes
- Airport names when available
- Approximate horizontal distance from the radar centre
- Barometric altitude
- Ground speed
- Heading

Aircraft are selected from nearest to farthest.

### Free flight-data integration

- [OpenSky Network](https://opensky-network.org) for live positions
- [ADSBDB](https://www.adsbdb.com/) for flight-route lookups
- No paid flight-data API subscription required
- Cached route lookups to reduce repeated requests

ADSBDB returns database route matches, which may be unavailable, outdated or different from an aircraft's current flight plan.

## Prerequisites

### Supported hardware

The tested build uses:

- ESP32-C3-MINI-1U development board
- Integrated 1.28-inch GC9A01 round IPS display
- 240 × 240 resolution
- USB-C connection
- External Wi-Fi antenna where required by the board
- Physical BOOT and RESET buttons
- Non-touchscreen version

Other ESP32-C3 boards may require different GPIO assignments, display configuration or enclosure modifications.

### Display GPIO configuration

| Function | GPIO |
|---|---|
| SPI SCLK | GPIO6 |
| SPI MOSI | GPIO7 |
| Display CS | GPIO10 |
| Display DC | GPIO2 |
| Backlight | GPIO3 |
| BOOT button | GPIO9 |

The firmware uses LovyanGFX and targets `esp32-c3-devkitm-1` in PlatformIO.

GPIO9 is a boot-strapping pin. Do not hold BOOT while resetting or powering on the device during normal operation.

### Tools

- Small screwdriver for M2 screws
- Soldering iron for heat-set inserts
- Computer with VS Code and PlatformIO
- USB-C data cable

Work in a ventilated area when installing inserts or using epoxy.

### Shopping list

- [ ] 1.28-inch round GC9A01 ESP32-C3 development board, non-touch
- [ ] USB-C ribbon extension cable, approximately 5 cm, CMUP-CFPCB-BK
- [ ] M2 heat-set threaded inserts
- [ ] M2 screws
- [ ] 32.5 mm round mineral glass lens, optional
- [ ] Clear-drying epoxy, optional for the lens
- [ ] Filament for the 3D-printed enclosure

The original enclosure was designed for a particular board. Verify mechanical compatibility before purchasing alternative hardware.

### Accounts and APIs

The project uses OpenSky Network to retrieve live aircraft positions.

An OpenSky account is recommended for a larger API request budget. The firmware supports OAuth2 client credentials through a client ID and secret.

ADSBDB provides public aircraft and route lookup endpoints without an additional API key.

## Assembly

The original project's enclosure files and assembly photographs are retained below. Assembly typically takes 1–2 hours, excluding printing and epoxy curing time.

**Test the display, Wi-Fi and firmware before closing the enclosure.**

### Step 1: 3D printing

![3D-printed components](https://github.com/user-attachments/assets/21c0753c-7d7c-425c-bdf6-0df037a8fdaa)

Print the enclosure components from `hardware/stl/`:

- Main enclosure
- Front plate
- Bezel
- Two spacers

### Step 2: Heat-set threaded inserts

Install the M2 inserts using a soldering iron.

Start with the front plate and insert the 2 mm M2 inserts.

![Front plate inserts](https://github.com/user-attachments/assets/defcfb2c-cdff-4bf1-84b9-7fceeefb0caf)

Install 6 mm M2 inserts into the spacers.

![Spacer inserts](https://github.com/user-attachments/assets/73b95049-5f12-4e2b-983a-5242c05f9106)

Install 5 mm M2 inserts into the main enclosure.

![Main enclosure inserts](https://github.com/user-attachments/assets/e36f3eec-31b5-468e-8451-9c428eaf9c21)

Completed components:

![Completed printed components](https://github.com/user-attachments/assets/97337223-223c-4531-90e1-f511adfb3d66)

### Step 3: Optional glass lens

![Lens](https://github.com/user-attachments/assets/e555f787-ca87-4558-b1eb-107f9071f96e)

Use clear-drying epoxy to attach the lens.

- Apply epoxy to the front plate rather than the glass.
- Lower the front plate onto the lens carefully.
- Use only a small amount of epoxy.
- Remove excess adhesive before it cures.
- Work on a protected surface.

Avoid super glue, which can fog transparent surfaces.

![Lens fitting](https://github.com/user-attachments/assets/aa497389-efd5-45c3-84dc-c997232889ac)

Allow the epoxy to cure according to the manufacturer's instructions.

### Step 4: Install the bezel and display

Required screws:

- Two 5 mm M2 screws
- Two 10 mm M2 screws

Secure the bezel to the front plate.

![Bezel installation](https://github.com/user-attachments/assets/37a3502a-83e1-4552-a399-9a914e0ec973)

Install the longer screws through the remaining holes.

![Bezel screws](https://github.com/user-attachments/assets/9ccfe5f2-347d-4563-a2b1-eb5e65e1d83f)

Remove the screen's protective film and position the display carefully.

If your board requires an external antenna, connect it before closing the enclosure.

![Display installation](https://github.com/user-attachments/assets/ee53aac0-d119-4941-a814-f7ef23ffe7a0)

![Display alignment](https://github.com/user-attachments/assets/0d4d7d86-9787-4972-aa55-8ae43c9a078b)

Attach the spacers to clamp the module in place. Avoid excessive pressure on the display.

### Step 5: Final assembly

Attach the USB-C extension cable to the enclosure.

https://github.com/user-attachments/assets/f40a7943-c880-4718-9e69-c87f9071f96e

https://github.com/user-attachments/assets/2daccb36-421f-84a3-ae3e-812a-51dae4444d4e

Install optional rubber feet and close the enclosure using the appropriate M2 screws.

![Final assembly](https://github.com/user-attachments/assets/40da22d9-447d-4ad0-a500-02f862050e5c)

Finished original enclosure:

![Completed Micro Radar](https://github.com/user-attachments/assets/989fb56f-dacc-4bf5-a9ab-cb1311e534e4)

## Firmware installation

### Requirements

- [Visual Studio Code](https://code.visualstudio.com/)
- [PlatformIO IDE](https://platformio.org/install/ide?install=vscode)
- USB-C data cable
- Supported ESP32-C3 development board

### Clone the repository

```bash
git clone https://github.com/frenchkqc/micro-radar-YBG.git
cd micro-radar-YBG
```

If the enhancements are on the `esp32-c3-radar-enhancements` branch rather than `main`, switch to that branch:

```bash
git switch esp32-c3-radar-enhancements
```

Open the project directory in VS Code.

### Build

Select the `esp32-c3-devkitm-1` environment in PlatformIO.

On Windows PowerShell:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32-c3-devkitm-1
```

### Upload

Connect the ESP32-C3 using a USB-C data cable.

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32-c3-devkitm-1 -t upload
```

If automatic upload fails, use the board's BOOT and RESET buttons to enter download mode, then retry.

### Serial monitor

Use 115200 baud.

The Serial Monitor can show:

- Wi-Fi connection status
- OpenSky authentication status
- API response codes
- Aircraft counts
- ADSBDB route lookups
- Free heap and uptime

## First boot and configuration

On first boot, the radar starts a Wi-Fi configuration hotspot, normally named `MicroRadar-Setup`.

Connect to the hotspot using a phone or computer and enter your Wi-Fi credentials.

After connecting to your network, the configuration page is normally available at:

[http://microradar.local](http://microradar.local)

The original web interface supports location, display settings and OpenSky credentials.

![Original configuration interface](https://github.com/user-attachments/assets/45e6219c-2672-4197-baad-16ae08180b58)

### Default radar configuration

| Setting | Value |
|---|---|
| Location | Saguenay, Québec |
| Centre latitude | 48.416750 |
| Centre longitude | -71.065730 |
| Outer radar radius | 200 km |
| Inner ring | 50 km |
| Middle ring | 100 km |
| Outer ring | 200 km |

The enhanced firmware uses a local kilometre-based projection that accounts for longitude scaling at the radar's latitude.

The OpenSky query bounding box is calculated from the kilometre radius.

**Note:** The kilometre radius is currently configured in firmware using `radarRadiusKm`. The original web setting for radius in degrees is not equivalent to the new radar radius. A web-based kilometre range selector is a possible future enhancement.

## Radar Configuration

The radar uses a kilometre-based geographic projection with three distance rings:

- Inner ring: 50 km
- Middle ring: 100 km
- Outer ring: 200 km

### Setting Your Radar Location

The radar centre can be configured directly through the **Configure Micro Radar** web interface. No code changes or recompilation are required.

1. Connect your Micro Radar to your Wi-Fi network.
2. Open [http://microradar.local](http://microradar.local) in a browser on the same network.
3. Open **Configure Micro Radar**.
4. Enter the latitude and longitude of your desired radar centre.
5. Save your configuration.

The radar will use your configured coordinates to position aircraft relative to your location.

The default configuration used for Micro Radar YBG is centred near Saguenay, Québec:

- Latitude: `48.416750`
- Longitude: `-71.065730`

You can change these coordinates to use the radar anywhere supported by OpenSky coverage.

**Note:** The 50/100/200 km distance rings are currently configured in the firmware. The web interface allows you to change the radar centre, but not these kilometre-based ring distances.


### Airport markers

The radar includes red markers for:

| Airport | IATA | ICAO |
|---|---|---|
| Saguenay-Bagotville | YBG | CYBG |
| Québec City Jean Lesage | YQB | CYQB |

Airport positions are projected from their geographic coordinates. Markers outside the visible circle are hidden.

## Using the radar

### Main radar screen

The main screen shows:

- Aircraft silhouettes and callsigns
- Colored historical flight trails
- Colored directional edge arrows
- N, E, S and W compass markers
- Distance rings
- Local airport markers

Flight details such as speed, altitude and route are kept on a separate screen to reduce clutter.

### BOOT button controls

| Action | Result |
|---|---|
| Short press | Open details for the nearest airborne aircraft |
| Additional short press | Cycle through aircraft, nearest to farthest |
| Long press, approximately 1.5 seconds | Return to radar |
| 15 seconds without interaction | Automatically return to radar |
| RESET button | Restart the ESP32-C3 |

Aircraft are sorted using their approximate horizontal distance from the configured radar centre.

### Flight details screen

The selected aircraft screen displays:

- Callsign
- Departure and destination airport codes
- Airport names
- Horizontal distance in kilometres
- Barometric altitude in metres
- Ground speed in kilometres per hour
- Heading in degrees

When a callsign is available, the firmware requests route data from ADSBDB.

For example, a lookup for `DAL131` has returned:

```text
DAL131
MUC > ATL

Munich Airport
Hartsfield Jackson Atlanta International Airport
```

This is a database route match, not verification of a particular live flight.

If the route is unknown, the screen displays `Route unavailable`.

### Flight trails

Each aircraft has a stable color derived from its ICAO24 identifier.

Up to 20 recent reported positions are retained per tracked aircraft.

- Older trail segments are dimmer.
- Newer trail segments are brighter.
- Trails match the aircraft's color.
- Edge indicators use the same color.
- Trails require several OpenSky updates before becoming visible.

The palette has 16 colors. Aircraft may occasionally share a color.

## Technical details

### Geographic projection

The radar converts latitude and longitude differences into approximate north/east ground distances in kilometres.

Longitude differences are scaled using the cosine of the radar centre's latitude.

This provides a useful local display but is not a precision geodesic or aviation navigation instrument.

### Aircraft movement

The firmware predicts short-term aircraft positions using speed and heading and blends updates to reduce visual jumps.

### Route lookup

ADSBDB route information is requested only when an aircraft is selected, then cached to reduce repeat requests.

The lookup is synchronous, so the display may briefly pause during HTTPS requests. A loading screen indicates that the lookup is in progress.

### HTTPS

The current firmware uses `WiFiClientSecure::setInsecure()` for HTTPS requests.

This provides encrypted transport but disables server certificate identity verification. It is not recommended for production use, especially with authentication credentials.

Proper CA certificate verification is a future improvement.

## Known limitations

- ADSBDB may return unknown or outdated flight routes.
- Some aircraft do not report a callsign.
- Aircraft colors may repeat.
- Flight trails need multiple position updates to accumulate.
- API availability and rate limits depend on external providers.
- The 200 km display uses an approximate local projection.
- The original enclosure may not fit other ESP32 board variants.
- The current board is not touch-enabled.
- HTTPS certificate verification is disabled in the current implementation.

This project is intended for hobbyist use, not operational aviation navigation.

## FAQ

### The USB port is busy or unavailable

- Close other serial monitors.
- Reconnect the USB cable.
- Restart VS Code.
- Check the selected COM port.
- Confirm the cable supports data transfer.

### The display stays black

Check the LovyanGFX configuration, GPIO assignments and backlight pin.

On the tested board, GPIO3 controls the backlight.

### No aircraft appear

- Verify Wi-Fi connectivity.
- Check the configured latitude and longitude.
- Confirm OpenSky authentication.
- Inspect the Serial Monitor for HTTP errors.
- Wait for aircraft to enter the configured area.

OpenSky may return `states: null` when no aircraft are available in the requested area.

### Airport route unavailable

ADSBDB may not recognize the callsign or may not have a route entry.

This does not necessarily mean the aircraft is not operating a scheduled flight.

### Flight trails are not visible

Wait for several successful OpenSky updates. Trails are built from historical reported positions rather than created instantly.

### The 3D print failed

The original project includes printable enclosure files under `hardware/`.

If using a Bambu Lab printer, check for supplied `.3mf` files and their print settings.

### ModuleNotFoundError: No module named 'intelhex'

Try:

```powershell
python -m pip install intelhex
```

Then rebuild.

## Future improvements

- Touchscreen support for the Waveshare ESP32-S3 round display
- Touch-to-select aircraft
- Aircraft type and registration lookup
- Configurable radar zoom levels
- Aircraft climb/descent indicators
- Selected-aircraft highlighting
- Improved HTTPS certificate validation
- Non-blocking route requests

## Credits and acknowledgements

### Original Micro Radar

Created by [AnthonySturdy](https://github.com/AnthonySturdy/micro-radar).

The original project was developed as a wedding present for an aviation enthusiast and was inspired by https://www.instagram.com/therealhacksaw/.

The original enclosure design, assembly instructions and photographs are credited to the original author.

### Micro Radar YBG

Enhanced and maintained by https://github.com/frenchkqc.

This fork adds the ESP32-C3 hardware adaptation, expanded aircraft visualization, colored flight trails, kilometre-based radar scaling, local airport markers, BOOT-controlled flight details and ADSBDB route integration.

### Flight-data providers

- [OpenSky Network](https://opensky-network.org)
- [ADSBDB](https://www.adsbdb.com/)

Thanks to the open-source developers and aircraft-data contributors who make hobbyist projects like this possible.

**Built and customized in Saguenay, Québec, Canada. 🇨🇦**
