import { useEffect, useRef, useState } from 'react';
import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { sensors } from './data.js';
import trottier from './buildings/trottier.js';
import wong from './buildings/wong.js';
import rutherford from './buildings/rutherford.js';
import mcconnell from './buildings/mcconnell.js';

// Every building lives in src/buildings/<name>.js and provides:
// name, camera, footprint, plans (2D floor plans), sensors (markers + plan spots) and build() (3D geometry).
export const BUILDINGS = [trottier, wong, rutherford, mcconnell];
const LEVEL_HEIGHT = 1.6;
const GREEN = '#2a6141';

function BuildingPicker({ value, onChange }) {
  const [open, setOpen] = useState(false);
  const ref = useRef(null);
  const current = BUILDINGS.find(b => b.id === value);
  useEffect(() => {
    if (!open) return;
    const close = e => { if (ref.current && !ref.current.contains(e.target)) setOpen(false); };
    const esc = e => { if (e.key === 'Escape') setOpen(false); };
    window.addEventListener('mousedown', close);
    window.addEventListener('keydown', esc);
    return () => { window.removeEventListener('mousedown', close); window.removeEventListener('keydown', esc); };
  }, [open]);

  return (
    <div ref={ref} style={{ position: 'absolute', top: 16, right: 16, zIndex: 5, font: '14px system-ui, sans-serif' }}>
      <button type="button" onClick={() => setOpen(o => !o)} aria-haspopup="listbox" aria-expanded={open}
        style={{
          display: 'flex', alignItems: 'center', gap: 10, height: 46, padding: '0 16px 0 14px', cursor: 'pointer',
          background: '#fff', border: '1px solid rgba(42,97,65,.18)', borderRadius: 23,
          boxShadow: '0 6px 18px rgba(20,45,35,.12)', color: '#1d2f4f', font: '700 16px system-ui, sans-serif',
        }}>
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke={GREEN} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
          <rect x="4" y="3" width="16" height="18" rx="1.5" /><path d="M9 7h2M13 7h2M9 11h2M13 11h2M9 15h2M13 15h2M10 21v-3h4v3" />
        </svg>
        {current.name}
        <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="#1d2f4f" strokeWidth="2" aria-hidden="true"
          style={{ transform: open ? 'rotate(180deg)' : 'none', transition: 'transform .2s' }}><path d="M6 9l6 6 6-6" /></svg>
      </button>
      {open && (
        <div role="listbox" aria-label="Choose a building" style={{
          position: 'absolute', right: 0, top: 54, width: 260, background: '#fff', borderRadius: 12, padding: 6,
          boxShadow: '0 14px 34px rgba(20,45,35,.2)', border: '1px solid rgba(42,97,65,.12)',
        }}>
          {BUILDINGS.map(b => {
            const active = b.id === value;
            return (
              <button key={b.id} type="button" role="option" aria-selected={active}
                onClick={() => { onChange(b.id); setOpen(false); }}
                style={{
                  display: 'flex', width: '100%', alignItems: 'center', justifyContent: 'space-between', gap: 8, textAlign: 'left',
                  padding: '9px 10px', border: 'none', borderRadius: 8, cursor: 'pointer',
                  background: active ? '#e3f1e8' : 'transparent', color: '#1d2f2a',
                }}>
                <span>
                  <span style={{ display: 'block', fontWeight: 700 }}>{b.fullName}</span>
                  <span style={{ display: 'block', fontSize: 12, color: '#64756e', marginTop: 2 }}>{b.address} · {b.sensors.length} sensors</span>
                </span>
                {active && <span style={{ width: 9, height: 9, borderRadius: 5, background: '#0be75c', flex: 'none' }} />}
              </button>
            );
          })}
        </div>
      )}
    </div>
  );
}

