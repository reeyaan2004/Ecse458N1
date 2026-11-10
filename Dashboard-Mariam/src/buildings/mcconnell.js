// McConnell Engineering Building, 3480 University Street (Fleming & Smith, 1959; upper floors added later).
// Modelled from photos:
// • a 9-storey beige limestone slab along University Street: stone corner piers, wide fields of
//   alternating dark grey spandrel bands and white-framed ribbon windows (with window AC units),
//   a dark glazed ground floor, a plain stone centre bay with a framed window field above three
//   slender carved reliefs, and a thin dark coping;
// • an 8-storey wing reaching toward campus, whose face is a stone-framed grid of vertical stone fins
//   with dark spandrel panels, topped by a dark louvred penthouse, with a canopied entrance at its base.
// Axes: +z = University Street, −z = campus, +x = right as seen from University Street.

const r = (id, name, side, x0, x1, kind = 'room') => ({ id, name, side, x0, x1, kind });
const STAIRS = r(null, 'Stairs', 'campus', -12, -10, 'core');
const OUTSIDE = r(null, 'Outside (campus side)', 'campus', -1, 12, 'void');

const PLANS = {
  0: { title: 'Level 0 · EUS & classrooms', rooms: [
    r('7', 'EUS office', 'street', -12, -8.5),
    r(null, 'G-Store', 'street', -8.5, -5.5),
    r(null, 'Frostbite', 'street', -5.5, -3),
    r(null, 'Common room', 'street', -3, 3, 'open'),
    r('011', 'Classroom', 'street', 3, 7.5),
    r('13', 'Classroom', 'street', 7.5, 12),
    STAIRS,
    r(null, 'CopiEUS', 'campus', -10, -6.5),
    r(null, 'Campus entrance', 'campus', -6.5, -1, 'open'),
    OUTSIDE,
  ] },
  1: { title: 'Level 1 · Lecture theatre', rooms: [
    r(null, 'Offices', 'street', -12, -6),
    r(null, 'Lecture theatre', 'street', -6, 2),
    r('103', 'Seminar room', 'street', 2, 7),
    r(null, 'Classroom', 'street', 7, 12),
    STAIRS,
    r(null, 'Offices', 'campus', -10, -6),
    r(null, 'Labs', 'campus', -6, -1),
    OUTSIDE,
  ] },
  3: { title: 'Level 3 · Classrooms & Bioengineering', rooms: [
    r(null, 'Offices', 'street', -12, -6),
    r(null, 'Lecture theatre (upper)', 'street', -6, 2),
    r('304', 'Classroom', 'street', 2, 7),
    r('320', 'Grad classroom', 'street', 7, 12),
    STAIRS,
    r('350', 'Bioengineering office', 'campus', -10, -5),
    r(null, 'Labs', 'campus', -5, -1),
    OUTSIDE,
  ] },
  4: { title: 'Level 4 · Centre for Intelligent Machines', rooms: [
    r(null, 'Centre for Intelligent Machines', 'street', -12, 4),
    r(null, 'Offices', 'street', 4, 12),
    STAIRS,
    r(null, 'Robotics labs', 'campus', -10, -1),
    OUTSIDE,
  ] },
  6: { title: 'Level 6 · Electrical & Computer Engineering', rooms: [
    r(null, 'Offices', 'street', -12, -1),
    r('602', 'ECE student office', 'street', -1, 3),
    r('633', 'ECE main office', 'street', 3, 8),
    r(null, 'Offices', 'street', 8, 12),
    STAIRS,
    r(null, 'Research labs', 'campus', -10, -1),
    OUTSIDE,
  ] },
};

// data = index in data.js sensors; x / z = spot on the 2D plan.
const SPOTS = [
  { data: 15, level: 6, x: 5.0, z: 0.4 },
  { data: 16, level: 4, x: -4.0, z: 0.4 },
  { data: 17, level: 3, x: 9.5, z: 0.4 },
  { data: 18, level: 1, x: 4.5, z: 0.4 },
  { data: 19, level: 0, x: -1.0, z: 0.4 },
];

