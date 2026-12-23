#!/usr/bin/env python3
"""Izvozi listu svih parametara koje GUI registruje (MF.Params) u JSON.

    pip install playwright && playwright install chromium
    python3 tools/export_gui_params.py source/app/params.gui.json

Pokreni nakon svake promjene GUI kontrola, pa zatim tools/gen_params.py.
"""
import asyncio, json, sys, pathlib
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parent.parent
JS = """MF.Params.list().map(d => ({id: d.id, min: d.min, max: d.max, def: d.def, step: d.step || 0,
  unit: d.unit || '', skew: d.skew || 'lin', bool: !!d.bool, choices: d.choices || null,
  label: (typeof d.label === 'string' ? d.label : d.id)}))"""

async def main(out):
    async with async_playwright() as p:
        import os
        exe = os.environ.get('MF_CHROME')
        browser = await p.chromium.launch(args=['--no-sandbox'], **({'executable_path': exe} if exe else {}))
        page = await browser.new_page()
        errors = []
        page.on('pageerror', lambda e: errors.append(str(e)))
        await page.goto((ROOT / 'gui' / 'index.html').as_uri())
        await page.wait_for_timeout(500)
        data = await page.evaluate(JS)
        await browser.close()
    if errors:
        sys.exit('GUI greške: ' + '; '.join(errors))
    pathlib.Path(out).write_text(json.dumps(data, indent=1, ensure_ascii=False) + '\n', encoding='utf-8')
    print(f'{len(data)} parametara → {out}')

if __name__ == '__main__':
    asyncio.run(main(sys.argv[1] if len(sys.argv) > 1 else str(ROOT / 'source/app/params.gui.json')))
