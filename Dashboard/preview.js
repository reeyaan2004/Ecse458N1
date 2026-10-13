/**
 * Screenshot-matched DEMO data.
 * Replace these arrays (or fetch them from an API) when connecting your real sensors.
 */
const locations = ['Lab A', 'Lab B', 'Warehouse', 'Server Room', 'Rooftop'];
const temps = [18.1,20.6,22.7,25.5,27.3,30.7,18.4,21.5,22.6,24.7,28.3,31.1,18.9,20.6,23.7,25.1,28.8,30.7,17.3,20.4];
const hums = [41.2,49.2,54.7,64,68.9,40.3,47.1,54.6,63.8,69.8,41.6,48.9,55.1,62.6,70,41.5,47.3,54.7,62,70.1];
const pres = [1008.3,1007.1,1011.3,1011.6,1013.9,1017.6,1018.1,1006.8,1010.1,1010.9,1013.9,1013.5,1015.9,1020.4,1005.8,1009.7,1010.7,1012.4,1015.2,1016.2];
const versions = ['v2.0.0','v2.1.3','v2.2.6','v2.3.0','v2.0.3','v2.1.6','v2.2.0','v2.3.3','v2.0.6','v2.1.0','v2.2.3','v2.3.6','v2.0.0','v2.1.3','v2.2.6','v2.3.0','v2.0.3','v2.1.6','v2.2.0','v2.3.3'];
const ages = ['5m ago','3m ago','8m ago','3m ago','5m ago','9m ago','9m ago','6m ago','5m ago','3m ago','3m ago','9m ago','1m ago','1m ago','6m ago','1m ago','3m ago','3m ago','3m ago','5m ago'];

const sensors = Array.from({ length: 20 }, (_, i) => ({
  id: `DEV-${1000 + i}`,
  name: `Sensor ${i + 1}`,
  location: locations[i % locations.length],
  temperature: temps[i],
  humidity: hums[i],
  pressure: pres[i],
  version: versions[i],
  lastSeen: ages[i],
  status: i === 8 ? 'warning' : i === 11 ? 'offline' : 'online',
}));

const screenshotReadings = [
  [15.9,41.3,1006.1],[21.3,49.6,1010],[25.1,57,1009.2],[26.3,66.9,1013],
  [24.8,66.1,1015.7],[28.4,39.3,1017.8],[16.6,49.4,1020.2],[22,51.8,1008.4],
  [21.6,61.7,1007.5],[24,70.7,1012.6],[29.7,41.4,1016.5],[32,48.2,1011.2],
  [19.6,57.6,1016.1],[19.2,63.6,1021.2],[24.9,71.2,1003.6],[25.8,44.9,1012.5],
  [26.8,49.8,1013],[29.1,58.4,1014.2],[18.1,61.1,1013.7],[20.2,67.3,1018.9],
];

const initialLogs = sensors.map((sensor, i) => ({
  id: `log-${i}`,
  time: '23:00',
  level: i === 11 ? 'error' : 'info',
  sensor: sensor.name,
  device: sensor.id,
  event: i === 11 ? 'Device unreachable' : 'Reading recorded',
  temperature: screenshotReadings[i][0],
  humidity: screenshotReadings[i][1],
  pressure: screenshotReadings[i][2],
}));

const logs = [
  ...initialLogs,
  { ...initialLogs[0], id: 'log-20', time: '22:00', temperature: 18.5, humidity: 42.8, pressure: 1008.9 },
  ...Array.from({ length: 59 }, (_, i) => {
    const sensor = sensors[(i + 1) % sensors.length];
    const hour = 22 - Math.floor((i + 1) / 20);
    return {
      id: `log-${i + 21}`,
      time: `${String(hour).padStart(2, '0')}:00`,
      level: sensor.status === 'offline' ? 'error' : sensor.status === 'warning' ? 'warning' : 'info',
      sensor: sensor.name,
      device: sensor.id,
      event: sensor.status === 'offline' ? 'Device unreachable' : sensor.status === 'warning' ? 'Threshold warning' : 'Reading recorded',
      temperature: Math.round((sensor.temperature + Math.sin(i * 2.4) * 2.2) * 10) / 10,
      humidity: Math.round((sensor.humidity + Math.cos(i * 2.1) * 1.6) * 10) / 10,
      pressure: Math.round((sensor.pressure + Math.sin(i * 1.1) * 1.1) * 10) / 10,
    };
  }),
];

