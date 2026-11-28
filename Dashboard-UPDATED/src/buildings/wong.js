// M. H. Wong Building, 3610 University Street (Marosi + Troy / JLP, 1996–97). Modelled from photos:
// • left: smooth grey-stone block raised on white columns, with a dark zinc mansard top and a small glass lantern;
// • centre: wide stone stairs up to a glass entrance under a thin white canopy, with the large steel key
//   sculpture ("Transition muette") and the engraved "PAVILLON M.H. WONG / M.H. WONG BUILDING" wall;
// • right: 4-storey beige limestone block with grouped strip windows and small windows at the base;
// • behind it: a taller 6-storey block with metal-clad upper floors, a glass penthouse and exhaust stacks.
// Axes: +z = entrance (University Street) side, −z = back, +x = right as seen from the stairs.

const r = (id, name, side, x0, x1, kind = 'room') => ({ id, name, side, x0, x1, kind });
const CORE = r(null, 'Stairs / elevators', 'campus', -4.5, -0.5, 'core');

const PLANS = {
  0: { title: 'Level 0 · Labs', rooms: [
    r(null, 'Materials lab', 'street', -11, -4.5),
    r(null, 'Lower lobby', 'street', -4.5, -0.5, 'open'),
    r('0110', 'Teaching lab', 'street', -0.5, 9),
    r(null, 'Materials lab 2', 'campus', -11, -4.5),
    CORE,
    r(null, 'Chemical eng. lab', 'campus', -0.5, 9),
  ] },
  1: { title: 'Level 1 · Entrance & classrooms', rooms: [
    r(null, 'Covered entrance', 'street', -11, -4.5, 'open'),
    r(null, 'Entrance hall', 'street', -4.5, -0.5, 'open'),
    r('1020', 'Classroom', 'street', -0.5, 4.5),
    r(null, 'Classroom 2', 'street', 4.5, 9),
    r(null, 'Lecture room', 'campus', -11, -4.5),
    CORE,
    r(null, 'Labs', 'campus', -0.5, 9),
  ] },
  2: { title: 'Level 2 · Labs', rooms: [
    r(null, 'Offices', 'street', -11, -4.5),
    r(null, 'Atrium', 'street', -4.5, -0.5, 'open'),
    r(null, 'Teaching labs', 'street', -0.5, 9),
    r(null, 'Offices 2', 'campus', -11, -4.5),
    CORE,
    r(null, 'Research labs', 'campus', -0.5, 9),
  ] },
  3: { title: 'Level 3 · Chemical Engineering', rooms: [
    r(null, 'Offices', 'street', -11, -4.5),
    r(null, 'Atrium', 'street', -4.5, -0.5, 'open'),
    r('3060', 'Chem. Eng. office', 'street', -0.5, 4),
    r(null, 'Research labs', 'street', 4, 9),
    r(null, 'Meeting room', 'campus', -11, -4.5),
    CORE,
    r(null, 'Research labs', 'campus', -0.5, 9),
  ] },
  5: { title: 'Level 5 · Labs (rear tower)', rooms: [
    r(null, 'Roof of the lower blocks', 'street', -11, 9, 'void'),
    r(null, 'Roof', 'campus', -11, -0.5, 'void'),
    r(null, 'Research labs', 'campus', -0.5, 5),
    r(null, 'Offices', 'campus', 5, 9),
  ] },
};

// data = index in data.js sensors; x / z = spot on the 2D plan.
const SPOTS = [
  { data: 6, level: 5, x: 2.5, z: -2.6 },
  { data: 7, level: 3, x: 1.0, z: 0.9 },
  { data: 8, level: 2, x: 6.0, z: -2.6 },
  { data: 9, level: 1, x: 1.5, z: 0.9 },
  { data: 10, level: 0, x: 2.0, z: 0.9 },
];

