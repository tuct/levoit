"""Build the documentation site's content from the repo's markdown.

The pages stay where they are (README.md, docs/, devices/, components/); this
copies them into the Starlight project and the images they use into public/:

    python site/prepare.py            before `astro build`: pages, images, menu, home
    python site/prepare.py redirects  after it: the old Jekyll site's *.html URLs
    python site/prepare.py check      then: every link within the site leads somewhere

Per page: README.md becomes the folder's index, paths are lowercased, the first
`# ` heading becomes the title, the "← Back" lines go (the menu does that), and
links are rewritten to the site's URLs. A link to a file that is not a page
goes to GitHub. Run from anywhere; nothing it writes is committed.
"""

import json
import os
import re
import shutil
import sys
from pathlib import Path, PurePosixPath
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "site"
DOCS = SITE / "src/content/docs"
PUBLIC = SITE / "public"
DIST = SITE / "dist"
BASE = "/levoit/"
GITHUB = "https://github.com/tuct/levoit/tree/main/"

# not pages: tooling, tests, the change log fragments, the superseded projects
SKIP = re.compile(
    r"^(\.github|site|tests|logic2|tools|changelog\.d|projects)/|/tests/|/changelog\.d/|/\.github/"
    r"|^(AGENTS|CLAUDE)\.md$|/node_modules/"
)
# plans, drafts and checklists: on GitHub, not on the site (a link to one goes there)
PLANS = re.compile(r"^docs/(firmware-updates|humidifiers|shared-core)\.md$|^docs/esphome-devices/|/SHARED-CORE-TEST\.md$")
IMG = re.compile(r"\.(png|jpe?g|svg|webp|gif)$", re.I)
LINK = re.compile(r'(\]\(|(?:src|href|srcset)=")([^)"#\s]+)(#[^)"\s]*)?')

# the menu: devices by family, each with its extra pages
PURIFIERS = ["core200s", "core300s", "core400s", "core600s", "vital100s", "vital200s", "vital-pet-pro",
             "everest-air", "eleva-300x", "sprout", "mini", "lv131", "lv131s"]
HUMIDIFIERS = ["classic-300s", "oasismist-450s", "neoclassic-650s", "superior-6000s", "lv600s"]
PHILIPS = ["philips-600-series", "philips-900-series"]
NAMES = {
    "core200s": "Core 200S", "core300s": "Core 300S", "core400s": "Core 400S", "core600s": "Core 600S",
    "vital100s": "Vital 100S", "vital200s": "Vital 200S", "vital-pet-pro": "Vital Pet Pro",
    "everest-air": "Everest Air", "eleva-300x": "Eleva 300X", "sprout": "Sprout", "mini": "Mini",
    "lv131": "LV-PUR131", "lv131s": "LV-PUR131S", "classic-300s": "Classic 300S",
    "oasismist-450s": "OasisMist 450S", "neoclassic-650s": "NeoClassic 650S", "superior-6000s": "Superior 6000S", "lv600s": "LV600S",
    "philips-600-series": "Philips 600 series", "philips-900-series": "Philips 900 series",
}
EXTRA_PAGES = (("PROTOCOL.md", "Protocol"), ("HARDWARE.md", "Hardware"), ("stock-firmware.md", "Stock firmware"))

