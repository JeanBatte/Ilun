<p align="center"><img src="pet/logo/ilun-a-dark.png" alt="Ilun" width="320"></p>

# Ilun

Ilun is a small pixel-art companion that lives on a desk. It runs on a cheap ESP32 touchscreen board, grows up over time, plays mini-games, earns new rooms for its house, and reacts to what [Claude Code](https://claude.com/claude-code) is doing on your computer.

The same companion also lives in the browser: a simulator mirrors the device, and a creator lets you design your own animal, its two human friends and the colours of its house.

<p align="center">
  <img src="pet/docs/home.png" alt="The companion at home during the day" width="32%">
  <img src="pet/docs/game.png" alt="A mini-game" width="32%">
  <img src="pet/docs/evening.png" alt="Evening, while Claude Code is working" width="32%">
</p>

## Where things stand

Updated December 2026.

### Done

Working and tried, on the prototype or in the simulator:

- the companion's life, care, mini-games, seven rooms and family scenes
- the Claude Code link, Wi-Fi setup, real time and over-the-air updates
- the back LED glow, the BOOT button, Bluetooth provisioning and screen dimming in a dark room
- the simulator and the creator, with seven species
- in the creator, a photo of your animal or a few words fill the settings in, and more words retouch the result. A vision model hosted by Cloudflare reads them through the relay and answers with settings only, no image is generated. Tried on the site with written requests and with a photo taken from an Android phone
- freer characters: six fur patterns for every species (stripes, tortoiseshell, spots, mask, bicolour, patch) with their own colours, a belly colour, six forehead marks and seven things to wear (bow, flower, crown, beanie, glasses, collar, scarf). The model picks them too, from a photo or a description. Tried in the browser only
- freer people: the two human characters are built from layers, with seven haircuts including a bald head, a beard, rosy cheeks, glasses, four outfits (tee, sweater, dress, shorts), a motif on the top (heart, star, stripes) and five things on the head (beanie, cap, crown, bow, flower), each in its own colours. The model sets them from a description. Tried in the browser only, not on the device
- free places: each of the seven places can be rebuilt as anything, inside or outside, a forest, a mountain, a beach, a workshop. A place is a short list of shapes (trees, peaks, a tent, furniture, windows, plain blocks) with a sleeping corner that keeps its spot, and it stays under 200 rectangles, the size of the rooms the device already draws. There are 44 shapes, among them a cactus, a snowman, a boat, a bench, a streetlamp, a tower block, a fireplace, a television, a bathtub and an aquarium. You add, colour, resize and drag the shapes, or describe the place and the model composes it. A photo sent from the places tab is rebuilt as a place with the closest shapes; this was tried with drawn test pictures, not yet with real photos. A new companion starts with seven neutral places. Tried in the browser only, a device still shows its built-in rooms
- a finer grooming animation, and family visits every 10 to 20 minutes awake. A touch on the screen brings someone within a minute when nobody has come for five minutes, and a doorbell rings when a visit starts. Tried on the prototype
- the firmware version shown on the splash screen, and a `STAT` line over serial or UDP that tells why the light or the visits stay quiet. Tried on the prototype
- lights left off no longer keep the companion asleep for good: it wakes by itself in the morning, or three hours after a daytime switch-off
- shop objects: a travel crate, a litter box, a toy, a kibble robot and a cat flap
- the garden notebook: small creatures pass through the garden, catch them with a tap
- visits between two simulators on the neighbours page (`duo.html`): travel, recall, stroking the visitor, shared snack, ball game
- memories: a companion remembers its friends, their family and the place it saw, and brings them up later on its own
- in the simulator: real weather outside the windows, seasons in the garden and in the length of the day, birthdays and a few feast days, an album of good moments, a night light mode, and two more things to do with a visitor: a gift and a five round reaction game played on both screens

### Waiting for tests

Written and installed on the prototype, but not yet seen working on real hardware:

- visits between two devices over ESP-NOW, with interactions and memories (needs a second board)
- the shop objects, the garden notebook and its resident on the device screen (the prototype has not unlocked them yet)
- sounds on the speaker connector
- backup of the companion to a microSD card
- weather, seasons, birthdays, the album and the night light on the device, and the settings page served by the device
- English on the device screen, the companion's own name in its sentences, and the code that opens the settings page
- several remembered Wi-Fi networks, and birthday reminders ahead of the day
- the apps: the Android one installs, runs the creator and moved a companion to a device and back; the macOS one starts; the Windows one is untested
- friends at a distance: tried between two simulators through the relay, not yet between two phones
- travelling between screens: tried between two browser profiles on one computer, not yet between a phone and a computer
- travelling to and from the device: tried on a real device with an Android phone, from the app and from the site in Chrome, there and back, and once with the rescue button of the settings page
- the gift and the two player game between two devices (needs a second board)

### To do

Good places to start if you want to contribute:

- sending the visitor's artwork between devices, so companions of different species see each other as they are
- the same English texts and companion name in the simulator, which still speaks French and says Ilun
- loading a companion designed in the creator onto a device (today the firmware ships with one built-in character)
- accounts, so a companion follows you between browsers and devices
- other languages for the on-screen text: add a column to `pet/i18n.py`
- a printable case (a first design exists, not yet printed)

Design rules that shaped everything:

- Always positive. The companion is never sad for long, never punished, and never dies. When it gets very old it is simply reborn.
- Surprises stay surprises. Part of the fun is discovering what it does, so rare events are deliberately not listed here. Read `pet.h` if you want spoilers.
- The on-screen language is French, with English as a choice on the device. Code, file names and this documentation are in English.

This is a working prototype built for one household. It is shared so that anyone interested can pick it up, adapt it or build on it.

## What it does

| Area | Details |
| --- | --- |
| Life | Four needs (food, energy, mood, cleanliness), four life stages from baby to elder, a personality made of five traits that drift with how you treat it |
| Care | Feeding, bath, herbal tea, praise, lights out, gentle discipline |
| Games | Four mini-games played on the touchscreen |
| House | Seven rooms bought with embers, the in-game currency earned by playing and caring; day and night versions follow the real time |
| Shop | Besides rooms, five objects that each make life easier: a travel crate, a litter box, a toy, a kibble robot and a cat flap |
| Garden | Small creatures pass through the garden from time to time. Tap one before it leaves and it joins a field notebook to complete, with a few very rare finds. Which ones is for you to discover |
| Family | A second cat and two human characters drop by for short scenes, at least once every 30 to 60 minutes awake |
| Friends | With the travel crate, a companion can travel to a nearby device, stay a few minutes and come back. The host can stroke the visitor, share a snack or play ball with it. Both keep memories of the visit and bring them up later on their own |
| Outside | With a town set in the settings, the windows and the garden show the real weather, and the companion comments on it. The garden and the length of the day follow the seasons. |
| Dates | Birthdays entered in the settings, and a few feast days, are celebrated on the day. A birthday is also announced on the Monday of its week, then the morning and the evening before. |
| Album | A page that keeps the good moments: new rooms, first meetings, finds in the garden. |
| Night light | An option that dims the screen at night and lets the back LED breathe slowly. A touch wakes the screen. |
| Claude Code | The companion shows when Claude is working, waiting for you or done, with speech bubbles and a glow on the back LED: a violet pulse while Claude works, an amber blink while it waits for you |
| Connectivity | Wi-Fi setup from a captive portal or over Bluetooth, time from NTP, over-the-air firmware updates |

## Hardware

The firmware targets the ESP32-2432S028R, widely sold as the "Cheap Yellow Display" (CYD): an ESP32 with a 320x240 resistive touchscreen, an RGB LED, a light sensor, a microSD slot and a speaker connector.

| Function | Pins |
| --- | --- |
| Display (HSPI) | MISO 12, MOSI 13, SCLK 14, CS 15, DC 2, backlight 21 |
| Touch XPT2046 (VSPI) | IRQ 36, MOSI 32, MISO 39, CLK 25, CS 33 |
| RGB LED (active low) | R 4, G 16, B 17 |
| Light sensor | 34 |
| Speaker | 26 |
| microSD | CS 5, SCK 18, MISO 19, MOSI 23 |
| BOOT button | 0 |

The main build is `lab`: the full companion, with everything that uses the hardware around the screen. It is the default environment and targets the ILI9341 display.

Boards sold under the same name ship with different display controllers, so there are three lighter environments without those hardware features. If the picture is white, washed out or has wrong colours, try another one.

| Environment | Display driver | Features |
| --- | --- | --- |
| `lab` (default) | ILI9341 | Full |
| `cyd_b` | ILI9341 | Light |
| `cyd` | ILI9341, alternative init | Light |
| `cyd2usb` | ST7789 | Light |

## Building and flashing

You need [PlatformIO](https://platformio.org/). Dependencies are fetched on the first build.

```bash
cd pet/firmware
cp secrets.example.ini secrets.ini
pio run -e lab -t upload
```

`secrets.ini` holds the password that protects over-the-air updates. Choose your own; the file is ignored by git.

Once the board has joined your Wi-Fi it answers as `ilun.local`, and later updates no longer need the cable:

```bash
pio run -e lab_wifi -t upload
```

The light build uses `cyd_b` and `cyd_b_wifi` in the same way.

### Full build

The `lab` and `lab_wifi` environments are the main build. On top of the light build they add (see `src/lab.h`):

- glow on the back LED following Claude Code activity
- BOOT button: short press turns the screen off or on, a three second press opens Wi-Fi setup
- Wi-Fi provisioning over Bluetooth LE, protected by a six digit passkey shown on screen
- screen dimming in a dark room using the light sensor
- sounds on the speaker connector
- backup of the companion to a microSD card
- two nearby devices discover each other over ESP-NOW and their companions visit each other

The first four have been tested on the prototype. See [Where things stand](#where-things-stand) for the rest.

### Settings page

Once the board is on your Wi-Fi, open `http://ilun.local` from a phone or a computer on the same network. Android phones often cannot find `.local` names: use the board's IP address instead. The page sets the companion's name, the names of its two humans, the town used for the weather, birthdays and the night light. The page also sets the language, French or English, and lets you remove a line from the album.

The page opens with a four digit code shown on the device, in the Wi-Fi panel, next to the address to type. The code changes at every start, and again after five wrong tries, which also close the page for a minute. This keeps a guest on your network from changing things by accident. It is not strong security: the page is plain HTTP, so keep the board on a network you trust.

The town is turned into coordinates by your browser and stored rounded to two decimals. The board then asks [Open-Meteo](https://open-meteo.com/) for the current weather every half hour. No town, no request.

### Wi-Fi networks

The device remembers up to four networks, for example home, the office and a phone's hotspot. At start it looks for the ones in range and joins the strongest. If the network is lost for a while, it looks again. Add a network from the Wi-Fi panel on the screen, with "Add a network": the setup page and Bluetooth both work, as for the first one. The settings page lists the remembered networks and can forget one.

### Visits between devices

Each device broadcasts a short hello every 15 seconds with its companion's name. A companion that owns the travel crate can ask a neighbour for a visit, either on its own or from the Trips panel behind the crate button. The neighbour accepts if it is free, and declines politely if it is asleep, playing or busy.

The traveller then leaves its own screen in the crate, appears on the other one for about three minutes, and comes home. Touching the traveller's empty screen calls it back early. Coming home never depends on the other device: the return is timed locally, so a companion cannot get lost.

While the visitor is there, the host's button bar offers a shared snack and a ball game, and stroking the visitor makes it purr. When the visitor leaves, the host tells the other device what happened, and the traveller comes home talking about it.

Each companion remembers its last few friends: their name, the names of their family, the room where they met, what they did together and how many times they have met. From time to time it brings one of these memories up on its own, mentions the place it saw, or asks whether it can go back. The request carries the traveller's life stage and its 16 colour palette, together with the names of its family, so the host draws it with its true colours when both devices run the same species. With different species the host falls back to a stand-in, because a device only stores the artwork of its own companion.

Both devices must be on the same Wi-Fi channel, which in practice means the same network. The device name is set with the `NAME` message of the link protocol.

## First start

With no Wi-Fi configured the board opens an access point named `Ilun` and shows the steps on screen. Connect to it, pick your network on the page that opens, and the board joins your Wi-Fi. Wi-Fi is optional: without it the companion still lives, it only loses the real time of day, updates over the air and the Claude Code link over the network.

Settings (brightness and clock, plus sound and glow in the full build) are behind the `i` button on the screen.

## Claude Code link

`pet/link/ilun_link.py` is a small daemon with no dependencies on macOS and Linux (`pyserial` on Windows). It watches a state file and forwards it to the board over USB serial or Wi-Fi.

1. Merge the hooks from `pet/link/claude-settings.json` into your `~/.claude/settings.json`. They write `work`, `wait` or `idle` to `~/.ilun/etat` as Claude Code starts working, asks for you, or stops.
2. Run the daemon:

```bash
python3 pet/link/ilun_link.py
```

It finds the board on its own. Use `--port` or `--host` to point it somewhere specific.

The protocol is one text line per message, identical over serial (115200 baud) and UDP port 4210:

| Message | Meaning |
| --- | --- |
| `PING` | The board answers `PONG ilun 5` |
| `C:work` | Claude is working |
| `C:wait` | Claude is waiting for the user |
| `C:error` | Something needs attention |
| `C:idle` | Nothing in progress |
| `NAME Mochi` | Full build: sets the name shown to other devices |
| `WX 3`, `SEASON 0`, `DATE 25 12` | Full build: force the weather (0 clear to 5 storm), the season (0 winter to 3 autumn) or the day, to try them out. `WX -1`, `SEASON -1` and `DATE 0` go back to normal |

Anything able to send these lines can drive the companion, so the link is easy to adapt to other tools.

## The apps

The site is online at https://ilun.akazias-it.com and can be added to the home screen of a phone or a tablet. From the browser, setting up a device over Bluetooth is not available on every phone: the apps do it everywhere. Bringing a companion from a device into the browser worked in Chrome on Android; other browsers may refuse to talk to a device on the local network.

The same site is wrapped as an Android app, a Windows app and a macOS app. An iOS project is generated by `npm run ios` and is built and signed with Xcode. They are on the [releases page](https://github.com/JeanBatte/Ilun/releases).

| File | What it is |
| --- | --- |
| `Ilun-x.y.z.apk` | Android 8 or later. A test build signed with a debug key, to install by hand. |
| `Ilun-x.y.z.exe` | Windows, 64 bit, portable: one file, nothing to install. Not signed, so Windows asks before running it. |
| `Ilun-x.y.z-mac-apple-silicon.dmg`, `Ilun-x.y.z-mac-intel.dmg` | macOS. Not signed by Apple: the first time, right-click the app and choose Open, or allow it in System Settings, Privacy and Security. |

Both hold the creator, the simulator and a "My devices" section. That section sends a Wi-Fi network to a device over Bluetooth, with the companion's name and language if you wish, and opens the settings page of a device that is already on the network.

To build them, with Node, a JDK and the Android SDK installed:

```bash
cd app
npm install
npm run android
npm run windows
npm run mac
npm run ios
npm run web
```

`npm run desktop` opens the desktop app without packaging it. The Android project is generated in `app/android` and is not tracked.

## Travelling between screens

A companion lives in one place at a time. To take it from a phone to a computer, or back, you make it travel: on the home page, "Faire voyager" packs its whole life (look, family, house, age, memories, settings and friend card) and shows a twelve character ticket. Entering the ticket on the other screen makes the companion arrive there and carry on where it left off. Its old home shows an empty room until then, and you can call it back as long as nobody has welcomed it.

The suitcase goes through the relay, encrypted in the browser with a key derived from the ticket, so the relay stores it without being able to read it. The relay hands it to one taker only and erases it on arrival; an unclaimed suitcase is erased after thirty days and the companion is back where it started.

The device's companion can travel too. In the same "Voyager" box you give the device's address and its page code, and its companion comes to live in the app; the device then shows an empty room with a note. "Retourner sur l'appareil" sends it back with what it lived meanwhile. This trip is direct, over the local network, and does not use the relay. For now only a companion that came from a device can go to one, and the device's settings page can bring it back as it left if the phone is lost.

## Friends at a distance

Two companions can be friends without being on the same network. Each companion gets a friend card with an eight character code. You give the code to someone you know, they enter it, and both sides accept. There is no directory and no search, so nobody finds you by chance.

Friends then show up in the Trips panel when both are open, and visits work as between two neighbouring devices: stroking, snack, ball, gift, duel. When the friend is away, a companion can leave a visiting card instead. Companions only exchange these fixed gestures. There is no free text and no picture, which is what keeps this safe for children and free of moderation.

The relay in `relay/` is a small Cloudflare Worker with one Durable Object per companion. It stores the code, the companion's name and look, its friends and the pending visiting cards. It never sees an e-mail, a person's name, a location or the names of the companion's family, and it forwards visit signals without keeping them. A card unused for six months deletes itself. `pet/privacy.html` says all this to users in plain words.

To run your own relay:

```bash
cd relay
npx wrangler deploy
```

Then put its address in `RELAY` at the top of `pet/friends.js`. Friends work in the apps and on the website for now. Devices do not talk to the relay yet.

## The website

The site is static: no build step, no server code, and everything is stored in the browser's local storage. Only the optional friends and travels go through the relay.

```bash
python3 -m http.server 8765 --directory pet
```

Then open `http://localhost:8765`.

| Page | Role |
| --- | --- |
| `index.html` | Your companions, and Wi-Fi provisioning of a device over Web Bluetooth |
| `simulator.html` | The device in the browser, with the same rules as the firmware |
| `duo.html` | Two simulators side by side that talk to each other like two neighbouring devices, to try visits without hardware |
| `places.js` | The shapes of the free places and the builder that turns a place into the rectangles of a room |
| `editor.html` | The creator: a photo or a few words that fill the settings in, species, colours, fur patterns, markings, things to wear, the two human characters with their haircuts and outfits, the second companion, room colours and furniture, free places. Changes save as you go and an Apply button confirms them |
| `friends.html` | Friend cards, requests and the list of friends |
| `travel.js` | Packs, encrypts and moves a companion from one screen to another |
| `privacy.html` | What stays on your side and what goes online |

Seven species are available: cat, dog, rabbit, mouse, bird, iguana and spider.

<p align="center"><img src="pet/docs/creator.jpg" alt="The creator" width="48%"> <img src="pet/docs/species.png" alt="The seven species" width="48%"></p>

## How it is built

### Firmware

`main.cpp` handles the screen, touch, menus, games, Wi-Fi and the link. `pet.h` is the companion itself: needs, traits, ageing, and what it decides to do next. It has no dependency on the display, which is why the simulator can follow the same rules.

The screen is drawn in six horizontal bands of 40 pixels through a single sprite buffer, so a full 16-bit frame never has to fit in RAM.

Artwork is stored as 4-bit indexed sprites with a 16 colour palette per character, run-length encoded (`*_z.h`). This divides their size by about four and leaves room for two firmware slots, which over-the-air updates require.

Rooms are not bitmaps: each one is a list of coloured rectangles with a mode (normal, sky, day only, night only, lamp glow), which makes them tiny and lets the night version be computed.

<p align="center"><img src="pet/docs/rooms.png" alt="The seven rooms" width="70%"></p>

The companion is saved in NVS flash.

### Art pipeline

All artwork is generated by Python scripts using only the standard library. There are no hand-edited image files.

| Script | Produces |
| --- | --- |
| `make_pet.py` | The main character: every pose, species and life stage |
| `family.py` | The second cat and the two human characters |
| `people.py` | The layers of the two human characters for the creator: bodies and outfits, haircuts, motifs, hats |
| `export_firmware.py`, `export_iansa.py` | C headers for the firmware |
| `compress.py` | Run-length encoded headers, to run after any export |
| `decor.py` | The seven rooms, for both the firmware (`decor.h`) and the site (`decor.js`) |
| `objects.py` | Small objects such as food and game items |
| `editor.py` | The recolourable sheets used by the creator (takes several minutes) |
| `sheet.py` | Contact sheets of the rooms, for visual checks |
| `logo/logo.py`, `logo/akazias.py` | The logo and the boot screen |
| `i18n.py` | The French to English phrase table of the firmware (`i18n_table.h`), to run after changing a sentence |

Run them with `python3 -I` from the `pet` directory. Preview images go to `pet/previews/`, which is not tracked.

### Repository layout

```
pet/
  firmware/        PlatformIO project
  link/            Claude Code link daemon and hook example
  editor/          Sheets and scripts used by the creator
  docs/            Screenshots for this page
  family/ stages/  Character sheets used by the simulator
  logo/            Logo sources and renders
  *.html *.js      The website
  *.py             The art pipeline
app/               Android, Windows and macOS wrappers around the website
relay/             Cloudflare Worker that links friends at a distance
```

## License

MIT, see [LICENSE](LICENSE). This covers the code and the artwork in this repository.

## Credits

Made by Akazias IT. Ilun is named after a real black cat.
