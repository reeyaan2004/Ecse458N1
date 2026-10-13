import React, { useEffect, useMemo, useState } from 'react';
import { createRoot } from 'react-dom/client';
import {
  Menu, House, ChartNoAxesColumnIncreasing, Network, Settings,
  Search, Bell, ChevronDown, X, ChevronRight,
  Wifi, Activity, Thermometer, Droplets, Gauge, Check, AlertTriangle,
  WifiOff, Radio, LogOut, Info, CircleHelp
} from 'lucide-react';
import { sensors, logs, fmt } from './data.js';
import './styles.css';

const routes = ['home', 'analytics', 'network', 'settings'];

function initialPage() {
  const hash = window.location.hash.substring(1).toLowerCase();
  return routes.includes(hash) ? hash : 'home';
}

function SensorCard({ sensor, onOpen }) {
  return (
    <button className={`sensor-card ${sensor.status}`} onClick={() => onOpen(sensor)} aria-label={`Open ${sensor.name} details`}>
      <span className={`status-dot ${sensor.status}`} aria-label={sensor.status} />
      <div className="sensor-name">{sensor.name}</div>
      <div className="sensor-id">{sensor.id}</div>
      <div className="sensor-location">{sensor.location}</div>
      <div className="metrics">
        <span className="metric temp">{fmt(sensor.temperature)} °C</span>
        <span className="metric hum">{fmt(sensor.humidity)} %</span>
        <span className="metric pressure">{fmt(sensor.pressure)}</span>
      </div>
      <div className="card-divider" />
      <div className="sensor-foot"><span>{sensor.version}</span><span>{sensor.lastSeen}</span></div>
    </button>
  );
}

function Analytics({ search, openSensor }) {
  const shown = useMemo(() => sensors.filter(s =>
    `${s.name} ${s.id} ${s.location} ${s.status}`.toLowerCase().includes(search.toLowerCase())
  ), [search]);
  return (
    <section className="analytics-page dark-page" aria-label="Devices and sensors">
      <div className="section-heading">
        <h2>Devices &amp; Sensors</h2>
        <span className="stat-pill total">20 total</span>
        <span className="stat-pill online">18 online</span>
        <span className="stat-pill warning">1 warning</span>
        <span className="stat-pill offline">1 offline</span>
      </div>
      {shown.length > 0 ? (
        <div className="sensor-grid">{shown.map(sensor => <SensorCard key={sensor.id} sensor={sensor} onOpen={openSensor} />)}</div>
      ) : <div className="empty-state">No sensors match “{search}”.</div>}
    </section>
  );
}

function Logs({ search, openSensor }) {
  const shown = useMemo(() => logs.filter(l =>
    `${l.time} ${l.level} ${l.sensor} ${l.device} ${l.event} ${l.temperature} ${l.humidity} ${l.pressure}`.toLowerCase().includes(search.toLowerCase())
  ), [search]);
  return (
    <section className="logs-page dark-page" aria-label="Network logs">
      <div className="section-heading">
        <h2>Logs</h2>
        <span className="stat-pill total">80 entries</span>
      </div>
      <div className="logs-table-wrap">
        <table className="logs-table">
          <colgroup>
            <col className="col-time" /><col className="col-level" /><col className="col-sensor" /><col className="col-device" />
            <col className="col-event" /><col className="col-temp" /><col className="col-hum" /><col className="col-pres" />
          </colgroup>
          <thead><tr><th>TIME</th><th>LEVEL</th><th>SENSOR</th><th>DEVICE</th><th>EVENT</th><th>TEMP</th><th>HUM</th><th>PRES</th></tr></thead>
          <tbody>
            {shown.map(entry => <tr key={entry.id} className={entry.level === 'error' ? 'error-row' : ''} onClick={() => openSensor(sensors.find(s => s.id === entry.device))} tabIndex={0} onKeyDown={e => e.key === 'Enter' && openSensor(sensors.find(s => s.id === entry.device))}>
              <td className="muted mono">{entry.time}</td>
              <td><span className={`level ${entry.level}`}>{entry.level}</span></td>
              <td>{entry.sensor}</td>
              <td className="muted mono">{entry.device}</td>
              <td>{entry.event}</td>
              <td className="table-temp mono">{fmt(entry.temperature)} °C</td>
              <td className="table-hum mono">{fmt(entry.humidity)} %</td>
              <td className="table-pres mono">{fmt(entry.pressure)}</td>
            </tr>)}
          </tbody>
        </table>
        {!shown.length && <div className="empty-state">No log entries match “{search}”.</div>}
      </div>
    </section>
  );
}

