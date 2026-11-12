// Ernest Rutherford Physics Building, 3600 University Street (Dobush, Stewart & Assoc., 1977).
// Brutalist: prefabricated concrete panels on a steel frame, rounded concrete corners,
// deep horizontal spandrel bands and a regular rhythm of tinted grey windows between concrete fins.
// Axes: +z = University Street, −z = campus, +x = north.

const r = (id, name, side, x0, x1, kind = 'room') => ({ id, name, side, x0, x1, kind });
const STAIRS = r(null, 'Stairs', 'campus', -9, -6.5, 'core');

const PLANS = {
  0: { title: 'Level 0 · Basement labs', windows: false, rooms: [
    STAIRS,
    r('025', 'Physics lab', 'street', -9, -2),
    r(null, 'Research labs', 'street', -2, 4),
    r(null, 'Low-vibration labs', 'street', 4, 9),
    r(null, 'Research labs', 'campus', -6.5, 5.5),
    r(null, 'Tunnel to Trottier →', 'campus', 5.5, 9, 'open'),
  ] },
  1: { title: 'Level 1 · Lecture rooms & offices', rooms: [
    STAIRS,
    r('103', 'Bell Room', 'street', -9, -4),
    r('112', 'Lecture room', 'street', -4, 1),
    r('114', 'Lecture room', 'street', 1, 6),
    r(null, 'Entrance', 'street', 6, 9, 'open'),
    r(null, 'Offices', 'campus', -6.5, 1.5),
    r(null, 'Lecture hall', 'campus', 1.5, 9),
  ] },
  3: { title: 'Level 3 · Labs & offices', rooms: [
    STAIRS,
    r(null, 'Offices', 'street', -9, -3),
    r(null, 'Research labs', 'street', -3, 9),
    r(null, 'Teaching labs', 'campus', -6.5, 4),
    r(null, 'Seminar room', 'campus', 4, 9),
  ] },
  5: { title: 'Level 5 · Offices', rooms: [
    STAIRS,
    r(null, 'Faculty offices', 'street', -9, 2),
    r(null, 'Meeting room', 'street', 2, 5),
    r(null, 'Faculty offices', 'street', 5, 9),
    r(null, 'Research labs', 'campus', -6.5, 9),
  ] },
};

// data = index in data.js sensors; x / z = spot on the 2D plan.
const SPOTS = [
  { data: 11, level: 5, x: -1.5, z: 1.5 },
  { data: 12, level: 3, x: 1.5, z: 1.5 },
  { data: 13, level: 1, x: -1.5, z: 1.5 },
  { data: 14, level: 0, x: 0.5, z: 1.5 },
];

export default {
  id: 'rutherford',
  name: 'Rutherford',
  fullName: 'Ernest Rutherford Physics Building',
  address: '3600 University St',
  camera: { pos: [-20, 11, 27], target: [0, 4.6, 0] },
  footprint: { x0: -9, x1: 9, z0: -5.5, z1: 5.5 },
  planLabels: { top: 'Campus', bottom: 'University Street' },
  glass: [[-8, 8, 'street'], [-8, 8, 'campus']],
  plans: PLANS,
  sensors: SPOTS.map(s => ({ ...s, marker: [0.4, s.level * 1.6 + 0.95, 5.5 + 0.42] })),

  build({ THREE, span, box, std, H, group }) {
    const concrete = std(0xb8b1a5, 0.95);
    const concreteDark = std(0xa29b8f, 0.95);
    const tinted = std(0x56636b, 0.2, 0.55);       // tinted grey window panels
    const roof = std(0xa9aeb0, 0.9);
    const plinth = std(0xe3e2da, 0.95);
    const darkMat = std(0x3b4246, 0.6, 0.4);

    const S = -9, N = 9, front = 5.5, back = -5.5, R = 0.9;
    const levels = 6, top = levels * H;

    box(N - S + 10, 0.18, 22, 0, -0.1, -1, plinth);

    // Rounded concrete corners.
    for (const [x, z] of [[S + R, front - R], [N - R, front - R], [S + R, back + R], [N - R, back + R]]) {
      const c = new THREE.Mesh(new THREE.CylinderGeometry(R, R, top + 0.6, 28), concrete);
      c.position.set(x, (top + 0.6) / 2, z);
      group.add(c);
      for (let level = 1; level <= levels; level++) {
        const g = new THREE.Mesh(new THREE.CylinderGeometry(R + 0.01, R + 0.01, 0.03, 28), concreteDark);
        g.position.set(x, level * H, z);
        group.add(g);
      }
    }

    // One façade: along x (front/back) or along z (ends). out = outward normal sign.
    function facade(axis, at, out, a0, a1, basementSolid) {
      const P = (u0, u1, y0, y1, d0, d1, m) => (axis === 'x'
        ? span(u0, u1, y0, y1, Math.min(at + out * d0, at + out * d1), Math.max(at + out * d0, at + out * d1), m)
        : span(Math.min(at + out * d0, at + out * d1), Math.max(at + out * d0, at + out * d1), y0, y1, u0, u1, m));
      // Level 0: solid basement wall (no windows).
      if (basementSolid) P(a0, a1, 0, H, -0.4, 0, concrete);
      for (let level = basementSolid ? 1 : 0; level < levels; level++) {
        const y0 = level * H;
        P(a0, a1, y0, y0 + 0.62, -0.4, 0, concrete);                 // deep spandrel band
        P(a0, a1, y0 + 0.62, y0 + H, -0.55, -0.48, tinted);          // recessed window strip
        const n = Math.round((a1 - a0) / 1.0);
        for (let i = 0; i <= n; i++) {                                // concrete fins
          const u = a0 + ((a1 - a0) * i) / n;
          P(u - 0.07, u + 0.07, y0 + 0.62, y0 + H, -0.5, 0, concrete);
        }
        P(a0, a1, y0 + 0.3, y0 + 0.32, 0, 0.01, concreteDark);       // panel joint
      }
      P(a0, a1, top, top + 0.6, -0.4, 0, concrete);                  // parapet band
    }
    facade('x', front, 1, S + R, N - R, true);
    facade('x', back, -1, S + R, N - R, true);
    facade('z', S, -1, back + R, front - R, true);
    facade('z', N, 1, back + R, front - R, true);
    span(S + 0.5, N - 0.5, 0, top, back + 0.6, front - 0.6, concreteDark);   // solid core behind the window panels

    // Street entrance at the north end of Level 1: concrete canopy and dark doors.
    span(5.2, 8, H + 0.05, 2 * H - 0.05, front - 0.5, front - 0.42, darkMat);
    span(5.0, 8.2, 2 * H - 0.05, 2 * H + 0.15, front - 0.2, front + 1.4, concrete);
    for (let i = 0; i < 3; i++) span(5.2, 8, 0, H - i * 0.3, front + i * 0.4, front + (i + 1) * 0.4, concreteDark);

    // Roof and ribbed concrete mechanical penthouse.
    span(S + 0.4, N - 0.4, top, top + 0.1, back + 0.4, front - 0.4, roof);
    span(-4, 4, top + 0.1, top + 1.7, -2.5, 2, concrete);
    for (let i = 0; i <= 16; i++) span(-4 + i * 0.5 - 0.06, -4 + i * 0.5 + 0.06, top + 0.1, top + 1.7, 2, 2.1, concreteDark);
  },
};