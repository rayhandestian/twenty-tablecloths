"""Draw the still pictures with the page's own drawing code: docs/hero.png for the top of the
README, docs/corner.png for the proof there, and docs/card.png, which chats and social sites
show with a link to the page."""
import asyncio, io, os
from PIL import Image
from playwright.async_api import async_playwright
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIND = "const item = n => Cloths.items.find(c => c.shape === 'square' && c.container === 'square' && c.n === n);"
DRAW = "const draw = (canvas, c) => Cloths.draw(canvas, c.shape, c.container, c.s, c.x, Cloths.dyes(c.shape, c.x), { over: 0.175 * c.s });"
HERO = FIND + DRAW + """
document.body.innerHTML = '<div id=h style="width:1200px;height:470px;background:#f6c63b;display:grid;grid-template-columns:repeat(3,1fr);gap:18px;padding:22px 34px 0"></div>';
for (const n of [12, 20, 30]) {
  const c = item(n), d = document.createElement('div');
  d.innerHTML = `<canvas style="width:360px;height:360px"></canvas><p style="font:23px/1.2 var(--sign);text-align:center;margin:10px 0 0">${n} cloths, table ${(Math.floor(c.s * 1e4) / 1e4).toFixed(4)} wide</p>`;
  h.append(d); draw(d.firstChild, c);
}
"""
CARD = FIND + DRAW + """
document.body.innerHTML = `<div style="width:1280px;height:640px;background:#f6c63b;position:relative;overflow:hidden">
  <div style="position:absolute;left:64px;top:0;height:640px;display:flex;flex-direction:column;justify-content:center;color:var(--ink)">
    <p style="font:70px/1.1 var(--sign);margin:0;max-width:none">Twenty<br>tablecloths can<br>cover a table<br>bigger than 4 × 4</p>
    <p style="font:32px/1.3 var(--sign);margin:30px 0 0;max-width:none">The best published answer was 21</p>
  </div>
  <canvas id=c style="position:absolute;right:20px;top:8px;width:600px;height:600px"></canvas></div>`;
draw(c, item(20));
"""
CORNER = """
document.body.innerHTML = '<div style="width:480px;height:480px;background:#2256a8"><canvas id=c style="width:480px;height:480px"></canvas></div>';
Cloths.corner(c);
"""
async def main():
    async with async_playwright() as p:
        exe = os.environ.get("CHROME", "/usr/bin/google-chrome")
        b = await p.chromium.launch(executable_path=exe if os.path.exists(exe) else None, args=["--no-sandbox"])
        for name, code, w, h, out in (("hero", HERO, 1200, 470, 1600), ("card", CARD, 1280, 640, 1280), ("corner", CORNER, 480, 480, 720)):
            pg = await b.new_page(viewport={"width": w, "height": h}, device_scale_factor=2)
            await pg.goto(f"file://{ROOT}/docs/index.html"); await pg.wait_for_timeout(1500)
            await pg.evaluate("document.fonts.ready.then(() => document.fonts.size)")
            await pg.evaluate("{" + code + "}"); await pg.wait_for_timeout(300)
            shot = await pg.screenshot(clip={"x": 0, "y": 0, "width": w, "height": h})
            im = Image.open(io.BytesIO(shot)).convert("RGB").resize((out, round(h * out / w)), Image.LANCZOS)
            path = f"{ROOT}/docs/{name}.png"; im.quantize(256, dither=Image.Dither.NONE).save(path); print(path, im.size, os.path.getsize(path) // 1024, "KB")
        await b.close()
asyncio.run(main())
