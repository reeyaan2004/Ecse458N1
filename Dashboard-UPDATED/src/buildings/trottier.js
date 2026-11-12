// Lorne M. Trottier Building, 3630 University Street (Marosi + Troy / JLP, 2004).
// Modelled from photos: grey stone corner block + glass ribbon façade on University Street,
// stacked bands of windows and fins on the Tomlinson Square side, dark zinc stair tower at the south end.
// Axes: +z = University Street, −z = campus, −x = south (Rutherford), +x = north.

const r = (id, name, side, x0, x1, kind = 'room') => ({ id, name, side, x0, x1, kind });
const STAIRS = r(null, 'Stairs', 'campus', -10, -7.6, 'core');
const smallRooms = (side, x0, n, w, kind = 'room') =>
  Array.from({ length: n }, (_, i) => r(null, '', side, x0 + i * w, x0 + (i + 1) * w, kind));
const PLANS = {
  0: { title: 'Level 0 · Basement (ECSE 211)', windows: false, rooms: [
    STAIRS,
    r('0070', 'Classroom', 'street', -10, -4.5),
    r('0060', 'Classroom', 'campus', -7.6, -4.5),
    r('0100', 'Auditorium', 'full', -4.5, 3),
    r('0090', 'ECSE 211 design lab', 'street', 3, 10),
    r('0110', 'ECSE 211 design lab', 'campus', 3, 10),
  ], notes: [{ text: '← Tunnel to Rutherford', x: -7.0, z: 0 }] },
  1: { title: 'Level 1 · Cafeteria & classrooms', rooms: [
    STAIRS,
    r(null, 'Entrance', 'street', -10, -5.5, 'open'),
    r('1080', 'Classroom', 'street', -5.5, 0),
    r('1100', 'Large classroom', 'street', 0, 10),
    r(null, 'Cafeteria seating', 'campus', -7.6, 2, 'open'),
    r(null, 'Food counter', 'campus', 2, 4.5),
    r('1090', 'Classroom', 'campus', 4.5, 10),
  ] },
  2: { title: 'Level 2 · Lounge & classrooms', rooms: [
    STAIRS,
    r('2100', 'Classroom', 'street', -10, -4),
    r(null, 'Seating area', 'street', -4, 3, 'open'),
    r('2120', 'Classroom', 'street', 3, 10),
    r(null, 'Lounge · couches', 'campus', -7.6, 5, 'open'),
    r('2110', 'Classroom', 'campus', 5, 10),
  ] },
  3: { title: 'Level 3 · Study rooms & classrooms', rooms: [
    STAIRS,
    r('3120', 'Classroom', 'street', -10, -4),
    r(null, 'Study area', 'street', -4, 4, 'open'),
    r(null, 'Study room', 'street', 4, 6), r(null, 'Study room', 'street', 6, 8), r(null, 'Study room', 'street', 8, 10),
    r(null, 'Classroom', 'campus', -7.6, -2.5),
    r(null, 'Study area', 'campus', -2.5, 4, 'open'),
    r(null, 'Study room', 'campus', 4, 6), r(null, 'Study room', 'campus', 6, 8), r(null, 'Study room', 'campus', 8, 10),
  ] },
  4: { title: 'Level 4 · ECE labs', rooms: [
    STAIRS,
    r('4060', 'Digital logic', 'street', -10, -4.2),
    r('4090', 'Test & measurement', 'street', -4.2, -0.4),
    r('4110', 'Computer org.', 'street', -0.4, 3.2),
    r('4120', 'Digital systems', 'street', 3.2, 6.2),
    r('4140', 'Service counter', 'street', 6.2, 10),
    r('4070', 'Photonics', 'campus', -7.6, -4.2),
    r(null, 'Open study · 51 seats', 'campus', -4.2, 2.5, 'open'),
    ...smallRooms('campus', 2.5, 3, 0.7),
    r('4160', 'Microprocessors', 'campus', 4.6, 7.4),
    r('4180', 'Telecom / DSP', 'campus', 7.4, 10),
  ], notes: [{ text: '↑ 3 study rooms', x: 3.55, z: 0 }] },
  5: { title: 'Level 5 · ECE labs & study rooms', rooms: [
    STAIRS,
    r('5060', 'Electronics', 'street', -10, -5.5),
    r('5110', 'Control & robotics', 'street', -5.5, -2),
    r('5120', 'Electric circuits', 'street', -2, 3),
    r('5150', 'EM waves', 'street', 3, 6.5),
    r('5140', 'Power lab', 'street', 6.5, 10),
    r('5070', 'Microelectronics', 'campus', -7.6, -4.5),
    r(null, 'Open study · 69 seats', 'campus', -4.5, 2.5, 'open'),
    ...smallRooms('campus', 2.5, 5, 0.7),
    r(null, 'ECE lab', 'campus', 6, 10),
  ], notes: [{ text: '↑ 5 study rooms', x: 4.25, z: 0 }] },
};
// One sensor per floor. data = index in data.js sensors; x / z = spot on the 2D plan.
const SPOTS = [
  { level: 5, x: -0.5, z: 1.3 },   // Sensor 1 → 5120 Electric circuits
  { level: 5, x: 5.0, z: 1.3 },    // 5150 EM waves
  { level: 5, x: -6.0, z: -1.3 },  // 5070 Microelectronics
  { level: 5, x: 0.0, z: -1.3 },   // Open study

  { level: 4, x: -3.3, z: 1.3 },   // Sensor 2 → 4090 Test & measurement
  { level: 4, x: -7.0, z: 1.3 },   // 4060 Digital logic
  { level: 4, x: 4.5, z: 1.3 },    // 4120 Digital systems
  { level: 4, x: 8.5, z: -1.3 },   // 4180 Telecom
  
  { level: 3, x: 0.0, z: 1.3 },    // Sensor 3 → Study area
  { level: 2, x: -6.0, z: -1.3 },  // Sensor 4 → Lounge
  { level: 1, x: -3.0, z: -1.3 },  // Sensor 5 → Cafeteria
  { level: 0, x: 5.0, z: 1.3 },    // Sensor 6 → 0090 ECSE 211 lab
];