export default {
  id: 'wong',
  name: 'Wong',
  fullName: 'M. H. Wong Building',
  address: '3610 University St',
  camera: { pos: [13, 8.5, 27], target: [-1, 4.4, -1] },   // from the front-right, like the photos
  footprint: { x0: -11, x1: 9, z0: -6.5, z1: 4.5 },
  planLabels: { top: 'Back', bottom: 'University Street (front stairs)' },
  glass: [[-0.5, 9, 'street'], [-4.5, -0.5, 'street'], [0, 8.7, 'campus']],
  plans: PLANS,
  // Markers sit on the limestone front; the Level 5 one sits on the front of the rear tower.
  sensors: SPOTS.map(s => ({ ...s, marker: [3.9, s.level * 1.6 + 0.95, s.level >= 4 ? -1 + 0.42 : 4.5 + 0.42] })),

  build({ THREE, span, box, std, H, group }) {
    const greyStone = std(0xa7a8a6, 0.9);
    const greyJoint = std(0x969795, 0.95);
    const zinc = std(0x5b6268, 0.45, 0.6);
    const zincSeam = std(0x6c747a, 0.4, 0.65);
    const limestone = std(0xd6cbb2, 0.92);
    const limeJoint = std(0xc4b89e, 0.95);
    const lightStone = std(0xcac8c1, 0.9);
    const metalPanel = std(0xaab1b6, 0.5, 0.3);
    const white = std(0xe8ebec, 0.5, 0.2);
    const frame = std(0xe2e5e6, 0.45, 0.3);
    const winGlass = std(0x6d8aa0, 0.12, 0.6);       // windows reflecting the sky
    const darkGlass = std(0x2f3a40, 0.2, 0.5);
    const dark = std(0x3b4246, 0.6, 0.4);
    const steel = std(0xcfd4d8, 0.35, 0.35);
    const stair = std(0xbdb7ab, 0.95);
    const plinth = std(0xe3e2da, 0.95);
    const glass = new THREE.MeshPhysicalMaterial({
      color: 0x9fbac0, metalness: 0.15, roughness: 0.12,
      transparent: true, opacity: 0.4, depthWrite: false, side: THREE.DoubleSide,
    });

    const front = 4.5, back = -6.5;
    const G = { x0: -11, x1: -2.2 };          // grey block
    const E = { x0: -4.5, x1: -0.5 };         // entrance
    const F = { x0: -0.5, x1: 9, z0: -1 };    // limestone block
    const T = { x0: 0, x1: 8.7, z0: back, z1: -1, top: 6 * H + 0.2 };   // rear tower

    box(32, 0.18, 24, -1, -0.1, -1, plinth);

    // Window helper on a face. face: 'front' (z = zf), 'right' (x = xf).
    function windowRow(face, at, u0, u1, y0, y1, panes, transom = true) {
      const out = 0.04;
      const P = (a0, a1, b0, b1, d0, d1, m) => (face === 'front'
        ? span(a0, a1, b0, b1, at + d0, at + d1, m)
        : span(at + d0, at + d1, b0, b1, a0, a1, m));
      P(u0 - 0.06, u1 + 0.06, y0 - 0.06, y1 + 0.06, 0, out, frame);
      P(u0, u1, y0, y1, out, out + 0.01, winGlass);
      for (let i = 1; i < panes; i++) {
        const u = u0 + ((u1 - u0) * i) / panes;
        P(u - 0.025, u + 0.025, y0, y1, out, out + 0.03, frame);
      }
      if (transom) P(u0, u1, y0 + (y1 - y0) * 0.38 - 0.02, y0 + (y1 - y0) * 0.38 + 0.02, out, out + 0.03, frame);
      P(u0 - 0.1, u1 + 0.1, y0 - 0.12, y0 - 0.06, 0, 0.08, face === 'front' ? limeJoint : limeJoint);   // sill
    }

    // ---------- Right: 4-storey limestone block ----------
    const fTop = 4 * H + 0.25;
    span(F.x0, F.x1, 0, fTop, F.z0, front, limestone);
    for (let y = 0.4; y < fTop - 0.1; y += 0.4) {                       // ashlar coursing
      span(F.x0, F.x1, y - 0.008, y + 0.008, front, front + 0.006, limeJoint);
      span(F.x1, F.x1 + 0.006, y - 0.008, y + 0.008, F.z0, front, limeJoint);
    }
    for (let x = F.x0 + 1.19; x < F.x1; x += 1.19) span(x - 0.008, x + 0.008, 0, fTop, front, front + 0.006, limeJoint);
    for (let z = F.z0 + 1.1; z < front; z += 1.1) span(F.x1, F.x1 + 0.006, 0, fTop, z - 0.008, z + 0.008, limeJoint);
    span(F.x0 - 0.05, F.x1 + 0.05, H - 0.05, H + 0.05, F.z0, front + 0.05, limeJoint);   // base course line
    span(F.x0 - 0.06, F.x1 + 0.06, fTop, fTop + 0.12, F.z0 - 0.06, front + 0.06, limeJoint); // coping
    // Small windows at the base, grouped strip windows above.
    for (let x = F.x0 + 0.55; x < F.x1 - 0.3; x += 1.05) windowRow('front', front, x - 0.22, x + 0.22, 0.45, 1.0, 1, false);
    for (let z = F.z0 + 0.6; z < front - 0.3; z += 1.05) windowRow('right', F.x1, z - 0.22, z + 0.22, 0.45, 1.0, 1, false);
    for (let level = 1; level < 4; level++) {
      const y0 = level * H + 0.42, y1 = level * H + 1.2;
      for (const [u0, u1, n] of [[0.2, 1.6, 2], [2.4, 5.4, 4], [6.3, 8.4, 3]]) windowRow('front', front, u0, u1, y0, y1, n);
      for (const [u0, u1, n] of [[-0.5, 1.5, 3], [2.0, 4.1, 3]]) windowRow('right', F.x1, u0, u1, y0, y1, n);
    }

    // ---------- Rear tower: taller, metal-clad upper floors, glass penthouse, stacks ----------
    span(T.x0, T.x1, 0, T.top, T.z0, T.z1, lightStone);
    span(T.x0 - 0.03, T.x1 + 0.03, 4 * H + 0.4, T.top, T.z0 - 0.03, T.z1 + 0.03, metalPanel);
    for (let level = 1; level < 6; level++) {
      const y0 = level * H + 0.4, y1 = level * H + 1.15;
      for (const [z0, z1] of [[-6.1, -4.3], [-3.6, -1.4]]) windowRow('right', T.x1 + 0.03, z0, z1, y0, y1, 3, false);
      if (level >= 4) for (const [u0, u1] of [[0.4, 2.6], [3.2, 5.4], [6.0, 8.2]]) windowRow('front', T.z1 + 0.03, u0, u1, y0, y1, 3, false);
    }
    span(T.x0, T.x1, T.top, T.top + 0.12, T.z0, T.z1, metalPanel);
    span(5.4, 8.4, T.top + 0.12, T.top + H * 0.8, -6, -2.6, glass);                    // glass penthouse
    for (const x of [5.4, 6.4, 7.4, 8.4]) span(x - 0.03, x + 0.03, T.top + 0.12, T.top + H * 0.8, -2.65, -2.55, frame);
    span(5.3, 8.5, T.top + H * 0.8, T.top + H * 0.8 + 0.1, -6.1, -2.5, metalPanel);
    span(0.6, 4.2, fTop + 0.12, fTop + 0.9, -0.9, 1.6, white);                         // white rooftop plant box
    for (const x of [1.3, 2.0]) {                                                       // exhaust stacks
      const stack = new THREE.Mesh(new THREE.CylinderGeometry(0.17, 0.17, 1.4, 16), steel);
      stack.position.set(x, fTop + 1.6, 0.4);
      group.add(stack);
    }

    // ---------- Centre: entrance, stairs, canopy, key sculpture ----------
    // Podium / landing at Level 1 under the grey block and entrance.
    span(-8.6, E.x1, 0, H, back, front - 0.2, greyJoint);
    // Wide stairs from the street up to the Level 1 landing.
    const steps = 9;
    for (let i = 0; i < steps; i++) {
      span(-8.2, E.x1, 0, H * (1 - i / steps), front - 0.2 + i * 0.36, front + 0.16 + i * 0.36, stair);
    }
    span(-8.6, -8.2, 0, H + 0.35, front - 0.2, front + steps * 0.36, greyJoint);       // stair side wall
    // Handrails.
    const run = steps * 0.36, rise = H;
    for (const x of [-2.6, -0.8]) {
      const rail = box(0.05, 0.05, Math.hypot(run, rise), x, rise / 2 + 0.9, front - 0.2 + run / 2, steel);
      rail.rotation.x = Math.atan2(rise, run);
      for (let k = 0; k <= 3; k++) {
        const z = front - 0.2 + (run * k) / 3;
        span(x - 0.025, x + 0.025, rise * (1 - k / 3), rise * (1 - k / 3) + 0.9, z - 0.025, z + 0.025, steel);
      }
    }
    // Glass entrance doors, recessed under the canopy.
    span(E.x0, E.x1, H, 2 * H - 0.05, front - 1.65, front - 1.6, glass);
    for (let i = 0; i <= 6; i++) {
      const x = E.x0 + ((E.x1 - E.x0) * i) / 6;
      span(x - 0.04, x + 0.04, H, 2 * H - 0.05, front - 1.7, front - 1.58, dark);
    }
    span(E.x0, E.x1, H + 1.15, H + 1.2, front - 1.7, front - 1.58, dark);
    span(E.x0, E.x1, H, 2 * H, back + 0.5, front - 1.7, darkGlass);                    // lobby behind the doors
    // Thin flat canopy with a white fascia.
    span(-4.9, -0.1, 2 * H - 0.02, 2 * H + 0.1, front - 1.7, front + 0.55, dark);
    span(-4.95, -0.05, 2 * H - 0.05, 2 * H + 0.22, front + 0.5, front + 0.6, white);
    span(-4.95, -4.85, 2 * H - 0.05, 2 * H + 0.22, front - 1.7, front + 0.6, white);
    span(-2.55, -2.45, H, 2 * H - 0.02, front + 0.25, front + 0.35, dark);              // canopy column
    // Tall glazed slot between the grey block and the limestone block (upper floors).
    span(G.x1, F.x0, 2 * H, 4 * H, front - 1.0, front - 0.95, glass);
    span(G.x1, F.x0, 2 * H, 4 * H, front - 1.3, front - 1.25, darkGlass);
    for (let level = 2; level <= 4; level++) span(G.x1, F.x0, level * H - 0.03, level * H + 0.03, front - 1.05, front - 0.9, frame);

    // Engraved wall: "PAVILLON M.H. WONG / M.H. WONG BUILDING".
    const canvas = document.createElement('canvas');
    canvas.width = 512; canvas.height = 128;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#8f908e'; ctx.fillRect(0, 0, 512, 128);
    ctx.fillStyle = '#e9e9e6'; ctx.textAlign = 'center';
    ctx.font = '600 34px system-ui, sans-serif';
    ctx.fillText('PAVILLON  M.H.  WONG', 256, 52);
    ctx.fillText('M.H.  WONG  BUILDING', 256, 98);
    const sign = new THREE.CanvasTexture(canvas);
    sign.colorSpace = THREE.SRGBColorSpace;
    const signMat = new THREE.MeshStandardMaterial({ map: sign, roughness: 0.9 });
    span(-7.2, -4.7, H, H + 0.95, front - 1.25, front - 0.95, greyJoint);
    const plate = new THREE.Mesh(new THREE.PlaneGeometry(2.3, 0.6), signMat);
    plate.position.set(-5.95, H + 0.5, front - 0.94);
    group.add(plate);

    // Key sculpture on the left of the stairs: steel key with a ring bow, toothed bit and a lattice stand.
    const key = new THREE.Group();
    key.position.set(-7.9, H, front - 0.6);
    group.add(key);
    const stand = new THREE.Mesh(new THREE.BoxGeometry(0.28, 1.2, 0.28), dark);
    stand.position.set(0.1, 0.6, 0);
    key.add(stand);
    for (let k = 0; k < 4; k++) {
      const brace = new THREE.Mesh(new THREE.BoxGeometry(0.4, 0.03, 0.3), steel);
      brace.position.set(0.1, 0.2 + k * 0.28, 0);
      brace.rotation.z = k % 2 ? 0.6 : -0.6;
      key.add(brace);
    }
    const bow = new THREE.Mesh(new THREE.TorusGeometry(0.42, 0.12, 12, 28), steel);
    bow.position.set(-0.55, 1.55, 0);
    key.add(bow);
    const shaft = new THREE.Mesh(new THREE.CylinderGeometry(0.1, 0.1, 1.8, 14), steel);
    shaft.position.set(0.45, 1.25, 0);
    shaft.rotation.z = Math.PI / 2 + 0.35;
    key.add(shaft);
    for (let t = 0; t < 4; t++) {
      const tooth = new THREE.Mesh(new THREE.BoxGeometry(0.12, 0.28, 0.12), dark);
      tooth.position.set(0.9 + t * 0.17, 0.95 - t * 0.06, 0);
      tooth.rotation.z = 0.35;
      key.add(tooth);
    }
    const blade = new THREE.Mesh(new THREE.BoxGeometry(0.9, 0.55, 0.05), steel);
    blade.position.set(-0.75, 0.75, 0.05);
    blade.rotation.z = 0.7;
    key.add(blade);

    // ---------- Left: grey stone block on columns, zinc mansard top, glass lantern ----------
    const gStone0 = 2 * H, gStone1 = 3.5 * H, gTop = 4 * H + 0.3;
    // Covered space under the block (Levels 0–1 on the left, Level 1 behind the stairs).
    span(G.x0, -8.6, 0, 2 * H, back, front - 2.6, greyJoint);
    span(G.x0 + 0.3, -8.6, 0.1, 2 * H - 0.1, front - 2.65, front - 2.6, darkGlass);
    span(-8.6, E.x0, H, 2 * H, back, front - 2.4, greyJoint);
    span(-8.6, E.x0, H + 0.1, 2 * H - 0.1, front - 2.45, front - 2.4, darkGlass);
    for (const [x, y0] of [[-10.6, 0], [-8.9, 0], [-6.2, H], [-4.9, H]]) {
      const col = new THREE.Mesh(new THREE.CylinderGeometry(0.2, 0.2, 2 * H - y0, 18), white);
      col.position.set(x, (2 * H + y0) / 2, front - 0.45);
      group.add(col);
    }
    for (const z of [front - 3.8, back + 1.5]) {
      const col = new THREE.Mesh(new THREE.CylinderGeometry(0.2, 0.2, 2 * H, 18), white);
      col.position.set(G.x0 + 0.45, H, z);
      group.add(col);
    }
    // Stone mass.
    span(G.x0, G.x1, gStone0, gStone1, back, front, greyStone);
    for (let y = gStone0 + 0.45; y < gStone1; y += 0.45) {
      span(G.x0, G.x1, y - 0.008, y + 0.008, front, front + 0.006, greyJoint);
      span(G.x0 - 0.006, G.x0, y - 0.008, y + 0.008, back, front, greyJoint);
    }
    for (let x = G.x0 + 0.9; x < G.x1; x += 0.9) span(x - 0.008, x + 0.008, gStone0, gStone1, front, front + 0.006, greyJoint);
    // Strip window wrapping the left corner, plus a few small square windows.
    span(G.x0 + 0.2, -7.4, gStone0 + 0.45, gStone0 + 1.15, front, front + 0.04, frame);
    span(G.x0 + 0.25, -7.45, gStone0 + 0.5, gStone0 + 1.1, front + 0.04, front + 0.05, winGlass);
    span(G.x0 - 0.04, G.x0, gStone0 + 0.45, gStone0 + 1.15, front - 4.5, front - 0.2, frame);
    span(G.x0 - 0.05, G.x0 - 0.04, gStone0 + 0.5, gStone0 + 1.1, front - 4.45, front - 0.25, winGlass);
    for (let k = 0; k < 4; k++) {
      const x = -10.3 + k * 1.0;
      span(x - 0.03, x + 0.03, gStone0 + 0.5, gStone0 + 1.1, front + 0.04, front + 0.07, frame);
    }
    for (const x of [-5.6, -3.4]) span(x - 0.12, x + 0.12, gStone0 + 0.55, gStone0 + 0.79, front, front + 0.04, darkGlass);
    // Zinc mansard storey, sloping back from the stone edge.
    const mH = gTop - gStone1, lean = 0.55;
    span(G.x0 + 0.3, G.x1 - 0.3, gStone1, gTop, back + 0.3, front - lean, zinc);
    const slope = new THREE.Mesh(new THREE.BoxGeometry(G.x1 - G.x0 - 0.2, Math.hypot(mH, lean), 0.08), zinc);
    slope.position.set((G.x0 + G.x1) / 2, gStone1 + mH / 2, front - lean / 2 - 0.04);
    slope.rotation.x = -Math.atan2(lean, mH);
    group.add(slope);
    for (let x = G.x0 + 0.5; x < G.x1 - 0.2; x += 0.45) {
      const seam = new THREE.Mesh(new THREE.BoxGeometry(0.03, Math.hypot(mH, lean), 0.03), zincSeam);
      seam.position.set(x, gStone1 + mH / 2, front - lean / 2 + 0.01);
      seam.rotation.x = -Math.atan2(lean, mH);
      group.add(seam);
    }
    span(G.x0 + 0.2, G.x1 - 0.2, gTop, gTop + 0.08, back + 0.2, front - lean + 0.05, dark);
    // Small glass lantern on the roof.
    span(-9.2, -8.0, gTop + 0.08, gTop + 1.0, -1.6, -0.4, glass);
    span(-9.25, -7.95, gTop + 1.0, gTop + 1.08, -1.65, -0.35, frame);
    for (const [x, z] of [[-9.2, -0.4], [-8.0, -0.4], [-9.2, -1.6], [-8.0, -1.6]]) span(x - 0.03, x + 0.03, gTop + 0.08, gTop + 1.0, z - 0.03, z + 0.03, frame);
  },
};