#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the HYP-1 site for GitHub Pages (https://rustypawz.github.io/fm1-HYP1/; the workflow runs this):

  index.html                  what HYP-1 is, the video, and the ways in: try, install, manual, download, source
  img/                        screenshots (docs/img)
  emu/                        HYP-1 in the browser (build/emu, from web/emu/build.sh)
  install/index.html          the web installer (base/web/installer.html, with fm1-base's fm1ports.js, fm1pkg.js, fm1ota.js and
                              the package's metadata inlined; Chrome or Edge, Web MIDI)
  manual/index.html, img/     the manual (tools/manual_html.py, from docs/MANUAL.md)
  firmware/amb-VERSION.fwsc   the package the installer writes; also the download

  tools/make_pages.py build/amb-1.0.21.fwsc 1.0.21 OUT_DIR

The package must be a release build (./build.sh --release X.Y): its identity, FM-1_7XXYYZZ, is what
the installer checks the download against and what the FM-1 reports after the install."""
import html
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
BASE = SRC / "base"
sys.path.insert(0, str(BASE / "tools"))
from make_site import MBOOT_VERSION, product_of, read_conf, strip_module  # noqa: E402  (fm1-base's: the package format)

REPO = os.environ.get("REPO_URL", "https://github.com/Sinka48/BAP-1")

LANDING = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BAP-1</title>
<meta name="description" content="BAP-1: a boom bap beat machine firmware for the M-VAVE FM-1. By s1nka. A fork of HYP-1 by RedtailWorks.">
<meta name="theme-color" content="#d9d6cf">
<style>
/* the pad machine's colours, as BAP-1's screen: a warm grey panel, ink, cream, one red */
:root { --bg: #d9d6cf; --panel: #bfbbb2; --ink: #1c1b19; --dim: #55524c; --cream: #f3efe6; --red: #c8321f; }
* { box-sizing: border-box; }
body { margin: 0; background: var(--bg); color: var(--ink); font: 17px/1.55 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
main { max-width: 860px; margin: 0 auto; padding: 28px 20px 60px; }
header.site { display: flex; flex-wrap: wrap; align-items: baseline; gap: .4rem 1.2rem; border-bottom: 3px solid var(--ink); padding-bottom: .6rem; margin-bottom: 1.6rem; }
a.home { font-weight: 800; font-size: 1.5rem; letter-spacing: -.02em; color: var(--ink); text-decoration: none; }
header nav { margin-left: auto; display: flex; flex-wrap: wrap; gap: .3rem 1rem; font-size: .95rem; }
a { color: var(--red); }
h1 { font-size: clamp(2.6rem, 9vw, 4.6rem); line-height: .95; letter-spacing: -.03em; margin: 0 0 .5rem; }
.plate { display: inline-block; background: var(--ink); color: var(--cream); font-weight: 700; letter-spacing: .25em; font-size: .85rem; padding: .3rem .9rem; border-radius: 6px; }
.made { color: var(--red); font-weight: 700; letter-spacing: .12em; font-size: .85rem; margin: .7rem 0 1.4rem; }
.lede { font-size: 1.12rem; max-width: 40em; }
img { max-width: 100%; height: auto; border-radius: 10px; display: block; }
.shots { margin: 1.4rem 0; }
nav.ways { display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 12px; margin: 1.6rem 0; }
nav.ways a { display: block; background: var(--ink); color: var(--cream); text-decoration: none; border-radius: 10px; padding: 14px 16px; }
nav.ways a:first-child { background: var(--red); }
nav.ways strong { display: block; font-size: 1.1rem; }
nav.ways span { font-size: .88rem; opacity: .85; }
.note { border: 2px solid var(--ink); border-left-width: 8px; border-radius: 10px; padding: 10px 16px; margin: 1.6rem 0; }
.note p { margin: .3rem 0; }
h2 { margin: 2rem 0 .5rem; font-size: 1.3rem; }
.small { font-size: .88rem; color: var(--dim); }
footer { border-top: 3px solid var(--ink); margin-top: 2.4rem; padding-top: .8rem; display: flex; flex-wrap: wrap; justify-content: space-between; gap: .4rem 1rem; font-size: .82rem; font-weight: 700; letter-spacing: .05em; color: var(--dim); }
</style>
</head>
<body>
<main>
<header class="site"><a class="home" href="./">BAP-1</a>
  <nav><a href="emu/">Emulator</a><a href="install/">Install</a><a href="manual/">Manual</a><a href="__REPO__">Source</a><a href="https://s1nka.com">s1nka.com</a></nav></header>
<h1>BAP-1</h1>
<div class="plate">BOOM BAP MACHINE</div>
<p class="made">MADE BY S1NKA</p>
<p class="lede"><b>BAP-1</b> turns the M-VAVE FM-1 into an old-school hip-hop beat machine. It plays from the moment
it is switched on: sampled drums, a keys loop chopped like a phrase off a record, a bass line and a horn hook.
Twenty pieces to start from, step sequencers for the drums, the bass and the chops, a song mode, and effects
you can put on one instrument.</p>
<img class="shots" src="img/bap1-screens.png" width="2472" height="996" alt="Ten BAP-1 screens: the boot card, home, keys, bass line, drums, song, the drum, bass and chop sequencers, and the FX menu">
<nav class="ways" aria-label="Get BAP-1">
  <a href="install/"><strong>Install v__VERSION__</strong><span>From Chrome or Edge, with the FM-1 connected by USB.</span></a>
  <a href="emu/"><strong>Try it in the browser</strong><span>The same code, with sound. Nothing to install.</span></a>
  <a href="manual/"><strong>Manual</strong><span>Every page, the sequencers, song mode, FX, all the shortcuts.</span></a>
  <a href="firmware/__PKG__"><strong>Download</strong><span>__PKG__</span></a>
  <a href="unbrick/"><strong>Unbricker</strong><span>For an FM-1 that will not start: M-VAVE's firmware back.</span></a>
  <a href="__REPO__"><strong>Source</strong><span>GPL-3.0-only, on GitHub.</span></a>
</nav>
<div class="note" role="note">
  <p><b>Read before installing.</b> BAP-1 has been tested in the simulator and the browser emulator only.
  It has not been run on a real FM-1 yet. Installing firmware is at your own risk.</p>
  <p>The installer can put M-VAVE's own firmware back ("Back to the stock firmware"), and the unbricker is
  there for an FM-1 that will not start.</p>
</div>
<h2>A fork</h2>
<p>BAP-1 is a fork of <a href="https://github.com/RustyPawz/fm1-HYP1">HYP-1</a> by RedtailWorks (RustyPawz), the
hypnotic techno firmware for the FM-1, itself a fork of <a href="https://github.com/charlesvestal/fm1-amb">AMB-1</a>
by Charles Vestal. The platform, the update loader, the installer and the emulator are theirs, built on fm1-base
and felucca-bsp, from Felucca by Leo Kuroshita (H&uuml;gelton Instruments).</p>
<p class="small">M-VAVE and FM-1 are trademarks of their owners; BAP-1 is not affiliated with M-VAVE.</p>
<footer><span>BAP-1 BY S1NKA &middot; <a href="https://s1nka.com">S1NKA.COM</a></span><span>A FORK OF HYP-1 BY REDTAILWORKS</span></footer>
</main>
</body>
</html>
"""


# the installer in HYP-1's colours (fm1-base's page takes its own from these variables, light or dark), and the note
INSTALL_STYLE = """<style>
  :root, :root[data-theme="light"], :root[data-theme="dark"], :root:not([data-theme="light"]) {
    --bg: #1c1b19; --fg: #f3efe6; --dim: #bfbbb2; --accent: #e2482f; --on-accent: #1c1b19; --bad: #ff8a73; --focus: #f3efe6; }
  .hyp-note { border: 1px solid #e2482f; border-left-width: 5px; border-radius: 10px; padding: 10px 14px; margin: 0 0 1rem; font-size: .92em; }
  .hyp-note p { margin: 0; } .hyp-note b { color: #e2482f; } .hyp-note a { color: inherit; }
</style>
"""
INSTALL_NOTE = """  <div class="hyp-note" role="note">
  <p><b>BAP-1 by s1nka</b>, a fork of HYP-1 by RedtailWorks. Tested in the simulator and the browser emulator
  only: <b>not yet run on a real FM-1.</b> Installing is at your own risk; "Back to the stock firmware" below puts
  M-VAVE's own back.</p>
  </div>
"""


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_48\d{6}", product):
        raise SystemExit(f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"bap1-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    if out.exists():
        shutil.rmtree(out)
    for d in ("install", "manual", "firmware"):
        (out / d).mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    # the installer: fm1-base's page (as AMB-1's make_pages.py), filled in from app/fm1.toml, in HYP-1's colours,
    # with the note about the newer FM-1s under its title
    conf = read_conf(SRC / "app" / "fm1.toml")
    page = (BASE / "web" / "installer.html").read_text(encoding="utf-8")
    lib = "\n".join(strip_module((BASE / "web" / f).read_text(encoding="utf-8"))   # (fm1ota.js asks fm1ports.js's)
                    for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
    # m-bootloader (MIT), which the installer offers to install after HYP-1, with its licence (as fm1-base's make_site)
    boot = BASE / "web" / "m-bootloader" / f"fm1-uboot-{MBOOT_VERSION}.fwsc"
    boot_name = f"m-bootloader-{MBOOT_VERSION}.fwsc"
    shutil.copy(boot, out / "firmware" / boot_name)
    shutil.copy(BASE / "web" / "m-bootloader" / "LICENSE", out / "firmware" / "m-bootloader-LICENSE.txt")
    meta = json.dumps({"version": version, "product": product, "pkg": "../firmware/" + name,
                       "backup": bool(conf.get("backup")),
                       "boot": {"pkg": "../firmware/" + boot_name, "version": MBOOT_VERSION,
                                "sha256": hashlib.sha256(boot.read_bytes()).hexdigest()}})
    for mark in ("/*LIB*/", "/*META*/", "/*APP*/", "</head>", "<h1>Install {{NAME}}</h1>"):
        if page.count(mark) != 1:
            raise SystemExit(f"base/web/installer.html must contain {mark} once")
    page = page.replace("</head>", INSTALL_STYLE + "</head>").replace("<h1>Install {{NAME}}</h1>",
                                                                      "<h1>Install {{NAME}}</h1>\n" + INSTALL_NOTE)
    for key, val in (("NAME", "BAP-1"), ("REPO", REPO), ("REPO_SHORT", re.sub(r"^https?://", "", REPO)),
                     ("LICENSE", conf.get("licence", "GPL-3.0-only")), ("CREDITS", " " + conf.get("credits", "")),
                     ("RES", ""), ("RES_JA", "")):          # (no resource region: those lines are never shown)
        page = page.replace("{{" + key + "}}", val)
    # the firmware's own steps around an install (fm1.toml install_app; base/web/installer.html APP): HYP-1 has none
    app_js = (SRC / "app" / conf["install_app"]).read_text(encoding="utf-8") if conf.get("install_app") else "null"
    (out / "install" / "index.html").write_text(page.replace("/*LIB*/", lib).replace("/*META*/", meta)
                                                .replace("/*APP*/", app_js), encoding="utf-8")
    # the manual (a complete page; its images beside it)
    subprocess.run([sys.executable, str(SRC / "tools" / "manual_html.py"), str(SRC / "docs" / "MANUAL.md"),
                    str(out / "manual" / "index.html")], check=True, capture_output=True)
    man = out / "manual" / "index.html"                 # the build's own version, wherever the manual names one
    man.write_text(re.sub(r"HYP-1 version \d+\.\d+\.\d+", "HYP-1 version " + html.escape(version), man.read_text(encoding="utf-8")),
                   encoding="utf-8")
    shutil.copytree(SRC / "docs" / "img", out / "manual" / "img")
    if (SRC / "docs" / "HYP-1_Manual.pdf").exists():
        shutil.copy(SRC / "docs" / "HYP-1_Manual.pdf", out / "manual" / "HYP-1_Manual.pdf")
    # the landing page and its screenshots
    shutil.copytree(SRC / "docs" / "img", out / "img")
    (out / "index.html").write_text(LANDING.replace("__VERSION__", html.escape(version)).replace("__PKG__", name)
                                    .replace("__REPO__", REPO), encoding="utf-8")
    # the board: giscus over the repository's Discussions; config.json is what the workflow found
    # (BOARD_JSON: the GraphQL answer for the repository's id and Discussions categories), or nothing yet
    (out / "board").mkdir()
    (out / "board" / "index.html").write_text((SRC / "web" / "board.html").read_text(encoding="utf-8")
                                              .replace("__REPO_NAME__", REPO.split("github.com/")[-1]).replace("__REPO__", REPO),
                                              encoding="utf-8")
    shutil.copy(SRC / "web" / "board-giscus.css", out / "board" / "giscus-theme.css")
    board = {}
    try:
        r = json.loads(Path(os.environ["BOARD_JSON"]).read_text())["data"]["repository"]
        if r.get("hasDiscussionsEnabled"):
            board = {"repoId": r["id"], "categories": [{"id": c["id"], "name": c["name"]}
                                                       for c in r["discussionCategories"]["nodes"]]}
    except (KeyError, TypeError, ValueError, OSError):
        pass
    (out / "board" / "config.json").write_text(json.dumps(board), encoding="utf-8")
    emu = SRC / "app" / "build" / "emu"
    if not (emu / "app.wasm").exists():
        raise SystemExit("no app/build/emu/app.wasm: run ./build.sh --web (needs Emscripten)")
    shutil.copytree(emu, out / "emu")
    # the screen reader's words files (fm1-reader): every one ever made, for the devices that point at them
    if (SRC / "app" / "web" / "words").exists():
        shutil.copytree(SRC / "app" / "web" / "words", out / "words")
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html, install/ ({product}), manual/, emu/, board/ ({'ready' if board else 'waiting for Discussions'}), firmware/{name} ({len(raw)} B)")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