function Home({ onSensor }) {
  // The architectural visualization is cropped directly from the user's reference
  // to retain its exact lighting, texture, geometry and marker placement.
  const floors = [4, 3, 2, 1];
  return (
    <section className="home-page" aria-label="Building overview">
      <div className="building-viewport">
        <img className="building-image" src="./building-scene.png" alt="Transparent five-storey glass building with four green sensor markers" />
        {floors.map((floor, i) => <button key={floor} title={`Floor ${floor} — view sensors`} className={`building-hotspot hotspot-${i}`} onClick={() => onSensor(sensors[i])} aria-label={`View floor ${floor} sensors`} />)}
        <button type="button" className="live-indicator" disabled aria-label="Live status">
          <span className="live-indicator-dot" aria-hidden="true" />
          <span>Live</span>
          <ChevronDown className="live-indicator-chevron" size={18} strokeWidth={1.7} aria-hidden="true" />
        </button>
      </div>
    </section>
  );
}

function SettingsPage() {
  const [alerts, setAlerts] = useState(true);
  const [updates, setUpdates] = useState(true);
  return <section className="settings-page dark-page">
    <div className="section-heading"><h2>Settings</h2></div>
    <div className="settings-panel">
      <h3>Dashboard preferences</h3>
      <p>This demo reproduces your reference design. The readings are sample data until a sensor data source is connected.</p>
      <label className="settings-option"><span><Bell size={20} /> Status alerts</span><input type="checkbox" checked={alerts} onChange={e => setAlerts(e.target.checked)} /></label>
      <label className="settings-option"><span><Activity size={20} /> Live update indicator</span><input type="checkbox" checked={updates} onChange={e => setUpdates(e.target.checked)} /></label>
      <div className="config-note"><Info size={17} /> MQTT and DECT NR+ data integration can be attached to the data layer without redesigning these pages.</div>
    </div>
  </section>;
}

function DetailsDrawer({ sensor, onClose }) {
  useEffect(() => {
    if (!sensor) return;
    const handleEscape = e => e.key === 'Escape' && onClose();
    window.addEventListener('keydown', handleEscape);
    return () => window.removeEventListener('keydown', handleEscape);
  }, [sensor, onClose]);
  if (!sensor) return null;
  const Icon = sensor.status === 'offline' ? WifiOff : sensor.status === 'warning' ? AlertTriangle : Wifi;
  return <div className="drawer-backdrop" onMouseDown={onClose}>
    <aside className="details-drawer" role="dialog" aria-modal="true" aria-label={`${sensor.name} details`} onMouseDown={e => e.stopPropagation()}>
      <div className="drawer-top"><span>Sensor details</span><button className="icon-button" onClick={onClose} aria-label="Close details"><X size={21}/></button></div>
      <h2>{sensor.name}</h2><p className="muted mono">{sensor.id}</p>
      <div className={`detail-status ${sensor.status}`}><Icon size={18} /> {sensor.status === 'online' ? 'Online' : sensor.status === 'warning' ? 'Warning' : 'Offline'}</div>
      <div className="detail-location">Location <strong>{sensor.location}</strong></div>
      <div className="detail-readings">
        <div><Thermometer size={22}/><span>Temperature</span><strong>{fmt(sensor.temperature)} °C</strong></div>
        <div><Droplets size={22}/><span>Humidity</span><strong>{fmt(sensor.humidity)} %</strong></div>
        <div><Gauge size={22}/><span>Pressure</span><strong>{fmt(sensor.pressure)} hPa</strong></div>
      </div>
      <div className="detail-location">Firmware <strong className="mono">{sensor.version}</strong></div>
      <div className="detail-location">Last seen <strong>{sensor.lastSeen}</strong></div>
      <div className="drawer-foot">Values shown here are from the screenshot-matched demo dataset.</div>
    </aside>
  </div>;
}