const fmt = (v) => Number(v).toLocaleString('en-US', { useGrouping: false, maximumFractionDigits: 1 });

// Dependency-free preview: same design and demo records as the React source.
// Open preview.html directly without npm, Vite or a web server.
const iconPaths = {
  menu: '<path d="M4 6h16M4 12h16M4 18h16"/>',
  house: '<path d="m3 10 9-7 9 7M5 9v12h5v-7h4v7h5V9"/>',
  analytics: '<rect x="3" y="12" width="4" height="9" rx="2"/><rect x="10" y="7" width="4" height="14" rx="2"/><rect x="17" y="3" width="4" height="18" rx="2"/>',
  network: '<circle cx="12" cy="4" r="3"/><circle cx="5" cy="18" r="3"/><circle cx="19" cy="18" r="3"/><path d="M9.6 6.6 6.6 15.2m7.8-8.6 3 8.6M8 18h8"/>',
  settings: '<path d="M9.8 2h4.4l.6 2.4 2 .8 2.1-1.3 3.1 3.1-1.3 2.1.8 2L24 11.7v4.4l-2.5.6-.8 2 1.3 2.1-3.1 3.1-2.1-1.3-2 .8-.6 2.4H9.8l-.6-2.4-2-.8-2.1 1.3L2 20.8l1.3-2.1-.8-2L0 16.1v-4.4l2.5-.6.8-2L2 7l3.1-3.1 2.1 1.3 2-.8L9.8 2Z" transform="translate(1.7 1.7) scale(.75)"/><circle cx="12" cy="12" r="3"/>',
  search: '<circle cx="11" cy="11" r="7"/><path d="m16 16 5 5"/>',
  bell: '<path d="M18 8a6 6 0 0 0-12 0c0 7-3 8-3 10h18c0-2-3-3-3-10ZM10 22h4"/>',
  chevron: '<path d="m5 9 7 7 7-7"/>',
  x: '<path d="M5 5l14 14M19 5 5 19"/>',
  thermometer: '<path d="M14 14.7V5a3 3 0 0 0-6 0v9.7a5 5 0 1 0 6 0Z"/><path d="M11 10v8"/>',
  droplets: '<path d="M12 3c-3 4-6 8-6 11a6 6 0 0 0 12 0c0-3-3-7-6-11Z"/>',
  gauge: '<path d="M4 17a9 9 0 1 1 16 0M12 13l5-4M3 20h18"/>',
};
const svg = (icon, size=34, width=1.3) => `<svg width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="${width}" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${iconPaths[icon]}</svg>`;
let page = ['home','analytics','network','settings'].includes(location.hash.slice(1)) ? location.hash.slice(1) : 'home';
let search = '';
let collapsed = false;
let selectedSensor = null;
let popup = '';
const safe = value => String(value).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');