# the home page: what it does, each with an icon (24x24, stroked)
FEATURES = [
    ("No cloud", "The purifier talks to Home Assistant over the local ESPHome API. No VeSync account.",
     "M7 18h10.5a3.5 3.5 0 0 0 .6-6.95A6 6 0 0 0 6.6 9.6 4.25 4.25 0 0 0 7 18zM3 3l18 18"),
    ("The stock features", "Speeds, modes, sensors, filter life, display and child lock, as far as each model has them.",
     "M4 6h9M17 6h3M4 12h3M11 12h9M4 18h11M19 18h1M15 4v4M9 10v4M17 16v4"),
    ("Updates from Home Assistant", "The Levoit ESPHome integration builds and installs new releases over the air.",
     "M20 11a8 8 0 0 0-14.9-4M4 3v4h4M4 13a8 8 0 0 0 14.9 4M20 21v-4h-4"),
    ("Reversible", "Back up the stock firmware first, or leave the original ESP in place and add your own.",
     "M9 14 4 9l5-5M4 9h10.5a5.5 5.5 0 0 1 0 11H11"),
]
# the Home Assistant side: name, what it does, logo (or an icon), link
SCREEN_ICON = "M3 5h18v12H3zM8 21h8M12 17v4"
PROJECTS = [
    ("Levoit ESPHome", "Add a device step by step, and get its firmware updates in Home Assistant.",
     "https://raw.githubusercontent.com/tuct/levoit-esphome-ha/main/images/logo.png",
     "https://github.com/tuct/levoit-esphome-ha"),
    ("Room Climate", "Rooms, device pages and dashboard cards for purifiers, humidifiers and heating, of any brand.",
     "https://raw.githubusercontent.com/tuct/room-climate-ha/main/custom_components/room_climate/brand/icon.png",
     "https://github.com/tuct/room-climate-ha"),
    ("Group Manager", "See what controls your lights, and put Zigbee, Matter and Wi-Fi lights in one group.",
     "https://raw.githubusercontent.com/tuct/group-manager-ha/main/custom_components/group_manager/brand/icon.png",
     "https://github.com/tuct/group-manager-ha"),
    ("Tessera Room Climate", "A screen for a room's climate. Coming soon.", None,
     "https://github.com/tuct/tessera-room-climate"),
]
KOFI = "https://ko-fi.com/P4P721ETB5"
SECTIONS = ["Levoit air purifiers", "Levoit humidifiers", "Philips", "More Levoit: custom hardware"]


def pages(plans=False):
    """the site's pages; with plans, the ones left on GitHub"""
    found = []
    for root, dirs, files in os.walk(ROOT):
        dirs[:] = [d for d in dirs if d not in (".git", "node_modules")]
        for name in files:
            rel = Path(root, name).relative_to(ROOT).as_posix()
            if name.endswith(".md") and not SKIP.search(rel) and bool(PLANS.search(rel)) == plans:
                found.append(rel)
    return sorted(found)


def is_index(rel):
    return PurePosixPath(rel).stem.lower() in ("readme", "index")


def slug(rel):
    """a page's path under the base, as Starlight makes it: lowercase, no dots
    or other signs (MCU_2.0.0_baseline: mcu_200_baseline), a README its folder's"""
    p = PurePosixPath(rel)
    parts = list(p.parent.parts) + ([] if is_index(rel) else [p.stem])
    return "/".join(re.sub(r"[^a-z0-9_-]", "", x.lower()) for x in parts)


def url(rel):
    s = slug(rel)
    return f"{BASE}{s}/" if s else BASE


def convert(rel, all_pages, images):
    text = (ROOT / rel).read_text(encoding="utf-8")

    def fix(m):
        pre, target, frag = m.group(1), m.group(2), m.group(3) or ""
        if re.match(r"^[a-z]+:|^/", target):
            return m.group(0)
        path = os.path.normpath(os.path.join(os.path.dirname(rel), target)).replace("\\", "/")
        if path.startswith(".."):
            return m.group(0)
        if IMG.search(path) and (ROOT / path).is_file():
            images.add(path)
            return f"{pre}{BASE}{path}{frag}"
        page = path if path.endswith(".md") else f"{path}/README.md"
        if page in all_pages:
            return f"{pre}{url(page)}{frag.lower()}"
        return f"{pre}{GITHUB}{path}{frag}"

    text = LINK.sub(fix, text)
    text = re.sub(r"^\[← Back[^\]]*\]\([^)]*\)\s*$", "", text, flags=re.M)
    m = re.search(r"^# (.+)$", text, re.M)
    title = m.group(1).strip() if m else PurePosixPath(rel).stem
    if m:
        text = text[: m.start()] + text[m.end():]
    title = title.replace("\\", "\\\\").replace('"', '\\"')
    # the "Edit page" link: the page's own file, not its copy in the site
    return f'---\ntitle: "{title}"\neditUrl: {GITHUB.replace("/tree/", "/edit/")}{rel}\n---\n{text}'


def device_pages(key):
    folder = key if key.startswith("philips") else f"levoit-{key}"
    items = [("Guide", f"devices/{folder}/README.md")]
    items += [(t, f"devices/{folder}/{f}") for f, t in EXTRA_PAGES if (ROOT / "devices" / folder / f).is_file()]
    return (NAMES[key], items)