function FloorPlan({ building, floor, sensors, selectedSensor, setSelectedSensor, visible, onBack, onDetails, onNext, onPrev }) {
  const floorSensors =sensors.filter(s => s.building === building.id && Number(s.floor) === floor);  
  const spot =floorSensors.find(s => s.id === selectedSensor?.id) || selectedSensor || null;;
  console.log(selectedSensor);
  const plan = building.plans[floor];
  const sensor = spot ?? {name: 'No sensor',id: ''};;
  const fp = building.footprint;
  const cz = (fp.z0 + fp.z1) / 2;
  const SIDE_Z = { street: [cz + 0.55, fp.z1], campus: [fp.z0, cz - 0.55], full: [fp.z0, fp.z1] };
  const here = spot
    ? plan.rooms.find(rm => {
        const [z0, z1] = SIDE_Z[rm.side];
        return rm.kind !== 'void' &&
              spot.x >= rm.x0 &&
              spot.x <= rm.x1 &&
              spot.z >= z0 &&
              spot.z <= z1;
      })
    : null;
  const PAD = 56, K = 800 / (fp.x1 - fp.x0);
  const px = x => PAD + (x - fp.x0) * K;
  const py = z => PAD + (z - fp.z0) * K;   // University Street at the bottom
  const W = 800 + PAD * 2, Hh = (fp.z1 - fp.z0) * K + PAD * 2;
  const ink = '#23342f', wall = '#5d6e68';
  const btn = primary => ({
    height: 36, padding: '0 14px', borderRadius: 8, cursor: 'pointer', font: '600 13px system-ui, sans-serif',
    border: primary ? 'none' : '1px solid rgba(42,97,65,.35)', background: primary ? GREEN : '#fff', color: primary ? '#fff' : GREEN,
  });

  return (
    <div style={{
      position: 'absolute', inset: 0, zIndex: 6, display: 'flex', alignItems: 'center', justifyContent: 'center',
      background: 'rgba(214,224,220,.86)', backdropFilter: 'blur(3px)',
      opacity: visible ? 1 : 0, transition: 'opacity .35s ease', pointerEvents: visible ? 'auto' : 'none',
    }}>
      <div style={{
        width: 'min(1000px, 94%)', maxHeight: '94%', overflow: 'auto', background: '#fff', borderRadius: 14,
        boxShadow: '0 18px 50px rgba(20,45,35,.22)', padding: '16px 18px 12px',
        transform: visible ? 'scale(1)' : 'scale(.96)', transition: 'transform .35s ease',
      }}>
        <div style={{ display: 'flex', flexWrap: 'wrap', gap: 10, alignItems: 'center', justifyContent: 'space-between', marginBottom: 6 }}>
          <div>
            <div style={{ font: '700 18px system-ui, sans-serif', color: ink }}>{building.name} · {plan.title}</div>
            <div style={{ font: '13px system-ui, sans-serif', color: '#55675f', marginTop: 2 }}>
              {sensor.name} · {sensor.id}{here ? ` · ${here.id ? `Room ${here.id}, ` : ''}${here.name || 'Study room'}` : ''}
            </div>
          </div>
          <div style={{ display: 'flex', gap: 8 }}>
            <button type="button" style={btn(false)} onClick={onPrev}>← Previous Floor</button>
            <button type="button" style={btn(false)} onClick={onNext}>Next Floor →</button>
            <button type="button" style={btn(false)} onClick={onBack}>← Back to building</button>
            {spot && (<button type="button" style={btn(true)} onClick={() => {console.log("DETAILS CLICK", spot);onDetails(spot);}}>Sensor details</button>)}
          </div>
        </div>

        <svg viewBox={`0 0 ${W} ${Hh}`} style={{ width: '100%', height: 'auto', display: 'block' }} role="img"
          aria-label={`Floor plan of ${building.fullName}, ${plan.title}, showing ${sensor.name}`}>
          <defs>
            <pattern id="stairs" width="10" height="10" patternUnits="userSpaceOnUse">
              <line x1="0" y1="0" x2="0" y2="10" stroke="#9aa6a1" strokeWidth="2" />
            </pattern>
            <pattern id="void" width="12" height="12" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">
              <line x1="0" y1="0" x2="0" y2="12" stroke="#d5dbd8" strokeWidth="2" />
            </pattern>
          </defs>
          <text x={W / 2} y={PAD - 22} textAnchor="middle" fontSize="13" fill="#6b7c75" fontFamily="system-ui, sans-serif">{building.planLabels.top}</text>
          <text x={W / 2} y={Hh - 18} textAnchor="middle" fontSize="13" fill="#6b7c75" fontFamily="system-ui, sans-serif">{building.planLabels.bottom}</text>
          <g transform={`translate(${W - 30}, ${PAD - 26})`} fontFamily="system-ui, sans-serif">
            <path d="M -12 0 L 8 0 M 2 -6 L 8 0 L 2 6" stroke="#6b7c75" strokeWidth="2" fill="none" />
            <text x="-16" y="4" textAnchor="end" fontSize="12" fill="#6b7c75">N</text>
          </g>

          <rect x={px(fp.x0)} y={py(fp.z0)} width={800} height={(fp.z1 - fp.z0) * K} fill="#eef2f0" />

          {plan.rooms.map((rm, i) => {
            const [z0, z1] = SIDE_Z[rm.side];
            const x = px(rm.x0), y = py(z0), w = (rm.x1 - rm.x0) * K, h = (z1 - z0) * K;
            const active = rm === here;
            const isVoid = rm.kind === 'void';
            const fill = rm.kind === 'core' ? 'url(#stairs)' : isVoid ? 'url(#void)' : active ? '#dcefe3' : rm.kind === 'open' ? '#f6f8f7' : '#ffffff';
            return (
              <g key={i}>
                <rect x={x} y={y} width={w} height={h} fill={isVoid ? '#fafbfa' : fill} stroke={active ? GREEN : wall}
                  strokeWidth={active ? 3 : 2} strokeDasharray={isVoid ? '6 5' : undefined} />
                {isVoid && <rect x={x} y={y} width={w} height={h} fill={fill} />}
                {w > 50 && (rm.id || rm.name) && (
                  <text x={x + w / 2} y={y + h / 2} textAnchor="middle" fontFamily="system-ui, sans-serif"
                    fill={active ? GREEN : isVoid ? '#7d8c86' : ink} fontStyle={isVoid ? 'italic' : 'normal'}>
                    {rm.id && <tspan x={x + w / 2} dy={rm.name ? -3 : 4} fontSize="14" fontWeight="700">{rm.id}</tspan>}
                    {rm.name && <tspan x={x + w / 2} dy={rm.id ? 16 : 4} fontSize="11.5">{rm.name}</tspan>}
                  </text>
                )}
                {rm.side !== 'full' && rm.kind !== 'core' && !isVoid && w > 30 && (
                  <line x1={x + w / 2 - 10} x2={x + w / 2 + 10} y1={rm.side === 'street' ? y : y + h} y2={rm.side === 'street' ? y : y + h}
                    stroke={active ? '#dcefe3' : rm.kind === 'open' ? '#f6f8f7' : '#fff'} strokeWidth="4" />
                )}
              </g>
            );
          })}

          <rect x={px(fp.x0)} y={py(fp.z0)} width={800} height={(fp.z1 - fp.z0) * K} fill="none" stroke={ink} strokeWidth="6" />
          {plan.windows !== false && building.glass.map(([x0, x1, side], i) => (
            <line key={i} x1={px(x0)} x2={px(x1)} y1={py(side === 'street' ? fp.z1 : fp.z0)} y2={py(side === 'street' ? fp.z1 : fp.z0)}
              stroke="#a9cbd6" strokeWidth="3" />
          ))}
          {(plan.notes || []).map((n, i) => (
            <text key={i} x={px(n.x)} y={py(n.z) + 4} textAnchor="middle" fontSize="11.5" fill="#55675f" fontFamily="system-ui, sans-serif">{n.text}</text>
          ))}
          
          {floorSensors.map((sensorSpot, index) => {
            const sameRoomSensors = floorSensors.filter(s =>s.room === sensorSpot.room);
            const roomIndex = sameRoomSensors.findIndex(s => s.id === sensorSpot.id);
            const angle =(roomIndex / sameRoomSensors.length) *Math.PI * 2;

            const offsetRadius = 0.35;

            const drawX =
              sensorSpot.x +
              Math.cos(angle) * offsetRadius;

            const drawZ =
              sensorSpot.z +
              Math.sin(angle) * offsetRadius;

            return (
              <g
                key={sensorSpot.id}
                style={{ cursor: 'pointer' }}
                onClick={() => setSelectedSensor(sensorSpot)}
              >
              <circle
                cx={px(drawX)}
                cy={py(drawZ)}
                r="9"
                fill={
                  sensorSpot.id === selectedSensor?.id
                    ? "#0be75c"
                    : "#2a6141"
                }
                stroke="#fff"
                strokeWidth="3"
              />

              <text
                x={px(drawX)}
                y={py(drawZ) - 15}
                textAnchor="middle"
                fontSize="11"
                fill="#fff"
              >
                {sensorSpot.name}
              </text>
            </g>
          );
        })}
        </svg>
        <div style={{ font: '12px system-ui, sans-serif', color: '#6b7c75', marginTop: 4 }}>
          {plan.windows === false ? 'Below grade: no windows · ' : ''}Room positions are approximate · Click the green sensor for its readings · Esc to go back
        </div>
      </div>
    </div>
  );
}

