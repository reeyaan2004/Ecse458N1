import { useEffect, useRef } from 'react';
import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';

// A stylized, five-level grey/glass building based on the original dashboard image.
// All dimensions are illustrative, not architectural measurements of Trottier.
const LEVEL_HEIGHT = 2.3;
const LEVELS = 5;

export default function Building3D({ onSensor }) {
  const mountRef = useRef(null);

  useEffect(() => {
    const mount = mountRef.current;
    if (!mount) return;

    const scene = new THREE.Scene();
    const camera = new THREE.PerspectiveCamera(40, 1, 0.1, 100);
    camera.position.set(18, 12.5, 21);

    const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.outputColorSpace = THREE.SRGBColorSpace;
    mount.appendChild(renderer.domElement);

    const controls = new OrbitControls(camera, renderer.domElement);
    controls.target.set(0, 5.6, 0);
    controls.enableDamping = true;
    controls.dampingFactor = 0.08;
    controls.enablePan = false;
    controls.minDistance = 14;
    controls.maxDistance = 45;
    controls.maxPolarAngle = Math.PI * 0.85;
    controls.update();

    scene.add(new THREE.HemisphereLight(0xffffff, 0x9aa7a8, 2.2));
    const sunlight = new THREE.DirectionalLight(0xffffff, 3);
    sunlight.position.set(-8, 17, 12);
    scene.add(sunlight);
    const fill = new THREE.DirectionalLight(0xe4eff1, 1.3);
    fill.position.set(12, 9, -10);
    scene.add(fill);

    const building = new THREE.Group();
    scene.add(building);

    const frameMat = new THREE.MeshStandardMaterial({ color: 0x64727a, metalness: 0.55, roughness: 0.38 });
    const lightFrameMat = new THREE.MeshStandardMaterial({ color: 0x9ca7ad, metalness: 0.42, roughness: 0.46 });
    const slabMat = new THREE.MeshStandardMaterial({ color: 0xb6bdc0, metalness: 0.12, roughness: 0.8 });
    const roofMat = new THREE.MeshStandardMaterial({ color: 0x818e94, metalness: 0.3, roughness: 0.55 });
    const interiorMat = new THREE.MeshStandardMaterial({ color: 0xe1e5e3, roughness: 0.9, side: THREE.DoubleSide });
    const glassMat = new THREE.MeshPhysicalMaterial({
      color: 0xaac2cd, metalness: 0.12, roughness: 0.17,
      transparent: true, opacity: 0.3, depthWrite: false, side: THREE.DoubleSide,
    });
    const greenMat = new THREE.MeshBasicMaterial({ color: 0x0be75c });
    const haloMat = new THREE.MeshBasicMaterial({
      color: 0x19f76f, transparent: true, opacity: 0.15,
      blending: THREE.AdditiveBlending, depthWrite: false,
    });

    function box(w, h, d, x, y, z, material, parent = building) {
      const mesh = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), material);
      mesh.position.set(x, y, z);
      parent.add(mesh);
      return mesh;
    }

    // Building massing: a broad glass-fronted block, a narrower right wing,
    // and a glazed connector/stairwell between the two.
    const main = { x: -1.65, width: 9.7, depth: 7.2 };
    const wing = { x: 4.42, width: 3.35, depth: 7.1 };
    const totalHeight = LEVELS * LEVEL_HEIGHT;

    function addSection(section, windowCount) {
      const left = section.x - section.width / 2;
      const right = section.x + section.width / 2;
      const front = section.depth / 2;
      const back = -section.depth / 2;

      for (let floor = 0; floor <= LEVELS; floor++) {
        const y = floor * LEVEL_HEIGHT;
        box(section.width + 0.18, 0.16, section.depth + 0.18, section.x, y, 0, slabMat);
      }

      // Transparent façades let you see the floor slabs and interior structure.
      box(section.width, totalHeight - 0.1, 0.045, section.x, totalHeight / 2, front, glassMat);
      box(section.width, totalHeight - 0.1, 0.045, section.x, totalHeight / 2, back, glassMat);
      box(0.045, totalHeight - 0.1, section.depth, left, totalHeight / 2, 0, glassMat);
      box(0.045, totalHeight - 0.1, section.depth, right, totalHeight / 2, 0, glassMat);

      // Vertical glazing mullions on the front and back.
      for (let i = 0; i <= windowCount; i++) {
        const x = left + (section.width * i) / windowCount;
        for (const z of [front + 0.04, back - 0.04]) {
          box(0.075, totalHeight, 0.09, x, totalHeight / 2, z, frameMat);
        }
      }
      // Side façade mullions.
      const sideCount = Math.max(3, Math.round(section.depth / 1.4));
      for (let i = 0; i <= sideCount; i++) {
        const z = back + (section.depth * i) / sideCount;
        for (const x of [left - 0.04, right + 0.04]) {
          box(0.09, totalHeight, 0.075, x, totalHeight / 2, z, lightFrameMat);
        }
      }
      // Horizontal beams make the five storeys readable from every side.
      for (let floor = 0; floor <= LEVELS; floor++) {
        const y = floor * LEVEL_HEIGHT;
        for (const z of [front + 0.08, back - 0.08]) {
          box(section.width + 0.22, 0.2, 0.2, section.x, y, z, frameMat);
        }
        for (const x of [left - 0.08, right + 0.08]) {
          box(0.2, 0.2, section.depth + 0.22, x, y, 0, frameMat);
        }
      }
      // A few internal support columns visible through the glass.
      for (const x of [left + 1.9, right - 1.8]) {
        box(0.15, totalHeight, 0.15, x, totalHeight / 2, -0.9, lightFrameMat);
      }
    }

    addSection(main, 9);
    addSection(wing, 4);

    // Connector / stair tower on the right edge of the main façade.
    box(0.24, totalHeight, 0.2, 3.0, totalHeight / 2, 3.75, frameMat);
    box(0.24, totalHeight, 0.2, 3.9, totalHeight / 2, 3.75, frameMat);
    for (let floor = 0; floor < LEVELS; floor++) {
      const y = floor * LEVEL_HEIGHT + 0.4;
      // Three broad stair flights, drawn as simplified diagonals.
      const stairs = box(1.65, 0.1, 0.45, 3.44, y + 0.75, 2.5, lightFrameMat);
      stairs.rotation.z = -0.52;
      box(0.95, 0.1, 0.75, 3.42, y + 1.35, 2.5, slabMat);
    }

    // Entry doors on the ground floor.
    box(2.15, 2.02, 0.08, 3.5, 1.09, 3.91, glassMat);
    box(0.085, 2.02, 0.12, 3.5, 1.09, 3.98, frameMat);
    box(2.2, 0.11, 0.15, 3.5, 2.15, 3.98, frameMat);

    // Grey parapets, mechanical equipment and rooftop ventilation.
    box(main.width + 0.25, 0.28, 0.23, main.x, totalHeight + 0.1, main.depth / 2, roofMat);
    box(main.width + 0.25, 0.28, 0.23, main.x, totalHeight + 0.1, -main.depth / 2, roofMat);
    box(4.1, 0.8, 2.1, -3.5, totalHeight + 0.48, -1.9, roofMat);
    box(2.4, 1.1, 1.5, 0.2, totalHeight + 0.6, -2.0, frameMat);
    for (let i = 0; i < 5; i++) {
      box(0.08, 0.56, 0.025, -4.6 + i * 0.5, totalHeight + 0.57, -0.81, lightFrameMat);
    }

    // Markers are part of the 3D model, rather than HTML overlaid on an image.
    // Four markers correspond to the first four demo sensors, as before.
    const markers = [];
    const hitTargets = [];
    for (let i = 0; i < 4; i++) {
      const group = new THREE.Group();
      group.position.set(-1.7, (4 - i) * LEVEL_HEIGHT + 1.03, main.depth / 2 + 0.42);
      building.add(group);
      const glow = new THREE.Mesh(new THREE.SphereGeometry(0.32, 16, 12), haloMat);
      group.add(glow);
      const dot = new THREE.Mesh(new THREE.SphereGeometry(0.15, 20, 16), greenMat);
      group.add(dot);
      const ring = new THREE.Mesh(
        new THREE.TorusGeometry(0.215, 0.027, 8, 30),
        new THREE.MeshBasicMaterial({ color: 0xe6ffeb, side: THREE.DoubleSide })
      );
      group.add(ring);
      // Invisible generous click target helps on touchscreens.
      const target = new THREE.Mesh(
        new THREE.SphereGeometry(0.43, 12, 10),
        new THREE.MeshBasicMaterial({ visible: false })
      );
      target.userData.sensorIndex = i;
      group.add(target);
      hitTargets.push(target);
      markers.push({ group, glow, ring });
    }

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
      if (hit) onSensor(hit.object.userData.sensorIndex);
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
      resizeObserver.disconnect();
      renderer.domElement.removeEventListener('pointerdown', down);
      renderer.domElement.removeEventListener('pointerup', up);
      renderer.domElement.removeEventListener('pointermove', move);
      controls.dispose();
      const geometries = new Set();
      const materials = new Set();
      scene.traverse(object => {
        if (object.isMesh) {
          geometries.add(object.geometry);
          (Array.isArray(object.material) ? object.material : [object.material]).forEach(m => materials.add(m));
        }
      });
      geometries.forEach(g => g.dispose());
      materials.forEach(m => m.dispose());
      renderer.dispose();
      renderer.domElement.remove();
    };
  }, [onSensor]);

  return <div ref={mountRef} className="building-3d" aria-label="Interactive 3D grey building. Drag to rotate, scroll to zoom, click green dots for sensors." />;
}
