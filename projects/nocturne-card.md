---
title: Nocturne Tile & Pill Card
description: One Home Assistant card for every glass tile, lights, climate, media, weather, people, a clock, a floating menu and more. Try it in your browser first.
---

# Nocturne Tile & Pill Card

One Home Assistant card for every glass tile on a dashboard: lights, switches, fans, covers, climate, media players, weather, locks, vacuums, people, a clock, a floating menu and more. You pick a **kind**, pick an **entity of that kind**, and set the options. The entity picker only offers entities of the right type, so a Light card only lists lights.

<div class="kh-meta">
  <a class="primary" href="https://my.home-assistant.io/redirect/hacs_repository/?owner=thekiwismarthome&repository=nocturne-card&category=plugin">Open in HACS</a>
  <a href="/demos/nocturne-card/" target="_blank">Demo full screen</a>
  <a href="https://github.com/thekiwismarthome/nocturne-card">nocturne-card on GitHub</a>
  <a href="https://github.com/thekiwismarthome/nocturne-card/releases">Releases</a>
</div>

## Try it first

This is the real card, running in your browser against a pretend Home Assistant. Tap a light, drag a slider, press and hold a light for its colour wheel, turn the dial on the air conditioner, skip a track, try the floating menu at the bottom. Change the switch style and the tile width at the top to see how it behaves on a phone.

<DemoFrame src="/demos/nocturne-card/" :height="2900" title="Nocturne Tile & Pill Card demo" />

::: info What the demo is
The same `nocturne-card.js` file you install, with made-up entities that answer taps. In your own Home Assistant the info button opens the usual more-info dialog; here it shows a message. The glass look is made for the Nocturne themes and falls back to your own theme's colours, so it still looks fine on any other theme.
:::

## Floating menu

A menu that floats over the dashboard, to the right of the sidebar and below the header. Choose one of six styles, put it on any edge (with a different edge on phones), and set the animation to **Full**, **Light** or **Off** for slower devices. Leave the buttons empty to list the dashboard's own pages, or add your own pages and actions. [Try it in the demo](#try-it-first).

| Style | Look |
| --- | --- |
| Orb | The chosen button lifts out as a glowing ball. |
| Liquid | A highlight stretches across to the new button. |
| Growing pill | The chosen button opens out to show its name. |
| Dock | Buttons swell under your finger or pointer, and hop when chosen. |
| Notch | The chosen button rises out of the bar, joined to it by light in its own colour, as a **swell** or a **melt**. Sliders set how far it rises and how strong the glow is. |
| Bloom | One round button that fans the others out, and closes by itself after a few seconds. |

```yaml
type: custom:nocturne-card
kind: menu
menu_style: notch        # orb (default) | liquid | pill | dock | notch | bloom
animation: full          # full | light | off
edge: bottom             # bottom | top | left | right
items:                   # leave out to show the pages of this dashboard
  - name: Home
    icon: mdi:home
    path: /lovelace/home
  - name: Movie
    icon: mdi:movie-open
    action: { action: perform-action, perform_action: scene.turn_on, target: { entity_id: scene.movie } }
```

Add the card to each page that should show the menu, and put it last.

## A simpler editor

- Only the options that change something with your current choices are listed.
- Pick the main entity and the related sensors from the same device (battery, bin full, range and so on) are filled in. Each list shows that device's own entities first, and anything you choose yourself is kept.
- Small tiles can show a **large, see-through icon** behind the text, and hide their name.
- Most cards can have a **transparent background**.

## The big switch

Light, switch, fan and compact climate tiles can swap the small corner toggle for a big switch on the bottom edge. Choose **Slot**, **Tab** or **Overlap** in the card editor, then slide the switch anywhere along the edge, from flush left to flush right, and tune the gap and the corner softness.

![Slot, tab and overlap switch styles](/nocturne-card/preview-switch.png)

The switch, its gap, the corners and the text shrink with the tile, so it stays in proportion on a phone as well as on a wall tablet.

```yaml
type: custom:nocturne-card
kind: light
entity: light.lounge
switch_style: slot       # standard | slot | tab | overlap
switch_position: 50      # 0 (left edge) to 100 (right edge)
switch_gap: 6            # px, 0 to 20
switch_softness: 12      # px, 0 to 24
```