function renderShell() {
  document.getElementById('root').innerHTML = `<div class="app-shell ${collapsed ? 'nav-collapsed' : ''}">
    <header class="topbar">
      <div class="brand-area"><button class="hamburger" data-action="collapse" aria-label="Toggle navigation">${svg('menu',27,1.65)}</button><span class="brand-name">Building Management</span></div>
      <h1>Dashboard</h1>
      <div class="top-actions">
        <div class="header-search">${svg('search',24,1.6)}<input id="header-search" type="search" value="${safe(search)}" placeholder="Search..." aria-label="Search sensors or logs" /></div>
        <div class="popup-anchor"><button class="notification-button" data-action="notify" aria-label="Notifications">${svg('bell',30,1.35)}<span class="notify-dot"></span></button>${popup==='notify'?'<div class="header-popover notifications"><strong>Notifications</strong><div><span class="tiny-indicator warning"></span>Sensor 9 has a warning</div><div><span class="tiny-indicator offline"></span>Sensor 12 is offline</div></div>':''}</div>
        <div class="popup-anchor"><button class="user-menu-button" data-action="profile" aria-label="Profile menu"><span class="avatar">JD</span>${svg('chevron',20,1.6)}</button>${popup==='profile'?'<div class="header-popover profile"><strong>Dashboard user</strong><div data-route="settings">Settings</div><div data-action="profile">Close menu</div></div>':''}</div>
      </div>
    </header>
    <nav class="sidebar" aria-label="Main navigation">${[
      ['home','Home','house'], ['analytics','Analytics','analytics'],['network','Network','network'],['settings','Settings','settings']
    ].map(([route,label,ic])=>`<button class="nav-item ${page===route?'active':''}" data-route="${route}" title="${label}" ${page===route?'aria-current="page"':''}>${svg(ic)}<span>${label}</span></button>`).join('')}</nav>
    <main class="main-content ${page==='home'?'main-home':'main-dark'}" id="main-content">${renderPage()}</main>
    ${selectedSensor ? renderDetails(selectedSensor) : ''}
  </div>`;
}
function renderPage() {
  if (page === 'home') return `<section class="home-page" aria-label="Building overview"><div class="building-viewport"><img class="building-image" src="./public/building-scene.png" alt="Transparent glass building with four green sensor markers" />${[0,1,2,3].map(i=>`<button title="Open floor ${4-i} sensor" data-sensor="${i}" class="building-hotspot hotspot-${i}" aria-label="View floor ${4-i} sensors"></button>`).join('')}<button type="button" class="live-indicator" disabled aria-label="Live status"><span class="live-indicator-dot" aria-hidden="true"></span><span>Live</span>${svg('chevron',18,1.7)}</button></div></section>`;
  if (page === 'analytics') {
    const matches = sensors.filter(s=>`${s.name} ${s.id} ${s.location} ${s.status}`.toLowerCase().includes(search.toLowerCase()));
    return `<section class="analytics-page dark-page"><div class="section-heading"><h2>Devices &amp; Sensors</h2><span class="stat-pill total">20 total</span><span class="stat-pill online">18 online</span><span class="stat-pill warning">1 warning</span><span class="stat-pill offline">1 offline</span></div><div class="sensor-grid">${matches.map((s)=>`<button class="sensor-card ${s.status}" data-sensor="${sensors.indexOf(s)}"><span class="status-dot ${s.status}"></span><div class="sensor-name">${s.name}</div><div class="sensor-id">${s.id}</div><div class="sensor-location">${s.location}</div><div class="metrics"><span class="metric temp">${fmt(s.temperature)} °C</span><span class="metric hum">${fmt(s.humidity)} %</span><span class="metric pressure">${fmt(s.pressure)}</span></div><div class="card-divider"></div><div class="sensor-foot"><span>${s.version}</span><span>${s.lastSeen}</span></div></button>`).join('')}</div>${matches.length?'':'<div class="empty-state">No sensors match your search.</div>'}</section>`;
  }
  if (page === 'network') {
    const matches = logs.filter(s=>`${s.time} ${s.level} ${s.sensor} ${s.device} ${s.event} ${s.temperature} ${s.humidity} ${s.pressure}`.toLowerCase().includes(search.toLowerCase()));
    return `<section class="logs-page dark-page"><div class="section-heading"><h2>Logs</h2><span class="stat-pill total">80 entries</span></div><div class="logs-table-wrap"><table class="logs-table"><colgroup><col class="col-time"/><col class="col-level"/><col class="col-sensor"/><col class="col-device"/><col class="col-event"/><col class="col-temp"/><col class="col-hum"/><col class="col-pres"/></colgroup><thead><tr><th>TIME</th><th>LEVEL</th><th>SENSOR</th><th>DEVICE</th><th>EVENT</th><th>TEMP</th><th>HUM</th><th>PRES</th></tr></thead><tbody>${matches.map(l=>`<tr class="${l.level==='error'?'error-row':''}" data-sensor="${sensors.findIndex(s=>s.id===l.device)}" tabindex="0"><td class="muted mono">${l.time}</td><td><span class="level ${l.level}">${l.level}</span></td><td>${l.sensor}</td><td class="muted mono">${l.device}</td><td>${l.event}</td><td class="table-temp mono">${fmt(l.temperature)} °C</td><td class="table-hum mono">${fmt(l.humidity)} %</td><td class="table-pres mono">${fmt(l.pressure)}</td></tr>`).join('')}</tbody></table>${matches.length?'':'<div class="empty-state">No log entries match your search.</div>'}</div></section>`;
  }
  return `<section class="settings-page dark-page"><div class="section-heading"><h2>Settings</h2></div><div class="settings-panel"><h3>Dashboard preferences</h3><p>This demo reproduces the reference screenshots. Connect your live sensor source to replace sample data.</p><label class="settings-option"><span>Notifications</span><input type="checkbox" checked/></label><label class="settings-option"><span>Live update indicator</span><input type="checkbox" checked/></label><div class="config-note">MQTT and DECT NR+ data integration can be attached without redesigning these pages.</div></div></section>`;
}
function renderDetails(s) {
  return `<div class="drawer-backdrop" data-action="close"><aside class="details-drawer" role="dialog" aria-modal="true"><div class="drawer-top"><span>Sensor details</span><button class="icon-button" data-action="close">${svg('x',20)}</button></div><h2>${s.name}</h2><p class="muted mono">${s.id}</p><div class="detail-status ${s.status}">${s.status==='online'?'Online':s.status==='warning'?'Warning':'Offline'}</div><div class="detail-location">Location <strong>${s.location}</strong></div><div class="detail-readings"><div>${svg('thermometer',22)}<span>Temperature</span><strong>${fmt(s.temperature)} °C</strong></div><div>${svg('droplets',22)}<span>Humidity</span><strong>${fmt(s.humidity)} %</strong></div><div>${svg('gauge',22)}<span>Pressure</span><strong>${fmt(s.pressure)} hPa</strong></div></div><div class="detail-location">Firmware <strong class="mono">${s.version}</strong></div><div class="detail-location">Last seen <strong>${s.lastSeen}</strong></div><div class="drawer-foot">Screenshot-matched demo data.</div></aside></div>`;
}
function navigate(route) { page=route; location.hash=route; search=''; selectedSensor=null; popup=''; renderShell(); }
document.addEventListener('click', e => {
  const route=e.target.closest('[data-route]'); if (route) { navigate(route.dataset.route); return; }
  const sensor=e.target.closest('[data-sensor]'); if (sensor) { selectedSensor=sensors[Number(sensor.dataset.sensor)]; renderShell(); return; }
  const act=e.target.closest('[data-action]'); if (!act) return;
  if (act.dataset.action==='collapse') collapsed=!collapsed;
  if (act.dataset.action==='notify'||act.dataset.action==='profile') popup=popup===act.dataset.action?'':act.dataset.action;
  if (act.dataset.action==='close' && (e.target===act || e.target.closest('button')===act)) selectedSensor=null;
  renderShell();
});
document.addEventListener('input', e => {
  if (e.target.id!=='header-search') return;
  const sel=e.target.selectionStart;
  search=e.target.value;
  if (page==='home' && search) { page='analytics'; location.hash='analytics'; }
  renderShell();
  const field=document.getElementById('header-search');
  field.focus(); field.setSelectionRange(sel,sel);
});
document.addEventListener('keydown', e => {
  if(e.key==='Escape' && selectedSensor){selectedSensor=null;renderShell();}
  if(e.key==='Enter' && e.target.matches('tr[data-sensor]')){selectedSensor=sensors[Number(e.target.dataset.sensor)];renderShell();}
});
window.addEventListener('hashchange', () => {
  const next=location.hash.slice(1);
  if (['home','analytics','network','settings'].includes(next) && next!==page){page=next;search='';selectedSensor=null;renderShell();}
});
renderShell();
