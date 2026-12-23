"""Record docs/settle.gif: a pile of 20 cloths settles, gets stuck, then moves to the answer."""
import asyncio, base64, os, subprocess, tempfile
from playwright.async_api import async_playwright
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JS = """
(seed) => {
  const c = Cloths.items.find(c => c.shape === 'square' && c.container === 'square' && c.n === 20), n = 20;
  let s = seed; const rnd = () => (s = (s * 16807) % 2147483647) / 2147483647;
  const x = new Float64Array(3 * n); for (let i = 0; i < n; i++) { x[3*i] = (rnd() - .5) * 3.7; x[3*i+1] = (rnd() - .5) * 3.7; x[3*i+2] = 6.3 * rnd(); }
  const cv = document.createElement('canvas'); cv.style.cssText = 'width:480px;height:480px;position:fixed;left:0;top:0'; document.body.append(cv);
  const out = document.createElement('canvas'); out.width = 480; out.height = 530; const g = out.getContext('2d');
  window.shot = (y, text) => { Cloths.draw(cv, 'square', 'square', c.s, y, Cloths.dyes('square', y), { over: .72 }); g.fillStyle = '#f6c63b'; g.fillRect(0, 0, 480, 530); g.drawImage(cv, 0, 0, 480, 480); g.fillStyle = '#1b2344'; g.font = '22px "Hammersmith One"'; g.textAlign = 'center'; g.fillText(text, 240, 510); return out.toDataURL('image/png'); };
  const frames = [], area = Cover.containerArea('square', c.s), bare = e => (100 * e / area).toFixed(1) + '% of the table is bare';
  const r = new Cover.Relax('square', 'square', c.s, x);
  for (let k = 0; k < 6; k++) frames.push(shot(x, bare(r.E)));
  for (let k = 0; k < 34; k++) { const m = k < 18 ? 3 : 9; for (let q = 0; q < m; q++) r.step(); frames.push(shot(x, bare(r.E))); }
  const stuck = Float64Array.from(x); for (let k = 0; k < 9; k++) frames.push(frames[frames.length - 1]);
  // nearest assignment to the answer
  const to = [...Array(n).keys()], d = (i, j) => (x[3*i] - c.x[3*j]) ** 2 + (x[3*i+1] - c.x[3*j+1]) ** 2;
  for (let p = 0, go = true; go && p < 60; p++) { go = false; for (let i = 0; i < n; i++) for (let j = 0; j < i; j++) if (d(i, to[j]) + d(j, to[i]) < d(i, to[i]) + d(j, to[j]) - 1e-12) { [to[i], to[j]] = [to[j], to[i]]; go = true; } }
  const P = Math.PI / 2, T = 20;
  for (let k = 1; k <= T; k++) { const t = k / T, f = t < .5 ? 4 * t ** 3 : 1 - (-2 * t + 2) ** 3 / 2, y = Float64Array.from(stuck); for (let i = 0; i < n; i++) for (let q = 0; q < 3; q++) { let e = c.x[3 * to[i] + q] - stuck[3 * i + q]; if (q === 2) e -= P * Math.round(e / P); y[3 * i + q] = stuck[3 * i + q] + f * e; } frames.push(shot(y, k < T ? bare(Cover.area('square', 'square', c.s * (1 - 2e-9), y)) : `Covered: 20 cloths, table ${(Math.floor(c.s * 1e4) / 1e4).toFixed(4)} wide`)); }
  for (let k = 0; k < 26; k++) frames.push(frames[frames.length - 1]);
  return [frames, r.E / area];
}
"""
async def main():
    async with async_playwright() as p:
        exe = os.environ.get("CHROME", "/usr/bin/google-chrome")
        b = await p.chromium.launch(executable_path=exe if os.path.exists(exe) else None, args=["--no-sandbox"])
        pg = await b.new_page(viewport={"width": 1000, "height": 700}, device_scale_factor=1)
        await pg.goto(f"file://{ROOT}/docs/index.html"); await pg.wait_for_timeout(1200)
        frames, left = await pg.evaluate(JS, int(os.environ.get("SEED", "11"))); await b.close()
    with tempfile.TemporaryDirectory() as d:
        for i, f in enumerate(frames): open(f"{d}/{i:03d}.png", "wb").write(base64.b64decode(f.split(",")[1]))
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", "13", "-i", f"{d}/%03d.png", "-vf", "split[a][b];[a]palettegen=max_colors=96:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle", f"{ROOT}/docs/settle.gif"], check=True)
        if os.environ.get("KEEP"): subprocess.run(f"cp {d}/000.png {d}/020.png {d}/045.png {d}/060.png {d}/090.png /tmp/", shell=True)
    print(len(frames), "frames, stuck at", round(100 * left, 2), "% bare,", os.path.getsize(f"{ROOT}/docs/settle.gif") // 1024, "KB")
asyncio.run(main())