def sidebar():
    menu = [
        ("Get started", [("Installing", "docs/installing.md"),
                         ("All devices", "devices/README.md"),
                         ("Updates from Home Assistant", "https://github.com/tuct/levoit-esphome-ha")]),
        ("Air purifiers", [device_pages(k) for k in PURIFIERS]),
        ("Humidifiers", [device_pages(k) for k in HUMIDIFIERS]),
        ("Philips", [device_pages(k) for k in PHILIPS]
         + [("Without ESPHome: local CoAP", "docs/philips-coap.md")]),
        ("Components", [("Overview", "components/README.md"), ("levoit", "components/levoit/README.md"),
                        ("philips", "components/philips/README.md"),
                        ("levoit_audio", "components/levoit_audio/README.md"),
                        ("lv600s_humidifier", "components/lv600s_humidifier/README.md")]),
        ("Developing", [("Adding a new device", "docs/adding-a-new-device.md"),
                        ("Supported and missing models", "docs/missing-devices.md"),
                        ("Capturing UART", "docs/capturing-uart.md"), ("UART protocol", "LEVOIT_UART.md"),
                        ("Vital 200S stock firmware", "docs/STOCK_FIRMWARE_FINDINGS.md"),
                        ("MCU 2.0.0 baseline", "docs/MCU_2.0.0_baseline.md"),
                        ("Contributing", "CONTRIBUTING.md")]),
        ("Home Assistant", [(name, link) for name, _, _, link in PROJECTS]),
        ("Changelog", "CHANGELOG.md"),
    ]

    def items(entries):
        out = []
        for label, v in entries:
            if isinstance(v, str) and v.startswith("https://"):
                out.append({"label": label, "link": v, "attrs": {"target": "_blank"}})
            elif isinstance(v, str):
                out.append({"label": label, "link": "/" + (slug(v) + "/" if slug(v) else "")})
            elif len(v) == 1 and not v[0][1].startswith("https://"):
                out.append({"label": label, "link": "/" + slug(v[0][1]) + "/"})
            else:
                out.append({"label": label, "collapsed": label != "Get started", "items": items(v)})
        return out

    return [{"label": "Home", "link": "/"}] + items(menu)


def devices(readme):
    """the README's device tables: section, name, page, photo, notes"""
    out = []
    for sec in re.split(r"^### ", readme, flags=re.M)[1:]:
        title = sec.split("\n", 1)[0].strip()
        for td in re.findall(r"<td[^>]*>(.*?)</td>", sec, re.S):
            a = re.search(r'<a href="\./([^"]+)"><img src="\./([^"]+)"[^>]*alt="([^"]+)"', td)
            if not a:
                continue
            notes = [re.sub(r"<[^>]+>", "", s).strip() for s in re.findall(r"<sub>(.*?)</sub>", td, re.S)]
            out.append({"section": title, "page": a.group(1).rstrip("/"), "photo": a.group(2),
                        "name": a.group(3), "notes": notes[:3]})
    return out


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace("{", "&#123;").replace("}", "&#125;")


def home(found, images, page_set):
    cards = []
    for sec in SECTIONS:
        items = [d for d in found if d["section"] == sec]
        if not items:
            continue
        cards.append(f"## {sec}\n\n<div class=\"dev-grid\">")
        for d in items:
            images.add(d["photo"])
            notes = "".join(f"<span>{esc(n)}</span>" for n in d["notes"])
            page = d["page"] if d["page"].endswith(".md") else f'{d["page"]}/README.md'
            href = url(page) if page in page_set else GITHUB + d["page"]
            cards.append(f'<a class="dev-card" href="{href}"><img src="{BASE}{d["photo"]}" alt="" '
                         f'loading="lazy" /><b>{esc(d["name"])}</b>{notes}</a>')
        cards.append("</div>\n")
    def svg(path):
        return f'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="{path}" /></svg>'

    features = "".join(f'<div class="feat"><span class="feat-ico">{svg(icon)}</span><b>{esc(title)}</b>'
                       f'<p>{esc(text)}</p></div>' for title, text, icon in FEATURES)
    projects = "".join(
        f'<a class="proj" href="{link}"><span class="proj-logo">'
        + (f'<img src="{logo}" alt="" />' if logo else svg(SCREEN_ICON))
        + f'</span><span><b>{esc(name)}</b><span>{esc(text)}</span></span></a>'
        for name, text, logo, link in PROJECTS)
    return f"""---
title: Levoit ESPHome
head:
  - tag: title
    content: "Levoit ESPHome: local firmware for Levoit air purifiers and humidifiers"
editUrl: false
template: splash
hero:
  tagline: Local firmware for Levoit air purifiers and humidifiers. No cloud, native Home Assistant, and the features of the stock app.
  image:
    file: ../../assets/header.jpg
  actions:
    - text: Get started
      link: {BASE}docs/installing/
      icon: right-arrow
    - text: All devices
      link: {BASE}devices/
      variant: minimal
---

<div class="feat-grid">{features}</div>

{chr(10).join(cards)}

## In Home Assistant

<div class="proj-grid">{projects}</div>

## Support

A hobby project, not affiliated with Levoit or Philips. If it saves you a purifier, or the cloud:

<a class="kofi" href="{KOFI}"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support me on Ko-fi" /></a>
"""