function App() {
  const [page, setPage] = useState(initialPage);
  const [collapsed, setCollapsed] = useState(false);
  const [search, setSearch] = useState('');
  const [selectedSensor, setSelectedSensor] = useState(null);
  const [popover, setPopover] = useState('');

  useEffect(() => {
    const onHash = () => { setPage(initialPage()); setSelectedSensor(null); };
    window.addEventListener('hashchange', onHash);
    return () => window.removeEventListener('hashchange', onHash);
  }, []);

  const navigate = route => { window.location.hash = route; setPage(route); setSearch(''); setSelectedSensor(null); setPopover(''); };
  const menu = [
    { name: 'Home', route: 'home', icon: House },
    { name: 'Analytics', route: 'analytics', icon: ChartNoAxesColumnIncreasing },
    { name: 'Network', route: 'network', icon: Network },
    { name: 'Settings', route: 'settings', icon: Settings },
  ];

  return <div className={`app-shell ${collapsed ? 'nav-collapsed' : ''}`}>
    <header className="topbar">
      <div className="brand-area">
        <button className="hamburger" aria-label="Toggle navigation" onClick={() => setCollapsed(c => !c)}><Menu size={27} strokeWidth={1.65}/></button>
        <span className="brand-name">Building Management</span>
      </div>
      <h1>Dashboard</h1>
      <div className="top-actions">
        <div className="header-search"><Search size={24} strokeWidth={1.6}/><input type="search" value={search} onChange={e => { setSearch(e.target.value); if (e.target.value && page === 'home') { window.location.hash = 'analytics'; setPage('analytics'); } }} placeholder="Search..." aria-label="Search sensors or logs" /></div>
        <div className="popup-anchor">
          <button className="notification-button" aria-label="Notifications" onClick={() => setPopover(p => p === 'notifications' ? '' : 'notifications')}><Bell size={30} strokeWidth={1.35}/><span className="notify-dot" /></button>
          {popover === 'notifications' && <div className="header-popover notifications"><strong>Notifications</strong><div><span className="tiny-indicator warning"/>Sensor 9 has a warning</div><div><span className="tiny-indicator offline"/>Sensor 12 is offline</div></div>}
        </div>
        <div className="popup-anchor">
          <button className="user-menu-button" onClick={() => setPopover(p => p === 'profile' ? '' : 'profile')} aria-label="Profile menu"><span className="avatar">JD</span><ChevronDown size={20}/></button>
          {popover === 'profile' && <div className="header-popover profile"><strong>Dashboard user</strong><div onClick={() => navigate('settings')}><Settings size={16}/> Settings</div><div onClick={() => setPopover('')}><Check size={16}/> Close menu</div></div>}
        </div>
      </div>
    </header>
    <nav className="sidebar" aria-label="Main navigation">
      {menu.map(item => { const Icon = item.icon; return <button key={item.route} onClick={() => navigate(item.route)} className={`nav-item ${page === item.route ? 'active' : ''}`} aria-current={page === item.route ? 'page' : undefined} title={item.name}>
        <Icon size={34} strokeWidth={1.3}/><span>{item.name}</span>
      </button>; })}
    </nav>
    <main className={`main-content ${page === 'home' ? 'main-home' : 'main-dark'}`}>
      {page === 'home' ? <Home onSensor={setSelectedSensor}/> : page === 'analytics' ? <Analytics search={search} openSensor={setSelectedSensor}/> : page === 'network' ? <Logs search={search} openSensor={setSelectedSensor}/> : <SettingsPage/>}
    </main>
    <DetailsDrawer sensor={selectedSensor} onClose={() => setSelectedSensor(null)} />
  </div>;
}

createRoot(document.getElementById('root')).render(<App />);
