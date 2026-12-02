import React, { useCallback, useEffect, useMemo, useState } from 'react';
import { createRoot } from 'react-dom/client';
import {
  Menu, House, ChartNoAxesColumnIncreasing, Network, Settings,
  Search, Bell, ChevronDown, X, ChevronRight,
  Wifi, Activity, Thermometer, Droplets, Gauge, Check, AlertTriangle,
  WifiOff, Radio, LogOut, Info, CircleHelp
} from 'lucide-react';
import { sensors as initialSensors, logs, fmt } from './data.js';
import Building3D from './Building3D.jsx';
import './styles.css';
import WirepasMetrics from './WirepasMetrics.jsx';
import { BUILDINGS} from './Building3D.jsx';

const routes = ['home', 'analytics', 'network', 'settings', 'wirepas'];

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

function Analytics({ sensors, search, openSensor }) {
  const shown = useMemo(() => sensors.filter(s =>
    `${s.name} ${s.id} ${s.location} ${s.status}`.toLowerCase().includes(search.toLowerCase())
  ), [sensors, search]);
  return (
    <section className="analytics-page dark-page" aria-label="Devices and sensors">
      <div className="section-heading">
        <h2>Devices &amp; Sensors (Demo)</h2>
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

function Logs({ sensors, search, openSensor }) {
  const shown = useMemo(() => logs.filter(l =>
    `${l.time} ${l.level} ${l.sensor} ${l.device} ${l.event} ${l.temperature} ${l.humidity} ${l.pressure}`.toLowerCase().includes(search.toLowerCase())
  ), [search]);
  return (
    <section className="logs-page dark-page" aria-label="Network logs">
      <div className="section-heading">
        <h2>Logs (Demo)</h2>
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

function Home({ sensors, onSensor }) {
  const handleMarkerClick = useCallback(
    sensor => onSensor(sensor),
    [onSensor]
  );
  return (
    <section className="home-page" aria-label="Building overview">
      <div className="building-viewport">
        <Building3D sensors={sensors} onSensor={handleMarkerClick} />
        <div className="viewer-hint">Drag to rotate · Scroll to zoom · Click a green sensor</div>
        <button type="button" className="live-indicator" disabled aria-label="Demo status (not connected to live sensors)">
          <span className="live-indicator-dot" aria-hidden="true" />
          <span>Demo</span>
          <ChevronDown className="live-indicator-chevron" size={18} strokeWidth={1.7} aria-hidden="true" />
        </button>
      </div>
    </section>
  );
}

function SettingsPage({ resetLocations }) {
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
      
      <button onClick={() => {const confirmed = window.confirm(
        'This will reset all sensor locations to their default positions. This cannot be undone. Continue?');
      if (confirmed) {resetLocations();}}}
    style={{
      marginTop: '20px',
      padding: '12px 16px',
      borderRadius: '8px',
      border: 'none',
      background: '#c62828',
      color: 'white',
      fontWeight: 600
    }}
  >
    Reset Sensor Locations
  </button>

    </div>
  </section>;
}

function DetailsDrawer({ sensor, onClose, onMove }) {
  console.log("DRAWER SENSOR:", sensor);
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
      <button className="move-sensor-btn" onClick={() => onMove(sensor)}> Move Sensor </button>
      <div className="drawer-foot">Values shown here are from the screenshot-matched demo dataset.</div>
    </aside>
  </div>;
}

function MoveSensorModal({ sensor, onClose, onSave }) {
  const [building, setBuilding] = useState(sensor?.building || 'trottier');
  const [floor, setFloor] = useState(sensor?.floor?.toString() || '');
  const [room, setRoom] = useState(sensor?.room || '');
  const selectedBuilding = BUILDINGS.find(b => b.id === building);

  const currentPlan =selectedBuilding?.plans?.[Number(floor)];
  const rooms = currentPlan?.rooms?.filter(r => r.kind !== 'void' && r.kind !== 'core' ) ?? [];
  console.log("ROOMS LENGTH:", rooms.length);
  const floors =selectedBuilding? Object.keys(selectedBuilding.plans): [];
  const selectedRoom =rooms.find(r =>(r.id || r.name) === room);
  useEffect(() => {
    if (!sensor) return;

    setBuilding(sensor.building || 'trottier');
    setFloor(sensor.floor?.toString() || '');
    setRoom(sensor.room || '');
  }, [sensor]);
  
  useEffect(() => {
    if (!sensor) return;

    setBuilding(sensor.building || 'trottier');
    setFloor(String(sensor.floor || ''));
    setRoom(sensor.room || '');
  }, [sensor]);

  const previousBuilding = sensor?.building;
  const previousFloor = String(sensor?.floor ?? '');

  useEffect(() => {
    if (
      building === previousBuilding &&
      floor === previousFloor
    ) {
      return;
    }
    setRoom('');
  }, [building, floor]);

  console.log("building:", building);
  console.log("floors:", floors);
  console.log("floor:", floor);
  console.log("rooms:", rooms);

  if (!sensor) return null;

  return (
    <div className="drawer-backdrop">
      <div className="move-modal">
        <h3>Move Sensor</h3>
        <p> {sensor.name} ({sensor.id}) </p>
        <label>Building</label>
        <select value={building} onChange={e => setBuilding(e.target.value)}>
          <option value="trottier">Trottier</option>
          <option value="wong">Wong</option>
          <option value="rutherford">Rutherford</option>
          <option value="mcconnell">McConnell</option>
        </select>
        <br /><br />
        <label>Floor</label>
        <select value={floor} onChange={e => setFloor(e.target.value)}>
          {floors.map(f => (<option key={f} value={f}> Floor {f} </option> ))} </select>
        <br /><br />
        <label>Room</label>

        <select
          value={room}
          onChange={e => setRoom(e.target.value)}
        >
          <option value="">Select room</option>

          {rooms.map((r, index) => (
            <option
              key={`${r.id || 'room'}-${index}`}
              value={r.id || r.name}
            >
              {r.id
                ? `${r.id} ${r.name || ''}`
                : (r.name || 'Unnamed Room')}
            </option>
          ))}
        </select>

        <br /><br />
        <button onClick={onClose}> Close </button>
        <button onClick={() => { onSave( sensor.id, building, floor, room, selectedRoom?.name );}}> Save </button>

      </div>
    </div>
  );
}


function App() {
  const [sensorList, setSensorList] = useState(() => {
    const saved = localStorage.getItem('sensorLocations');
    return saved
      ? JSON.parse(saved)
      : initialSensors;
  });
  const [page, setPage] = useState(initialPage);
  const [collapsed, setCollapsed] = useState(false);
  const [search, setSearch] = useState('');
  const [selectedSensor, setSelectedSensor] = useState(null);
  const [movingSensor, setMovingSensor] = useState(null);
  const [popover, setPopover] = useState('');
  const moveSensor = (sensorId, building, floor, room, roomName ) => {
    const selectedBuilding = BUILDINGS.find(b => b.id === building);
    const roomObj = selectedBuilding?.plans?.[Number(floor)]?.rooms?.find(
    r => (r.id || r.name) === room);
    const updatedLocation = `${building} - Room ${room}${roomName ? ` (${roomName})` : ''}`;
    const x = roomObj ? (roomObj.x0 + roomObj.x1) / 2 : 0;
    const fp = selectedBuilding.footprint;
    const cz = (fp.z0 + fp.z1) / 2;

    const SIDE_Z = {
      street: [cz + 0.55, fp.z1],
      campus: [fp.z0, cz - 0.55],
      full: [fp.z0, fp.z1]
    };

    const [z0, z1] =
      SIDE_Z[roomObj?.side || 'full'];

    const z = (z0 + z1) / 2;
    setSensorList(current => current.map(sensor => sensor.id === sensorId
          ? { ...sensor, building, floor, room, x, z, location: updatedLocation} : sensor));

    if (selectedSensor && selectedSensor.id === sensorId) {setSelectedSensor(prev => ({...prev, building, floor, room, x, z, location: updatedLocation }));}

    setMovingSensor(null);
    //console.log(sensorList);
  };

  useEffect(() => {
    const onHash = () => { setPage(initialPage()); setSelectedSensor(null); };
    window.addEventListener('hashchange', onHash);
    return () => window.removeEventListener('hashchange', onHash);
  }, []);

  useEffect(() => {
    localStorage.setItem(
      'sensorLocations',
      JSON.stringify(sensorList)
    );
  }, [sensorList]);

  const resetLocations = () => {
    localStorage.removeItem('sensorLocations');
    setSensorList(initialSensors);
  };
  const navigate = route => { window.location.hash = route; setPage(route); setSearch(''); setSelectedSensor(null); setPopover(''); };
  const menu = [
    { name: 'Home', route: 'home', icon: House },
    { name: 'Analytics', route: 'analytics', icon: ChartNoAxesColumnIncreasing },
    { name: 'Network', route: 'network', icon: Network },
    { name: 'Wirepas', route: 'wirepas', icon: Activity },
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
      {page === 'wirepas' ? <WirepasMetrics/> : page === 'home' ? 
      <Home sensors={sensorList} onSensor={(sensor) => { console.log("APP RECEIVED", sensor); setSelectedSensor(sensor);}}/>
      : page === 'analytics' ? <Analytics sensors={sensorList} search={search} openSensor={setSelectedSensor}/> 
      : page === 'network' ? <Logs sensors={sensorList} search={search} openSensor={setSelectedSensor}/> : <SettingsPage resetLocations={resetLocations} />}
    </main>
    <DetailsDrawer sensor={selectedSensor} onClose={() => setSelectedSensor(null)} onMove={setMovingSensor}/>
    <MoveSensorModal sensor={movingSensor} onClose={() => setMovingSensor(null)} onSave={moveSensor}/>
  </div>;
}

createRoot(document.getElementById('root')).render(<App />);