export default function Building3D({ sensors, onSensor }) {
  
  const mountRef = useRef(null);
  const homeRef = useRef(null);
  const [buildingId, setBuildingId] = useState('trottier');
  //const [planIndex, setPlanIndex] = useState(null);   // which sensor's floor plan is open
  const [selectedFloor, setSelectedFloor] = useState(null);
  const [selectedSensor, setSelectedSensor] = useState(null);
  const [planVisible, setPlanVisible] = useState(false);
  const building = BUILDINGS.find(b => b.id === buildingId);
  const floors = Object.keys(building.plans)
    .map(Number)
    .sort((a, b) => a - b);
  const chooseBuilding = id => {
    setPlanVisible(false);
    setSelectedFloor(null);
    setSelectedSensor(null);
    setBuildingId(id);
  };

  useEffect(() => {
    const mount = mountRef.current;
    if (!mount) return;

    const scene = new THREE.Scene();
    const camera = new THREE.PerspectiveCamera(40, 1, 0.1, 250);
    camera.position.set(...building.camera.pos);

    const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.outputColorSpace = THREE.SRGBColorSpace;
    mount.appendChild(renderer.domElement);

    const controls = new OrbitControls(camera, renderer.domElement);
    controls.target.set(...building.camera.target);
    controls.enableDamping = true;
    controls.dampingFactor = 0.08;
    controls.enablePan = false;
    controls.minDistance = 4;
    controls.maxDistance = 70;
    controls.maxPolarAngle = Math.PI * 0.85;
    controls.update();

    scene.add(new THREE.HemisphereLight(0xffffff, 0x9aa7a8, 2.2));
    const sunlight = new THREE.DirectionalLight(0xffffff, 3);
    sunlight.position.set(-8, 17, 12);
    scene.add(sunlight);
    const fill = new THREE.DirectionalLight(0xe4eff1, 1.3);
    fill.position.set(12, 9, -10);
    scene.add(fill);

    const group = new THREE.Group();
    scene.add(group);

    const std = (color, roughness = 0.85, metalness = 0.05, extra = {}) =>
      new THREE.MeshStandardMaterial({ color, roughness, metalness, ...extra });
    function box(w, h, d, x, y, z, material, parent = group) {
      const mesh = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), material);
      mesh.position.set(x, y, z);
      parent.add(mesh);
      return mesh;
    }
    // Box from min/max corners: easier to line façades up.
    function span(x0, x1, y0, y1, z0, z1, material) {
      return box(x1 - x0, y1 - y0, z1 - z0, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, material);
    }

    building.build({ THREE, span, box, std, H: LEVEL_HEIGHT, group });

    // ---------- Green sensor markers ----------
    const greenMat = new THREE.MeshBasicMaterial({ color: 0x0be75c });
    const haloMat = new THREE.MeshBasicMaterial({
      color: 0x19f76f, transparent: true, opacity: 0.15,
      blending: THREE.AdditiveBlending, depthWrite: false,
    });
    const ringMat = new THREE.MeshBasicMaterial({ color: 0xe6ffeb, side: THREE.DoubleSide });
    const hitMat = new THREE.MeshBasicMaterial({ visible: false });
    const markers = [];
    const hitTargets = [];

    //const buildingSensors = sensors.filter( s=>s.building === building.id);
    building.sensors.forEach((s, i) => {
      const marker = new THREE.Group();
      marker.position.set(...s.marker);
      group.add(marker);
      const glow = new THREE.Mesh(new THREE.SphereGeometry(0.32, 16, 12), haloMat);
      marker.add(glow);
      marker.add(new THREE.Mesh(new THREE.SphereGeometry(0.15, 20, 16), greenMat));
      const ring = new THREE.Mesh(new THREE.TorusGeometry(0.215, 0.027, 8, 30), ringMat);
      marker.add(ring);
      // Invisible generous click target helps on touchscreens.
      const target = new THREE.Mesh(new THREE.SphereGeometry(0.43, 12, 10), hitMat);
      target.userData.sensorIndex = i;
      marker.add(target);
      hitTargets.push(target);
      markers.push({ group: marker, glow, ring });
    });

    // ---------- Camera flights ----------
    const home = { pos: camera.position.clone(), target: controls.target.clone() };
    let flight = null;
    function flyTo(pos, target, duration, done) {
      controls.enabled = false;
      flight = { fromPos: camera.position.clone(), fromTarget: controls.target.clone(), pos, target, start: performance.now(), duration, done };
    }
    
    function focusSensor(index) {
  if (flight) return;
  const p = markers[index].group.position.clone();
  const sensor = building.sensors[index];
  flyTo(
    p.clone().add(new THREE.Vector3(0.8, 0.6, 5.2)),
    p,
    1000,
    () => {
      setSelectedFloor(sensor.level);
      setSelectedSensor(sensors.find(s => s.id === `DEV-${1000 + sensor.data}`));

      requestAnimationFrame(() =>
        setPlanVisible(true)
      );
    }
  );
}
    homeRef.current = () => {
      setPlanVisible(false);
      flyTo(home.pos.clone(), home.target.clone(), 1000, () => { controls.enabled = true; });
    };

    const raycaster = new THREE.Raycaster();
    const pointer = new THREE.Vector2();
    let pointerDown = null;
    function intersect(event) {
      const rect = renderer.domElement.getBoundingClientRect();
      pointer.x = ((event.clientX - rect.left) / rect.width) * 2 - 1;
      pointer.y = -((event.clientY - rect.top) / rect.height) * 2 + 1;
      raycaster.setFromCamera(pointer, camera);
      return raycaster.intersectObjects(hitTargets, false)[0];
    }
    function down(event) {
      pointerDown = { x: event.clientX, y: event.clientY };
    }
    function up(event) {
      if (!pointerDown) return;
      const distance = Math.hypot(event.clientX - pointerDown.x, event.clientY - pointerDown.y);
      pointerDown = null;
      if (distance > 5) return; // Dragging rotates; it must not open a sensor.
      const hit = intersect(event);
      if (hit) focusSensor(hit.object.userData.sensorIndex);
    }
    function move(event) {
      renderer.domElement.style.cursor = intersect(event) ? 'pointer' : 'grab';
    }
    renderer.domElement.addEventListener('pointerdown', down);
    renderer.domElement.addEventListener('pointerup', up);
    renderer.domElement.addEventListener('pointermove', move);

    function resize() {
      const width = mount.clientWidth;
      const height = mount.clientHeight;
      if (width === 0 || height === 0) return;
      camera.aspect = width / height;
      camera.updateProjectionMatrix();
      renderer.setSize(width, height);
    }
    const resizeObserver = new ResizeObserver(resize);
    resizeObserver.observe(mount);
    resize();

    const clock = new THREE.Clock();
    let rafId;
    function animate() {
      rafId = requestAnimationFrame(animate);
      if (flight) {
        const t = Math.min(1, (performance.now() - flight.start) / flight.duration);
        const e = t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2;   // ease in-out
        camera.position.lerpVectors(flight.fromPos, flight.pos, e);
        controls.target.lerpVectors(flight.fromTarget, flight.target, e);
        if (t === 1) { const done = flight.done; flight = null; done(); }
      }
      controls.update();
      const elapsed = clock.getElapsedTime();
      markers.forEach(({ glow, ring }, i) => {
        glow.scale.setScalar(1 + 0.16 * Math.sin(elapsed * 2.1 + i));
        ring.quaternion.copy(camera.quaternion);
      });
      renderer.render(scene, camera);
    }
    animate();

    return () => {
      cancelAnimationFrame(rafId);
      homeRef.current = null;
      resizeObserver.disconnect();
      renderer.domElement.removeEventListener('pointerdown', down);
      renderer.domElement.removeEventListener('pointerup', up);
      renderer.domElement.removeEventListener('pointermove', move);
      controls.dispose();
      const geometries = new Set();
      const materials = new Set();
      scene.traverse(object => {
        if (object.isMesh || object.isLine || object.isSprite) {
          geometries.add(object.geometry);
          (Array.isArray(object.material) ? object.material : [object.material]).forEach(m => materials.add(m));
        }
      });
      geometries.forEach(g => g.dispose());
      materials.forEach(m => { if (m.map) m.map.dispose(); m.dispose(); });
      renderer.dispose();
      renderer.domElement.remove();
    };
  }, [onSensor, building]);

  // Esc closes the floor plan (unless the sensor-details drawer is open; Esc closes that first).
  useEffect(() => {
    if (selectedFloor === null) return;
    const onKey = e => {
      if (e.key === 'Escape' && !document.querySelector('.details-drawer')) homeRef.current?.();
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, [selectedFloor]);

  return (
    <>
      <div ref={mountRef} className="building-3d" aria-label={`Interactive 3D model of the ${building.fullName}. Drag to rotate, scroll to zoom, click green dots for sensors.`} />
      <BuildingPicker value={buildingId} onChange={chooseBuilding} />
      {selectedFloor !== null && (
        <FloorPlan
          building={building}
          floor={selectedFloor}
          sensors={sensors}
          selectedSensor={selectedSensor}
          setSelectedSensor={setSelectedSensor}
          visible={planVisible}
          onBack={() => homeRef.current?.()}
          onDetails={(sensorObj) => {console.log("PASSING TO APP", sensorObj);onSensor(sensorObj);}}
          onNext={() => {
            const idx = floors.indexOf(selectedFloor);
            if (idx < floors.length - 1) {const newFloor = floors[idx + 1];
              const floorSensors =sensors.filter(s =>s.building === building.id &&Number(s.floor) === newFloor);
              setSelectedFloor(newFloor);
              if (floorSensors.length > 0) {setSelectedSensor(floorSensors[0]);}
            }
          }}

          onPrev={() => {
            const idx = floors.indexOf(selectedFloor);
            if (idx > 0) {const newFloor = floors[idx - 1];
              const floorSensors =sensors.filter(s =>s.building === building.id &&Number(s.floor) === newFloor);
              setSelectedFloor(newFloor);
              if (floorSensors.length > 0) {setSelectedSensor(floorSensors[0]);}
            }
          }}
        />
      )}
    </>
  );
}