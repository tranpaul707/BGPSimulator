import { $, svg, calm } from "./dom.js";

// ---- drawing helpers: same circles and colours as the simulator ----
const text = (x, y, s, cls = "") => svg("text", { x, y, class: cls }, s);
const node = (x, y, label, tone = "", under = "") => [
  svg("circle", { cx: x, cy: y, r: 24, class: tone }),
  text(x, y, label, "num"),
  ...(under ? [text(x, y + 42, under)] : []),
];
const line = (x1, y1, x2, y2, cls = "") => svg("line", { x1, y1, x2, y2, class: cls });
// Arrow between two circles, stopping short of both.
function arrow(x1, y1, x2, y2, tone = "", gap = 29) {
  const d = Math.hypot(x2 - x1, y2 - y1), ux = (x2 - x1) / d, uy = (y2 - y1) / d;
  const tx = x2 - ux * gap, ty = y2 - uy * gap, bx = tx - ux * 13, by = ty - uy * 13;
  return [
    line(x1 + ux * gap, y1 + uy * gap, bx, by, `flow ${tone}`),
    svg("polygon", { points: `${tx},${ty} ${bx - uy * 8},${by + ux * 8} ${bx + uy * 8},${by - ux * 8}`, class: `head ${tone}` }),
  ];
}

const ART = {
  networks: () => [
    line(230, 65, 85, 165), line(230, 65, 230, 225), line(230, 65, 375, 165),
    ...node(230, 65, "11"), ...node(85, 165, "21", "", "Phone company"),
    ...node(230, 225, "32", "", "University"), ...node(375, 165, "36", "", "Video site"),
  ],
  announce: () => [
    ...arrow(70, 110, 230, 110, "s0"), ...arrow(230, 110, 390, 110, "s0"),
    ...node(70, 110, "31", "s0", "Owner"), ...node(230, 110, "21", "s0"), ...node(390, 110, "11", "s0"),
    text(230, 215, "Path from 11 to the owner:"), text(230, 245, "11 → 21 → 31", "num"),
  ],
  money: () => [
    ...arrow(110, 215, 230, 65), ...arrow(350, 215, 230, 65), line(134, 215, 326, 215, "peer"),
    ...node(230, 65, "11"), text(230, 25, "Provider"),
    ...node(110, 215, "21", "", "Customer"), ...node(350, 215, "22", "", "Customer"),
    text(140, 130, "pays"), text(320, 130, "pays"), text(230, 198, "peers"),
  ],
  travel: () => [
    ...arrow(130, 250, 130, 150, "s0"), ...arrow(130, 150, 170, 50, "s0"), ...arrow(170, 50, 310, 50, "s0 peer"),
    ...arrow(310, 50, 350, 150, "s0"), ...arrow(350, 150, 350, 250, "s0"),
    ...node(130, 250, "31", "s0"), ...node(130, 150, "11", "s0"), ...node(170, 50, "1", "s0"),
    ...node(310, 50, "2", "s0"), ...node(350, 150, "13", "s0"), ...node(350, 250, "34", "s0"),
    text(190, 150, "1. Up", "num"), text(240, 26, "2. Across", "num"), text(280, 150, "3. Down", "num"),
    text(38, 50, "Rank 2"), text(38, 150, "Rank 1"), text(38, 250, "Rank 0"),
  ],
  choose: () => [
    ...[["1. From a customer", 50, "s0"], ["2. From a peer", 145, ""], ["3. From a provider", 240, ""]].flatMap(([s, y, tone]) => [
      svg("rect", { x: 10, y: y - 26, width: 210, height: 52, rx: 8, class: tone }), text(115, y, s, tone && "num"),
      ...arrow(196, y, 400, 145, tone),
    ]),
    ...node(400, 145, "12", "s0"),
  ],
  hijack: () => [
    ...arrow(75, 215, 130, 115, "s0"), ...arrow(130, 115, 230, 45, "s0"), line(230, 45, 330, 115),
    ...arrow(385, 215, 330, 115, "s1"), ...arrow(330, 115, 230, 215, "s1"),
    ...node(75, 215, "31", "s0", "Owner"), ...node(130, 115, "21", "s0"), ...node(230, 45, "12", "s0"),
    ...node(330, 115, "23", "s1"), ...node(230, 215, "34", "s1", "Fooled"), ...node(385, 215, "36", "s1", "Hijacker"),
  ],
  validate: () => [
    ...arrow(70, 145, 240, 145, "s1"), ...arrow(390, 60, 240, 145, "s0"), ...arrow(240, 145, 390, 230, "s0"),
    ...node(70, 145, "36", "s1", "Hijacker"), ...node(240, 145, "13", "s0", "Checks"),
    ...node(390, 60, "2", "s0"), ...node(390, 230, "23", "s0", "Protected"),
    svg("circle", { cx: 152, cy: 145, r: 14, class: "block" }), line(146, 139, 158, 151, "cross"), line(158, 139, 146, 151, "cross"),
    text(152, 110, "Dropped"),
  ],
};
for (const el of document.querySelectorAll("[data-art]")) el.append(...ART[el.dataset.art]());

// ---- moving between slides ----
const track = $("track");
const slides = [...track.children];
let current = 0;

function show(i) {
  current = Math.max(0, Math.min(slides.length - 1, i));
  slides.forEach((s, k) => s.classList.toggle("on", k === current));
  $("slide-back").disabled = current === 0;
  $("slide-next").textContent = current === slides.length - 1 ? "Try the simulator" : "Next";
  $("slide-count").textContent = `${current + 1} of ${slides.length}`;
  $("slide-bar").value = current + 1;
}
$("slide-back").addEventListener("click", () => show(current - 1));
$("slide-next").addEventListener("click", () => {
  if (current < slides.length - 1) show(current + 1);
  else $("steps").scrollIntoView({ behavior: calm.matches ? "auto" : "smooth" });
});
track.addEventListener("keydown", (e) => {
  if (e.key === "ArrowRight") show(current + 1);
  else if (e.key === "ArrowLeft") show(current - 1);
  else return;
  e.preventDefault();
});
let from = null;
track.addEventListener("touchstart", (e) => (from = e.touches.length === 1 ? e.touches[0] : null), { passive: true });
track.addEventListener("touchend", (e) => {
  if (!from) return;
  const dx = e.changedTouches[0].clientX - from.clientX, dy = e.changedTouches[0].clientY - from.clientY;
  if (Math.abs(dx) > 45 && Math.abs(dx) > 1.5 * Math.abs(dy)) show(current + (dx < 0 ? 1 : -1));
  from = null;
});
show(0);
