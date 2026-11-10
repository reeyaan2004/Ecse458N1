# BUILDING MANAGEMENT DASHBOARD 
## 1. Requirements

| Requirement | Details |
| --- | --- |
| Operating system | **Windows 11**, **macOS**, or **Arch Linux** (other recent Linux distributions should work too) |
| **Node.js** | **20.19 or newer**; a current **LTS release** is recommended |
| **npm** | Installed with Node.js on Windows/macOS; installed separately with `pacman` on Arch |

### Dependencies 

| Package | Purpose | Version range in project |
| --- | --- | --- |
| `react` | User interface | `19.0.0` |
| `react-dom` | Renders React in the browser | `19.0.0` |
| `lucide-react` | Sidebar and interface icons | `0.468.0` |
| `three` | 3D building geometry, lighting, and OrbitControls | `^0.180.0` |
| `vite` | Development server and production build | `6.0.5` |
| `@vitejs/plugin-react` | React support in Vite | `4.3.4` |

To install *every dependency*, from the /Dashboard directory simply run:

```bash
npm install
```
## 2. Download and extract

1. Download the project ZIP and extract it.
2. Open the extracted **`building-dashboard`** folder in VS Code (**File → Open Folder**) or another editor.
3. Open a terminal *in that folder*. It must contain `package.json` and `src/`.
4. Follow the instructions for your operating system below.

If you're already in the `building-dashboard` directory and have installed Node.js, you can skip straight to:

```bash
npm install
npm run dev
```

Open the **Local** address printed in the terminal to view the website. 

## 3. Windows 11 setup

Use **PowerShell**, either from Windows Terminal or VS Code (**Terminal → New Terminal**).

**A. Install Node.js (includes npm)**

```powershell
winget install --id OpenJS.NodeJS.LTS --exact
```

Alternatively, download the **LTS** installer from <https://nodejs.org/>. If Node.js is newly installed, **close and reopen** VS Code/the terminal so your `PATH` updates.

**B. Verify the installation**

```powershell
node --version
npm --version
```

Both commands should print version numbers.

**C. Open the project folder**

For example, if you extracted it to Downloads:

```powershell
cd "$HOME\Downloads\building-dashboard"
```

Adjust the path to where you extracted the ZIP. Check that `package.json` is in this folder.

**D. Install dependencies and start the website**

```powershell
npm install
npm run dev
```

Open the `Local` URL printed by Vite in your browser.

**PowerShell note:** If you see an error such as *“npm.ps1 cannot be loaded because running scripts is disabled”*, use `npm.cmd` instead (no execution-policy change required):

```powershell
npm.cmd install
npm.cmd run dev
```

## 4. macOS setup

Use **Terminal** or the VS Code integrated terminal.

**A. Install Node.js (includes npm)**

With Homebrew:

```bash
brew install node
```

If you don't use Homebrew, install the Node.js LTS version from <https://nodejs.org/>.

**B. Verify**

```bash
node --version
npm --version
```

If you installed Node.js just now, restart your terminal if necessary.

**C. Go to the project folder**

```bash
cd ~/Downloads/building-dashboard
```

Change the path if the ZIP was extracted elsewhere. You can also open the folder in VS Code and use its terminal.

**D. Install and run**

```bash
npm install
npm run dev
```
## 5. Arch Linux setup

Use your preferred terminal.

**A. Update package databases/system and install Node.js plus npm**

```bash
sudo pacman -Syu nodejs npm
```

Arch packages `nodejs` and `npm` separately, so install **both**.

**B. Verify**

```bash
node --version
npm --version
```

**C. Go to the project folder**

```bash
cd ~/Downloads/building-dashboard
```

Change the path if your extracted project is elsewhere.

**D. Install and run**

```bash
npm install
npm run dev
```

**Tip:** Do **not** run `sudo npm install` inside this project. `npm install` should work as your normal user.

## 6. Running, stopping, and building

Run these commands from the directory containing `package.json`. They work on **Windows, macOS, and Arch Linux**.

| Command | What it does |
| --- | --- |
| `npm install` | Installs the packages from `package.json` (run on first setup or after dependencies change) |
| `npm run dev` | Starts the Vite development server; open the URL it prints |

- **To stop** the development server: press **Ctrl+C** in the terminal where it is running.
- **To restart** later: open the project directory and run `npm run dev` again; you generally do **not** need to reinstall packages.
- If port `5173` is busy, Vite may choose another port. **Use the address shown in your terminal.**

## 7. Pages and project structure

The dashboard is currently organized as follows: 

```text
building-dashboard/
├── package.json            # npm dependency list and run commands
├── README.md               # Setup instructions (this file)
├── index.html              # Main React HTML entry
├── vite.config.js          # Vite configuration
├── .gitignore              # Excludes node_modules/, dist/, etc.
├── preview.html            # Standalone browser preview
├── preview.js              # Standalone preview code
├── public/
│   └── building-scene.png  # Static building artwork, without a Live badge
└── src/
    ├── main.jsx            # React pages, buttons, navigation, UI behavior
    ├── data.js             # Hardcoded demo sensors and logs
    └── styles.css          # Theme, layout, responsive design, Live styling
```

**To customize the dashboard:**

- Change demo sensor readings and log entries in `src/data.js`.
- Change the visual theme/layout in `src/styles.css`.
- Change navigation, interactions, or HTML elements in `src/main.jsx`.
- Replace `public/building-scene.png` if you have a different building rendering.
- The independent, disabled **Live** button is implemented in `src/main.jsx` and styled with `.live-indicator` in `src/styles.css`. It is **not** part of the PNG.
- `preview.js` implements the standalone preview separately; changes made only to React components may **not** automatically appear in `preview.html`.

## 8. Future database / MQTT integration (not implemented)

For a real sensor dashboard, a possible architecture is:

```text
DECT NR+ sensor nodes
       ↓
Wirepas sink + Raspberry Pi gateway
       ↓
Mosquitto MQTT broker
       ↓
Python MQTT subscriber / backend (future component)
       ↓
PostgreSQL or another database (future component)
       ↓
HTTP API / WebSocket (future component)
       ↓
React dashboard (this project)
```

The current website **does not include** that backend or a database connection. 

## 3D building viewer (Home)

The Home page now uses `src/Building3D.jsx` with Three.js, replacing the static building picture.

- Drag with your mouse (or one finger) to rotate the building.
- Scroll (or pinch) to zoom.
- Click/tap any green 3D marker to open the existing sensor detail drawer.
- Geometry, grey materials, roof and stairwell: edit `src/Building3D.jsx`.
- Viewer background, height, helper text: edit `src/styles.css`.
- The building is a **procedural approximation** of the existing dashboard image, not a verified Trottier CAD/Blender model. For architectural fidelity, replace its primitives with a `.glb` model using `GLTFLoader`.
- Data remains simulated; the status badge says `Demo` rather than claiming real sensor telemetry.

After changing the dependency list, run `npm install` in the project folder (this will also update `package-lock.json`), then `npm run dev`.
