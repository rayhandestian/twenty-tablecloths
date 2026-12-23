"""Draw docs/hero.png, the picture at the top of the README, with the page's own drawing code."""
import asyncio, os, sys
from playwright.async_api import async_playwright
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HTML = """
document.body.innerHTML = '<div id=h style="width:1200px;height:470px;background:#f6c63b;display:grid;grid-template-columns:repeat(3,1fr);gap:18px;padding:22px 34px 0"></div>';
for (const n of [12, 20, 30]) {
  const c = Cloths.items.find(c => c.shape === 'square' && c.container === 'square' && c.n === n), d = document.createElement('div');
  d.innerHTML = `<canvas style="width:360px;height:360px"></canvas><p style="font:23px/1.2 var(--sign);text-align:center;margin:10px 0 0">${n} cloths, table ${(Math.floor(c.s * 1e4) / 1e4).toFixed(4)} wide</p>`;
  h.append(d); Cloths.draw(d.firstChild, c.shape, c.container, c.s, c.x, Cloths.dyes(c.shape, c.x), { over: 0.175 * c.s });
}
"""
async def main():
    async with async_playwright() as p:
        exe = os.environ.get("CHROME", "/usr/bin/google-chrome")
        b = await p.chromium.launch(executable_path=exe if os.path.exists(exe) else None, args=["--no-sandbox"])
        pg = await b.new_page(viewport={"width": 1200, "height": 470}, device_scale_factor=2)
        await pg.goto(f"file://{ROOT}/docs/index.html"); await pg.wait_for_timeout(1200)
        await pg.evaluate(HTML); await pg.wait_for_timeout(300)
        await pg.screenshot(path=f"{ROOT}/docs/hero.png", clip={"x": 0, "y": 0, "width": 1200, "height": 470}); await b.close()
asyncio.run(main())