export default {
  id: 'mcconnell',
  name: 'McConnell',
  fullName: 'McConnell Engineering Building',
  address: '3480 University St',
  camera: { pos: [22, 9, 31], target: [0, 6.5, -1] },   // from University Street, like the street photo
  footprint: { x0: -12, x1: 12, z0: -7, z1: 4 },
  planLabels: { top: 'Campus', bottom: 'University Street' },
  glass: [[-10.8, -3.6, 'street'], [3.6, 10.8, 'street'], [-10.4, -2.6, 'campus']],
  plans: PLANS,
  sensors: SPOTS.map(s => ({ ...s, marker: [7.2, s.level * 1.6 + 0.95, 4 + 0.42] })),

  build({ THREE, span, box, std, H, group }) {
    const stone = std(0xd2c8b3, 0.92);           // beige limestone
    const stoneShade = std(0xc3b9a3, 0.94);
    const coping = std(0x4d5357, 0.6, 0.3);
    const spandrel = std(0x5c6469, 0.6, 0.3);    // dark grey bands / panels
    const frame = std(0xe9ecec, 0.45, 0.2);      // white window frames
    const winGlass = std(0x8ea4b2, 0.15, 0.5);
    const darkGlass = std(0x2f383d, 0.25, 0.5);
    const acUnit = std(0xd9dcdc, 0.6, 0.2);
    const louvre = std(0x40474c, 0.5, 0.5);
    const paver = std(0xbdb8ae, 0.95);
    const plinth = std(0xe3e2da, 0.95);
    const glass = new THREE.MeshPhysicalMaterial({
      color: 0x9fbac0, metalness: 0.15, roughness: 0.12,
      transparent: true, opacity: 0.4, depthWrite: false, side: THREE.DoubleSide,
    });

    const RECESS = 0.25;                         // window fields sit this far behind the stone face
    const B = { x0: -12, x1: 12, z0: -2, z1: 4, levels: 9 };      // main slab on University Street
    const W = { x0: -12, x1: -1, z0: -7, z1: -2, levels: 8 };     // wing toward campus
    const bTop = B.levels * H, wTop = W.levels * H;

    box(36, 0.18, 26, 0, -0.1, -1.5, plinth);
    span(-1, 12, 0, 0.06, -7, -2, paver);

    // Solid cores, inset so the window fields read as recessed between stone piers.
    span(B.x0 + RECESS, B.x1 - RECESS, 0, bTop, B.z0 + RECESS, B.z1 - RECESS, stoneShade);
    span(W.x0 + RECESS, W.x1 - RECESS, 0, wTop, W.z0 + RECESS, W.z1, stoneShade);

    // A face helper: u runs along the face, d is depth outward from the face plane `at`.
    function face(axis, at, out) {
      return (u0, u1, y0, y1, d0, d1, m) => {
        const a = at + out * d0, b = at + out * d1;
        return axis === 'x'
          ? span(u0, u1, y0, y1, Math.min(a, b), Math.max(a, b), m)
          : span(Math.min(a, b), Math.max(a, b), y0, y1, u0, u1, m);
      };
    }
    const stonePier = (P, u0, u1, y0, y1) => P(u0, u1, y0, y1, -RECESS, 0, stone);
    // Horizontal field: dark spandrel band + white-framed ribbon window on every level.
    function fieldH(P, u0, u1, l0, l1, seed = 0) {
      for (let level = l0; level <= l1; level++) {
        const y0 = level * H, yw = y0 + 0.62;
        P(u0, u1, y0, yw, -RECESS, -RECESS + 0.04, spandrel);
        P(u0, u1, yw, y0 + H, -RECESS, -RECESS + 0.02, winGlass);
        P(u0, u1, yw - 0.03, yw + 0.03, -RECESS, -RECESS + 0.08, frame);
        P(u0, u1, y0 + H - 0.05, y0 + H, -RECESS, -RECESS + 0.08, frame);
        const n = Math.max(1, Math.round((u1 - u0) / 0.45));
        for (let i = 0; i <= n; i++) {
          const u = u0 + ((u1 - u0) * i) / n;
          P(u - 0.025, u + 0.025, yw, y0 + H, -RECESS, -RECESS + 0.08, frame);
          if (i < n && (i * 7 + level * 3 + seed) % 6 === 0) {              // window AC units
            const c = u + (u1 - u0) / n / 2;
            P(c - 0.15, c + 0.15, yw + 0.04, yw + 0.26, -RECESS, -RECESS + 0.3, acUnit);
          }
        }
      }
    }
    // Vertical field: stone fins with windows over dark spandrel panels between them.
    function fieldV(P, u0, u1, l0, l1) {
      const n = Math.max(1, Math.round((u1 - u0) / 1.0));
      for (let level = l0; level <= l1; level++) {
        const y0 = level * H;
        P(u0, u1, y0, y0 + 0.5, -RECESS, -RECESS + 0.04, spandrel);
        P(u0, u1, y0 + 0.5, y0 + H, -RECESS, -RECESS + 0.02, winGlass);
        P(u0, u1, y0 + 0.47, y0 + 0.53, -RECESS, -RECESS + 0.06, frame);
        for (let i = 0; i < n; i++) {
          const c = u0 + ((u1 - u0) * (i + 0.5)) / n;
          P(c - 0.02, c + 0.02, y0 + 0.5, y0 + H, -RECESS, -RECESS + 0.06, frame);
        }
      }
      for (let i = 0; i <= n; i++) {
        const u = u0 + ((u1 - u0) * i) / n;
        P(u - 0.1, u + 0.1, l0 * H, (l1 + 1) * H, -RECESS, -0.03, stone);   // fins
      }
    }
    // Thin projecting stone frame around a field.
    function border(P, u0, u1, y0, y1) {
      P(u0 - 0.14, u0, y0, y1, -RECESS, 0.06, stone);
      P(u1, u1 + 0.14, y0, y1, -RECESS, 0.06, stone);
      P(u0 - 0.14, u1 + 0.14, y1, y1 + 0.14, -RECESS, 0.06, stone);
      P(u0 - 0.14, u1 + 0.14, y0 - 0.14, y0, -RECESS, 0.06, stone);
    }
    // Dark glazed ground floor with stone piers.
    function darkBase(P, u0, u1) {
      P(u0, u1, 0, H - 0.18, -RECESS, -RECESS + 0.03, darkGlass);
      const n = Math.round((u1 - u0) / 1.8);
      for (let i = 0; i <= n; i++) {
        const u = u0 + ((u1 - u0) * i) / n;
        P(u - 0.14, u + 0.14, 0, H, -RECESS, 0, stone);
        if (i < n) for (let k = 1; k < 3; k++) {
          const m = u + ((u1 - u0) / n) * (k / 3);
          P(m - 0.03, m + 0.03, 0, H - 0.18, -RECESS, -RECESS + 0.08, frame);
        }
      }
      P(u0, u1, H - 0.18, H, -RECESS, 0, stone);
    }

    // ---------- University Street face of the slab ----------
    const S = face('x', B.z1, 1);
    stonePier(S, B.x0, -10.8, 0, bTop);
    stonePier(S, 10.8, B.x1, 0, bTop);
    // Plain stone centre bay, open where its framed window field sits.
    stonePier(S, -3.6, 3.6, H, 3 * H);
    stonePier(S, -3.6, 3.6, (B.levels - 1) * H, bTop);
    stonePier(S, -3.6, -2.4, 3 * H, (B.levels - 1) * H);
    stonePier(S, 2.4, 3.6, 3 * H, (B.levels - 1) * H);
    darkBase(S, -10.8, 10.8);
    fieldH(S, -10.8, -3.6, 1, B.levels - 1, 1);
    fieldH(S, 3.6, 10.8, 1, B.levels - 1, 2);
    fieldH(S, -2.4, 2.4, 3, B.levels - 2, 3);                         // framed field in the centre bay
    border(S, -2.4, 2.4, 3 * H, (B.levels - 1) * H);
    // Three slender carved reliefs below the centre field.
    [-1.6, 0, 1.6].forEach((cx, k) => {
      const y0 = H + 0.35, y1 = 3 * H - 0.35;
      S(cx - 0.32, cx + 0.32, y0, y1, 0, 0.05, stoneShade);
      for (let i = 0; i < 4; i++) S(cx - 0.22 + i * 0.15 - 0.02, cx - 0.22 + i * 0.15 + 0.02, y0 + 0.2, y1 - 0.9 + (i % 2) * 0.3, 0.05, 0.09, stone);
      const medal = new THREE.Mesh(new THREE.TorusGeometry(0.17, 0.04, 8, 20), stone);
      medal.position.set(cx, y1 - 0.45, B.z1 + 0.09);
      group.add(medal);
      S(cx - 0.05, cx + 0.05, y1 - 0.62, y1 - 0.28 + k * 0.02, 0.05, 0.1, stone);
    });

    // ---------- Campus face of the slab (beside the wing) ----------
    const C = face('x', B.z0, -1);
    stonePier(C, W.x1, 0.2, 0, bTop);
    stonePier(C, 10.8, B.x1, 0, bTop);
    fieldH(C, 0.2, 10.8, 0, B.levels - 1, 4);

    // ---------- Ends of the slab ----------
    const E = face('z', B.x1, 1);
    stonePier(E, B.z0, 0.2, 0, bTop);
    stonePier(E, 1.8, B.z1, 0, bTop);
    stonePier(E, 0.2, 1.8, 0, H);
    fieldH(E, 0.2, 1.8, 1, B.levels - 1, 5);
    const Wst = face('z', B.x0, -1);
    stonePier(Wst, B.z0, B.z1, 0, bTop);

    // Parapet with a thin dark coping.
    span(B.x0, B.x1, bTop, bTop + 0.3, B.z0, B.z1, stone);
    span(B.x0 - 0.04, B.x1 + 0.04, bTop + 0.3, bTop + 0.38, B.z0 - 0.04, B.z1 + 0.04, coping);

    // ---------- Wing toward campus: vertical-fin grid ----------
    const F = face('x', W.z0, -1);
    stonePier(F, W.x0, -10.4, 0, wTop);
    stonePier(F, -2.6, W.x1, 0, wTop);
    darkBase(F, -10.4, -2.6);
    fieldV(F, -10.4, -2.6, 1, W.levels - 1);
    border(F, -10.4, -2.6, H, wTop - 0.1);
    const Ws = face('z', W.x0, -1);
    stonePier(Ws, W.z0, W.z1, 0, wTop);
    // East side of the wing: stone with a column of narrow slot windows, and the entrance.
    const We = face('z', W.x1, 1);
    stonePier(We, W.z0, W.z1, H, wTop);
    for (let level = 1; level < W.levels; level++) {
      for (const z of [-5.6, -5.0]) We(z - 0.17, z + 0.17, level * H + 0.3, level * H + 1.3, 0, 0.02, darkGlass);
    }
    We(W.z0, W.z1, 0, H, -0.3, -0.25, glass);                         // glass entrance
    for (let i = 0; i <= 6; i++) { const z = W.z0 + 0.4 + i * 0.7; We(z - 0.04, z + 0.04, 0, H, -0.3, -0.2, coping); }
    We(-6.8, -2.0, H - 0.06, H + 0.12, -0.2, 1.3, coping);            // dark canopy
    span(W.x0, W.x1, wTop, wTop + 0.3, W.z0, W.z1, stone);
    span(W.x0 - 0.04, W.x1 + 0.04, wTop + 0.3, wTop + 0.38, W.z0 - 0.04, W.z1 + 0.04, coping);
    // Dark louvred penthouse on the wing roof.
    span(-9, -3.5, wTop + 0.38, wTop + 1.9, -6.2, -2.6, louvre);
    for (let x = -8.9; x < -3.5; x += 0.22) span(x - 0.03, x + 0.03, wTop + 0.4, wTop + 1.85, -6.25, -6.2, acUnit);
    for (let z = -6.1; z < -2.6; z += 0.22) span(-9.05, -9, wTop + 0.4, wTop + 1.85, z - 0.03, z + 0.03, acUnit);

    // Small rooftop plant on the slab.
    span(3, 7, bTop + 0.38, bTop + 1.2, -1, 2.5, stoneShade);
    span(8, 9, bTop + 0.38, bTop + 1.4, 0, 1, louvre);
  },
};