## Everything on one page

![Light, switch, fan, cover, sensor, lock, vacuum, people and vehicle tiles](/nocturne-card/preview-tiles.png)

## Install

<div class="kh-steps">
<div>

### Add it to HACS
Click **Open in HACS** above. Or in HACS choose **⋮ → Custom repositories**, paste the address and pick the type **Dashboard**.

```text
https://github.com/thekiwismarthome/nocturne-card
```

</div>
<div>

### Download it
Open **Nocturne Tile & Pill Card** in HACS, press **Download**, then hard-refresh the browser (Ctrl+Shift+R). HACS adds the dashboard resource for you.

</div>
<div>

### Add a card
In the dashboard editor choose **Add card → Nocturne Tile & Pill Card**, pick the kind first, then the entity.

```yaml
type: custom:nocturne-card
kind: light
entity: light.lounge
```

</div>
</div>

Needs Home Assistant 2024.8 or newer. The current release is `2026.12.1`. To install by hand, copy `nocturne-card.js` from the [latest release](https://github.com/thekiwismarthome/nocturne-card/releases) into `config/www/` and add `/local/nocturne-card.js` as a JavaScript module resource.

## The kinds

| Kind | Entities | What you get |
| --- | --- | --- |
| `light` | `light.*` | Toggle and brightness slider. Hold for a colour wheel popup, or use the full colour wheel card (`variant: wheel`). |
| `switch` | `switch`, `input_boolean`, `valve` | Toggle tile with an accent colour. |
| `fan` | `fan.*` | Spinning icon and a speed slider. |
| `cover` | `cover.*` | Open, stop, close and a position slider. |
| `sensor` | `sensor.*` | Big temperature with a humidity bar, or a plain value. |
| `climate` | `climate.*` | The glass dial with mode and fan menus, or a compact tile. |
| `media` | `media_player.*` | Transport and volume. Choose which players it offers, pin one, and start on the player that belongs to this device. Artwork can be the background. |
| `alarm` | `alarm_control_panel.*` | Glows with the alarm state, with lock, door, presence and camera chips and arm and disarm buttons. |
| `lock` | `lock.*` | Green when locked, amber when unlocked, with the battery. |
| `vacuum` | `vacuum.*` | Battery ring, status, bin state, Start, Pause and Dock. |
| `vehicle` | `sensor.*` | Battery ring and bar, range, locked and charging. |
| `plants` | `plant.*` | One row per plant: OK or needs attention. |
| `appliance` | `sensor.*` | Time remaining for a washer, dryer or dishwasher. |
| `safety` | `binary_sensor.*` | One dot per smoke alarm, pulses red on smoke. |
| `weather` | `weather.*` | Now and today, next 24 hours, 7-day forecast and details, with animated icons. |
| `camera` | `camera.*` | A still image with a Live badge. |
| `person` | `person.*` | One person: avatar ring, where they are, distance from home, phone battery. |
| `family` | `person.*` | Everyone in one row, with "2 of 4 home". |
| `actions` | `scene`, `script`, `button` | A grid of round buttons. |
| `clock` | none | Digital or analogue, for any time zone. Warm by day, cool at night, with the weather, a next-alarm chip and a timer countdown. Small, wide or slim. |
| `menu` | none | The [floating menu](#floating-menu). |
| `shortcut` | none | A tile that runs any tap action: go to a page, play a radio station, call a script. It can be a picture button. |
| `chores` | none | One child's chore progress and stars, from [KSH Family Hub](/projects/ksh-family-hub). |
| `intercom` | none | A tile for the Kiosk Satellite / ESPHome intercom, to ring another screen. |

Every card also has a **background image** option (image, opacity, size, position, blur in half pixel steps, and a darken switch) and the usual name, icon (which you can switch off), tap and hold options. Small tiles are square by default, so a row of them lines up like a grid whatever the screen width.

The [README on GitHub](https://github.com/thekiwismarthome/nocturne-card#readme) lists every option with YAML examples.

## Not included yet

- The weather radar map, tides and weather warnings panels.
- The full music player in the media card needs a separate `nocturne-music-card` resource, which is not published yet. Without it you get the compact media tile.
