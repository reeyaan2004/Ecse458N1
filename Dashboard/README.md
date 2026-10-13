# Building Management Dashboard

A runnable React + Vite recreation of the three reference screenshots.

## Open immediately without installing anything

Unzip the project and double-click **`preview.html`**. This standalone browser version reproduces the pages and interactions without npm or a development server. It shares the same stylesheet, building render, and demo records as the React source.

## Run the React version locally

Requirements: Node.js 20+ and npm.

```bash
npm install
npm run dev
```

Open the URL printed by Vite (usually **http://localhost:5173**).

## Pages

- **Home** (`/#home`): green navigation shell and the exact building visualization cropped from your supplied screenshot. Clicking a floor's green marker opens its sensor information.
- **Analytics** (`/#analytics`): screenshot-matched grid of 20 device cards with online, warning and offline states. Click a card to inspect a sensor.
- **Network** (`/#network`): 80-row, searchable event log table styled after the screenshot. Click a row to inspect the related sensor.
- **Settings** (`/#settings`): basic preference controls.

Navigation, search, sensor inspection dialogs, notification menu, and responsive layout work. The URLs can be opened directly, refreshed and shared.

## Data and 3D integration

**Important:** all sensor readings and logs are currently *demo data*, copied from (or filled in to resemble) the supplied screenshots. They are **not** live readings from the actual Raspberry Pi, MQTT broker or Wirepas gateway. Replace or populate `src/data.js` from your data ingestion API to connect real readings.

The home building is an **image of the supplied building**, with the original baked-in Live badge removed. The new **Live** pill is its own non-interactive HTML/CSS status indicator overlaid at the bottom-right of the building view. The building is not a navigable Three.js model. That gives visual fidelity, but you will need a GLB/GLTF model if you want orbit, pan, zoom, or selectable 3D floors. The `.building-viewport` section of `src/main.jsx` is the place to replace the static image with a React Three Fiber scene.

## Build for deployment

```bash
npm run build
```

Deploy the generated `dist/` directory to Vercel, Netlify or any static hosting provider. The application uses hash-based routes so it also works with static hosting without rewrites.

## Project structure

```text
public/building-scene.png   Reference building render (from screenshot)
src/main.jsx               React pages, navigation and interactions
src/data.js                Sensor and log demo data
src/styles.css             Pixel-oriented styling and responsive rules
preview.html / preview.js Standalone HTML/JS preview (no npm)
index.html                 React HTML entry point
vite.config.js             Vite config
```
