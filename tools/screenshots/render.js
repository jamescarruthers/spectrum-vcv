// Renders the README images from res/Spectrum.svg and res/Encoder*.svg, VCV
// Rack's jack and screw graphics and the LED frames printed by scenes.cpp. See README.md here.
//
// Usage: node render.js <scenes.json> <Rack component library dir> <output dir>
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const [scenesPath, componentDir, outDir] = process.argv.slice(2);
if (!outDir) {
	console.error('usage: node render.js <scenes.json> <ComponentLibrary dir> <output dir>');
	process.exit(1);
}

const ROOT = path.resolve(__dirname, '..', '..');
const scenes = JSON.parse(fs.readFileSync(scenesPath, 'utf8'));
const dataUri = (file) => 'data:image/svg+xml;base64,' + fs.readFileSync(file).toString('base64');
const comp = (name) => dataUri(path.join(componentDir, name));

// Geometry in mm, matching SpectrumWidget in src/Spectrum.cpp.
const W = 60.96, H = 128.5;
const GRID = { x: 8.88, y: 13.6, cell: 5.4 };
const KNOBS = [12.0, 30.48, 48.96].map((x) => [x, 73.0]);
const JACKS = [9.0, 23.32, 37.64, 51.96].flatMap((x) => [[x, 93.6], [x, 111.0]]);
const PX = 25.4 / 75;  // Rack SVG pixels to mm
const KNOB = 9.6, JACK = 23.7 * PX, SCREW = 15 * PX;
const SCREWS = [[SCREW, 0], [W - 2 * SCREW, 0], [SCREW, H - SCREW], [W - 2 * SCREW, H - SCREW]];
const K = 6;  // CSS pixels per mm

// LEDs are linear light and the screen is gamma encoded, as in MatrixDisplay.
function gamma(hex) {
	const v = [1, 3, 5].map((i) => parseInt(hex.substr(i, 2), 16));
	return v.map((c) => Math.round(255 * Math.pow(c / 255, 1 / 2.2)));
}

function ledHtml(frame) {
	let html = '';
	for (let i = 0; i < 64; i++) {
		const col = Math.floor(i / 8), row = i % 8;
		const inset = GRID.cell * 0.1, size = GRID.cell - 2 * inset;
		const x = (GRID.x + col * GRID.cell + inset) * K, y = (GRID.y + row * GRID.cell + inset) * K;
		const [r, g, b] = gamma(frame[i]);
		const lit = r || g || b;
		const bg = lit ? `rgb(${r},${g},${b})` : '#1c1c20';
		const glow = lit ? `box-shadow:0 0 ${GRID.cell * 0.5 * K}px rgba(${r},${g},${b},0.6);` : '';
		html += `<div style="position:absolute;left:${x}px;top:${y}px;width:${size * K}px;height:${size * K}px;border-radius:${size * 0.12 * K}px;background:${bg};${glow}"></div>`;
	}
	return html;
}

function place(src, cx, cy, size, extra = '') {
	return `<img src="${src}" style="position:absolute;left:${(cx - size / 2) * K}px;top:${(cy - size / 2) * K}px;width:${size * K}px;height:${size * K}px;${extra}">`;
}

function page(frame) {
	let html = `<img src="${dataUri(path.join(ROOT, 'res', 'Spectrum.svg'))}" style="position:absolute;left:0;top:0;width:${W * K}px;height:${H * K}px">`;
	html += ledHtml(frame);
	KNOBS.forEach(([x, y], i) => {
		html += place(dataUri(path.join(ROOT, 'res', 'Encoder_bg.svg')), x, y, KNOB);
		html += place(dataUri(path.join(ROOT, 'res', 'Encoder.svg')), x, y, KNOB, `transform:rotate(${[-40, 15, 70][i]}deg)`);
	});
	JACKS.forEach(([x, y]) => { html += place(comp('PJ301M.svg'), x, y, JACK); });
	SCREWS.forEach(([x, y]) => { html += place(comp('ScrewBlack.svg'), x + SCREW / 2, y + SCREW / 2, SCREW); });
	return `<!doctype html><html><body style="margin:0;background:transparent">
		<div id="panel" style="position:relative;width:${W * K}px;height:${H * K}px;overflow:hidden">${html}</div>
		</body></html>`;
}

(async () => {
	fs.mkdirSync(outDir, { recursive: true });
	const browser = await chromium.launch();
	const pg = await browser.newPage({ viewport: { width: Math.ceil(W * K), height: Math.ceil(H * K) }, deviceScaleFactor: 2 });
	// the matrix and the menu icons around it
	const crop = { x: 1.2 * K, y: 10.6 * K, width: (W - 2.4) * K, height: 52.6 * K };
	for (const [name, frame] of Object.entries(scenes)) {
		await pg.setContent(page(frame));
		const file = path.join(outDir, `${name}.png`);
		if (name === 'hero')
			await pg.locator('#panel').screenshot({ path: file, omitBackground: true });
		else
			await pg.screenshot({ path: file, clip: crop });
		console.log('wrote', file);
	}
	await browser.close();
})();