def build():
    for d in (DOCS, PUBLIC, SITE / "src/assets"):
        shutil.rmtree(d, ignore_errors=True)
    all_pages = pages()
    page_set = set(all_pages)
    images = set()
    for rel in all_pages:
        if rel == "README.md":
            continue  # the home page is its own
        dest = DOCS / (slug(rel) + "/index.md" if is_index(rel) else slug(rel) + ".md")
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(convert(rel, page_set, images), encoding="utf-8")
    (DOCS / "index.mdx").write_text(home(devices((ROOT / "README.md").read_text(encoding="utf-8")), images, page_set),
                                    encoding="utf-8")
    images.add("docs/images/logo/levoit-esphome.svg")  # the favicon
    images.add("docs/images/social-preview.png")  # the picture shared links show
    for img in sorted(images):
        dest = PUBLIC / img
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / img, dest)
    assets = SITE / "src/assets"
    assets.mkdir(parents=True)
    shutil.copy2(ROOT / "header.jpg", assets / "header.jpg")
    shutil.copy2(ROOT / "docs/images/logo/levoit-esphome.svg", assets / "logo.svg")
    shutil.copy2(ROOT / "docs/images/logo/levoit-esphome-dark.svg", assets / "logo-dark.svg")
    (SITE / "sidebar.json").write_text(json.dumps(sidebar(), indent=1), encoding="utf-8")
    print(f"{len(all_pages)} pages, {len(images)} images")


def redirects():
    """The Jekyll site served docs/installing.md at docs/installing.html; send
    those to the new URLs (a folder's README kept its URL, lowercase), and a
    plan to GitHub."""
    n = 0
    for rel in pages() + pages(plans=True):
        if is_index(rel):
            continue
        old = DIST / (rel[:-3] + ".html")
        if old.exists():
            continue
        old.parent.mkdir(parents=True, exist_ok=True)
        new = url(rel) if not PLANS.search(rel) else GITHUB.replace("/tree/", "/blob/") + rel
        old.write_text(
            f'<!doctype html><meta charset="utf-8"><title>Moved</title>'
            f'<meta http-equiv="refresh" content="0; url={new}"><link rel="canonical" href="{new}">'
            f'<a href="{new}">This page moved.</a>\n',
            encoding="utf-8",
        )
        n += 1
    print(f"{n} redirects")


def check():
    """every link within the built site leads to a page or a file"""
    broken = {}
    for html in DIST.rglob("*.html"):
        text = html.read_text(encoding="utf-8")
        for href in re.findall(r'(?:href|src)="(' + BASE + r'[^"#?]*)', text):
            path = DIST / unquote(href[len(BASE):])
            if href != BASE and not path.is_file() and not (path / "index.html").is_file():
                broken.setdefault(href, html.relative_to(DIST).as_posix())
    for href, page in sorted(broken.items()):
        print(f"broken: {href} (on {page})")
    print(f"{len(broken)} broken links")
    return 1 if broken else 0


if __name__ == "__main__":
    command = sys.argv[1] if len(sys.argv) > 1 else "build"
    sys.exit({"build": build, "redirects": redirects, "check": check}[command]() or 0)
