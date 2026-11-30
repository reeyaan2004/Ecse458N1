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

export const sensors = Array.from({ length: 20 }, (_, i) => ({
  id: `DEV-${1000 + i}`,
  name: `Sensor ${i + 1}`,

  building: 'trottier',
  floor: 1,
  room: '110',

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

export const logs = [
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

export const fmt = (v) => Number(v).toLocaleString('en-US', { useGrouping: false, maximumFractionDigits: 1 });