export default {
  id: 'trottier',
  name: 'Trottier',
  fullName: 'Lorne M. Trottier Building',
  address: '3630 University St',
  camera: { pos: [-20, 11.5, 25], target: [-0.5, 4.8, 0] },
  footprint: { x0: -10, x1: 10, z0: -3.75, z1: 3.75 },
  planLabels: { top: 'Tomlinson Square (campus)', bottom: 'University Street' },
  glass: [[-3, 10, 'street'], [-7.6, 10, 'campus']],
  plans: PLANS,
  sensors: SPOTS.map((s, i) => ({ ...s, data: i, marker: [-1.7, s.level * 1.6 + 0.95, 3.75 + 0.42] })),

  build({ THREE, span, box, std, H, group }) {
    const stoneMat = std(0x8e8c8b, 0.9);            // grey slate-like stone cladding
    const stoneJointMat = std(0x82807e, 0.95);
    const penthouseMat = std(0xa3a19e, 0.9);
    const zincMat = std(0x4c545a, 0.5, 0.55);       // dark standing-seam zinc
    const zincRibMat = std(0x5d666c, 0.45, 0.6);
    const darkMat = std(0x3b4246, 0.6, 0.4);        // dark steel / soffits / columns
    const slabEdgeMat = std(0x4a5257, 0.6, 0.35);
    const lightEdgeMat = std(0xb3b9bb, 0.6, 0.3);
    const whiteFrameMat = std(0xdfe4e3, 0.5, 0.2);
    const finMat = std(0xc2d5da, 0.45, 0.3);        // pale blue-grey vertical fins
    const mullionMat = std(0x56636a, 0.5, 0.5);
    const spandrelMat = std(0xc3d2d6, 0.5, 0.2);
    const interiorMat = std(0x8f9ca2, 1);
    const warmInteriorMat = std(0xb3a184, 1);
    const roofMat = std(0xa9aeb0, 0.9);
    const paverMat = std(0xbdb8ae, 0.95);
    const plantMat = std(0x6d8a5d, 1);
    const plinthMat = std(0xe3e2da, 0.95);
    const lampMat = new THREE.MeshBasicMaterial({ color: 0xffd98a });
    const glassMat = new THREE.MeshPhysicalMaterial({
      color: 0x9fbac0, metalness: 0.15, roughness: 0.12,
      transparent: true, opacity: 0.32, depthWrite: false, side: THREE.DoubleSide,
    });
    const darkGlassMat = std(0x42555f, 0.15, 0.6);   // punched windows in the stone

    const main = { x: 0, width: 20, depth: 7.5 };
    const front = main.depth / 2;   // University Street face
    const back = -main.depth / 2;   // campus face
    const S = -10, N = 10;          // south / north ends
    const block = { x0: S, x1: -4.5, z0: -1 };   // stone corner block footprint
    const zinc = { x0: S, x1: -7.6 };            // zinc stair tower (south end, campus side)
    const barTop = 6 * H;                        // roof of the main bar
    const top = 6 * H + 0.5;                     // top of the stone block (a little above the glass bar)

    // ---------- Base and campus terrace ----------
    // Campus ground is at Level 2 (the lounge); a sunken planter shows Level 1; Level 0 is fully buried.
    box(N - S + 12, 0.18, 19, 0, -0.1, -1.5, plinthMat);
    span(-11, 12, 0, 2 * H, back - 6, back - 1.6, paverMat);          // Tomlinson Square terrace
    span(N - 4, 12, 0, 2 * H, back - 1.6, back, paverMat);
    span(-7.6, -1.5, 0, 2 * H, back - 1.6, back, paverMat);
    span(-1.5, N - 4, 0, H * 1.3, back - 1.6, back, plantMat);        // sunken planter in front of Level 1
    for (let i = 0; i < 5; i++) span(12 + i * 0.4, 12.4 + i * 0.4, 0, 2 * H * (1 - (i + 1) / 6), back - 6, back, paverMat);

    // ---------- Interior (gives the glass depth) ----------
    for (let level = 0; level < 6; level++) {
      const y0 = level * H;
      span(-7.4, N - 0.3, y0 + 0.08, y0 + H - 0.08, back + 0.35, level < 2 ? front - 1.3 : front - 0.35, level === 1 || level === 2 ? warmInteriorMat : interiorMat);
      span(-7.6, N, y0 - 0.07, y0 + 0.07, back, front, slabEdgeMat);
    }

    // ---------- Campus façade: stacked bands (Levels 3–5) ----------
    const bandX = f => N - f * (N - zinc.x1);   // f = 0 at the north end, 1 at the zinc tower
    function glassRun(x0, x1, y0, y1, z) {
      span(x0, x1, y0, y1, z - 0.025, z + 0.025, glassMat);
    }
    function mullions(x0, x1, y0, y1, z, step, mat = mullionMat, transoms = []) {
      const n = Math.max(1, Math.round((x1 - x0) / step));
      for (let i = 0; i <= n; i++) span(x0 + ((x1 - x0) * i) / n - 0.03, x0 + ((x1 - x0) * i) / n + 0.03, y0, y1, z - 0.05, z + 0.05, mat);
      transoms.forEach(t => span(x0, x1, y0 + t - 0.025, y0 + t + 0.025, z - 0.05, z + 0.05, mat));
    }
    const segment = {
      win(x0, x1, y0) {
        mullions(x0, x1, y0 + 0.16, y0 + H - 0.08, back - 0.06, 0.55, whiteFrameMat, [0.5, 0.95]);
      },
      frame(x0, x1, y0) {
        const z0 = back - 0.5, z1 = back - 0.02;
        span(x0, x1, y0 + 0.14, y0 + 0.28, z0, z1, whiteFrameMat);
        span(x0, x1, y0 + H - 0.2, y0 + H - 0.06, z0, z1, whiteFrameMat);
        span(x0, x0 + 0.14, y0 + 0.14, y0 + H - 0.06, z0, z1, whiteFrameMat);
        span(x1 - 0.14, x1, y0 + 0.14, y0 + H - 0.06, z0, z1, whiteFrameMat);
        mullions(x0, x1, y0 + 0.28, y0 + H - 0.2, back - 0.3, 0.6, whiteFrameMat, [0.4, 0.85]);
      },
      fins(x0, x1, y0) {
        const n = Math.round((x1 - x0) / 0.3);
        for (let i = 0; i <= n; i++) {
          const x = x0 + ((x1 - x0) * i) / n;
          span(x - 0.025, x + 0.025, y0 + 0.18, y0 + H - 0.1, back - 0.3, back - 0.08, finMat);
        }
        span(x0, x1, y0 + H - 0.16, y0 + H - 0.08, back - 0.36, back - 0.06, finMat);
      },
    };
    const bands = {
      5: [[0, 0.2, 'frame'], [0.2, 0.43, 'fins'], [0.43, 0.55, 'win'], [0.55, 1, 'fins']],
      4: [[0, 0.1, 'win'], [0.1, 0.57, 'frame'], [0.57, 1, 'fins']],
      3: [[0, 0.22, 'fins'], [0.22, 0.43, 'win'], [0.43, 0.78, 'fins'], [0.78, 1, 'win']],
    };
    for (const [lvl, segs] of Object.entries(bands)) {
      const y0 = Number(lvl) * H;
      glassRun(zinc.x1, N, y0 + 0.08, y0 + H - 0.08, back);
      span(zinc.x1, N + 0.1, y0 - 0.02, y0 + 0.16, back - 0.32, back, slabEdgeMat);   // dark band between floors
      segs.forEach(([f0, f1, kind]) => segment[kind](bandX(f1), bandX(f0), y0));
    }
    span(zinc.x1, N + 0.1, barTop - 0.05, barTop + 0.22, back - 0.32, back, slabEdgeMat); // roof edge

    // Level 0 (basement): solid wall, no windows. Levels 1–2: recessed glass, thin dark canopy above.
    span(zinc.x1, N, 0, H, back + 0.2, back + 0.4, stoneMat);
    for (const level of [1, 2]) {
      const y0 = level * H;
      glassRun(zinc.x1, N, y0 + 0.08, y0 + H - 0.08, back + 0.3);
      mullions(zinc.x1, N, y0 + 0.08, y0 + H - 0.08, back + 0.3, 1.1, mullionMat, [H * 0.72]);
    }
    span(zinc.x1, N + 0.2, 3 * H - 0.14, 3 * H - 0.02, back - 0.9, back + 0.3, darkMat);

    // Steel pergola canopy at the campus entrance (on the Level 2 terrace).
    const pg = 2 * H;
    const pz0 = back - 4.4, pz1 = back - 0.1;
    for (const x of [-7.6, -2.4]) span(x - 0.1, x + 0.1, pg, pg + 1.5, pz0 + 0.1, pz0 + 0.3, darkMat);
    span(-8.2, -1.8, pg + 1.5, pg + 1.7, pz0, pz0 + 0.14, darkMat);
    span(-8.2, -1.8, pg + 1.5, pg + 1.7, pz1 - 0.14, pz1, darkMat);
    for (const x of [-8.2, -1.94]) span(x, x + 0.14, pg + 1.5, pg + 1.7, pz0, pz1, darkMat);
    span(-8.2, -1.8, pg + 1.62, pg + 1.68, pz1 - 1.6, pz1, darkMat);
    for (let i = 0; i < 6; i++) { const x = -7.6 + i * 1.04; span(x - 0.04, x + 0.04, pg + 1.56, pg + 1.66, pz0, pz1 - 1.6, darkMat); }

    // ---------- Zinc stair tower (south end, campus side) ----------
    span(zinc.x0, zinc.x1, 0, top + 0.1, back, block.z0, zincMat);
    for (let i = 0; i <= 10; i++) { const x = zinc.x0 + 0.1 + i * 0.22; span(x - 0.02, x + 0.02, 0, top + 0.1, back - 0.04, back, zincRibMat); }
    for (let i = 0; i <= 11; i++) { const z = back + 0.1 + i * 0.23; span(S - 0.04, S, 0, top + 0.1, z - 0.02, z + 0.02, zincRibMat); }
    for (let level = 1; level < 6; level++) span(S - 0.05, S, level * H + 0.3, level * H + 1.3, -2.4, -1.9, darkGlassMat);

    // ---------- Stone corner block (University St / south corner) ----------
    // Level 0: windowless stone plinth (basement).
    span(S, -3.0, 0, H, block.z0, front, stoneMat);
    span(S - 0.01, -3.0, H - 0.04, H, block.z0, front + 0.01, stoneJointMat);
    // Level 1: dark recessed base with columns.
    span(block.x0 + 0.6, -3.0, H, 2 * H, block.z0, front - 0.6, darkMat);
    span(block.x0 + 0.62, -3.2, H + 0.1, 2 * H - 0.1, front - 0.65, front - 0.6, glassMat);
    for (const x of [-9.7, -7.5, -5.3, -3.3]) span(x - 0.13, x + 0.13, H, 2 * H, front - 0.3, front - 0.04, darkMat);
    for (const z of [0.2, 2.2]) span(S + 0.04, S + 0.3, H, 2 * H, z - 0.13, z + 0.13, darkMat);
    span(S - 0.15, -3.0, 2 * H - 0.05, 2 * H + 0.18, block.z0, front + 0.15, darkMat);   // heavy soffit plate
    // Level 2: band of horizontal dark glass louvres wrapping the corner.
    span(S, block.x1, 2 * H + 0.18, 3 * H, block.z0, front, darkGlassMat);
    for (let i = 0; i < 5; i++) {
      const y = 2 * H + 0.35 + i * 0.27;
      span(S - 0.12, block.x1, y, y + 0.05, front - 0.02, front + 0.12, darkMat);
      span(S - 0.12, S, y, y + 0.05, block.z0, front + 0.12, darkMat);
    }
    // Levels 3–5: solid stone mass with stone-panel joints.
    const stoneBase = 3 * H;
    span(S, block.x1, stoneBase, top, block.z0, front, stoneMat);
    for (let i = 1; i < 6; i++) {
      const y = stoneBase + (i * (top - stoneBase)) / 6;
      span(S - 0.01, block.x1, y - 0.012, y + 0.012, front, front + 0.01, stoneJointMat);
      span(S - 0.01, S, y - 0.012, y + 0.012, block.z0, front, stoneJointMat);
    }
    for (let i = 1; i < 7; i++) {
      span(S + (i * (block.x1 - S)) / 7 - 0.012, S + (i * (block.x1 - S)) / 7 + 0.012, stoneBase, top, front, front + 0.01, stoneJointMat);
      span(S - 0.01, S, stoneBase, top, block.z0 + (i * (front - block.z0)) / 6 - 0.012, block.z0 + (i * (front - block.z0)) / 6 + 0.012, stoneJointMat);
    }
    // Punched windows: dark glass, a pale lower panel on each floor, thin light frame.
    function streetWindow(x0, x1, y0, y1) {
      span(x0 - 0.06, x1 + 0.06, y0 - 0.06, y1 + 0.06, front, front + 0.03, lightEdgeMat);
      span(x0, x1, y0, y1, front + 0.03, front + 0.05, darkGlassMat);
      for (let y = y0; y < y1 - 0.2; y += H) span(x0, x1, y, y + 0.32, front + 0.05, front + 0.06, spandrelMat);
    }
    function endWindow(z0, z1, y0, y1) {
      span(S - 0.03, S, y0 - 0.06, y1 + 0.06, z0 - 0.06, z1 + 0.06, lightEdgeMat);
      span(S - 0.05, S - 0.03, y0, y1, z0, z1, darkGlassMat);
      for (let y = y0; y < y1 - 0.2; y += H) span(S - 0.06, S - 0.05, y, y + 0.32, z0, z1, spandrelMat);
    }
    streetWindow(-6.7, -5.2, 3 * H + 0.15, 5 * H - 0.15);
    streetWindow(-6.2, -4.95, 5 * H + 0.2, top - 0.2);
    endWindow(-0.85, 1.7, 3 * H + 0.25, 4 * H - 0.12);
    endWindow(-0.7, 0.5, 4 * H + 0.2, 6 * H - 0.2);
    span(S - 0.05, block.x1 + 0.05, top - 0.02, top + 0.12, block.z0, front + 0.05, stoneJointMat); // coping

    // Narrow glass slot, then a tall stone fin standing proud of the street façade.
    span(block.x1, -4.2, 2 * H + 0.18, top, front - 0.6, front - 0.1, darkGlassMat);
    for (let level = 3; level < 6; level++) span(-4.4, -4.3, level * H + 0.8, level * H + 0.92, front - 0.1, front - 0.08, lampMat);
    span(-4.2, -3.0, 2 * H + 0.18, top, front - 2.4, front + 0.15, stoneMat);
    for (let i = 1; i < 7; i++) span(-4.21, -2.99, 2 * H + 0.18 + i * 0.95, 2 * H + 0.2 + i * 0.95, front + 0.15, front + 0.16, stoneJointMat);

    // ---------- University Street ribbon façade (north of the fin) ----------
    const rx0 = -3.0;
    // Level 0 (basement): stone wall with metal grilles, no windows.
    span(rx0, N, 0, H, front - 0.3, front, stoneMat);
    for (let i = 0; i < 8; i++) {
      const x = rx0 + 0.6 + i * 1.6;
      span(x, x + 1.0, 0.35, 1.15, front, front + 0.04, darkMat);
      for (let k = 0; k < 7; k++) span(x + 0.07 + k * 0.145, x + 0.11 + k * 0.145, 0.38, 1.12, front + 0.04, front + 0.07, mullionMat);
    }
    // Level 1: deep dark recess under the glass floors.
    span(rx0, N, H, 2 * H, front - 1.2, front - 1.0, darkMat);
    glassRun(rx0, N, H + 0.1, 2 * H - 0.1, front - 1.0);
    // Levels 2–5: continuous glass curtain wall, pale lower panels, light slab edges.
    for (let level = 2; level < 6; level++) {
      const y0 = level * H;
      glassRun(rx0, N, y0 + 0.08, y0 + H - 0.08, front);
      span(rx0, N, y0 + 0.08, y0 + H * 0.3, front + 0.02, front + 0.04, spandrelMat);
      mullions(rx0, N, y0 + 0.08, y0 + H - 0.08, front + 0.05, 0.95, mullionMat, [H * 0.3]);
      span(rx0, N + 0.05, y0 - 0.06, y0 + 0.08, front - 0.1, front + 0.28, lightEdgeMat);
    }
    span(rx0, N + 0.05, barTop - 0.06, barTop + 0.2, front - 0.1, front + 0.28, lightEdgeMat);

    // North end wall.
    span(N, N + 0.3, 0, barTop + 0.2, back, front, stoneMat);
    for (let level = 2; level < 6; level++) span(N + 0.3, N + 0.32, level * H + 0.3, level * H + 1.3, -2.5, 2.5, darkGlassMat);

    // ---------- Roof ----------
    span(block.x1, N, barTop, barTop + 0.14, back, front, roofMat);
    span(zinc.x1, block.x1, barTop, barTop + 0.14, back, block.z0, roofMat);
    span(1.5, N - 0.6, barTop + 0.14, barTop + 1.35, -2.2, 2.4, penthouseMat);   // stone penthouse
    span(-2.5, 0.5, barTop + 0.14, barTop + 0.8, -2.0, 0.6, roofMat);
    for (const [x, z] of [[-1.5, 2.0], [0.2, 2.6], [-3.2, -2.6]]) {
      const vent = new THREE.Mesh(new THREE.CylinderGeometry(0.35, 0.35, 0.18, 20), lightEdgeMat);
      vent.position.set(x, barTop + 0.23, z);
      group.add(vent);
    }

  },
};