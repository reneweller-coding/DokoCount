"""DokoCount: das Handbuch (nur Deutsch), gebaut aus dem Text und den Bildern der App (nach dem von DARK CONCORDANCE).

    py -3 tools/manual/make_shots.py      -> docs/manual/shots/*.jpg (die App nimmt ihre Bilder selbst auf)
    py -3 tools/manual/make_manual.py     -> docs/manual/DokoCount-Handbuch.html und .pdf

Der Text steht in `chapters_de.txt`, in einer kleinen Auszeichnung: `# Kapitel`, `## Abschnitt`, Absätze durch
Leerzeilen getrennt, `- ` Listenpunkte, `|` Tabellenzeilen (die erste ist der Kopf, `|---|` wird übersprungen),
`[shot NAME | Unterschrift]` ein Bild aus docs/manual/shots (mehrere in einem Absatz stehen nebeneinander; ein
einzelnes Hochformat steht rechts neben dem Absatz davor, ein einzelnes Querformat groß in der Mitte),
`**fett**` und `Code` in Rückstrichen.

Das PDF druckt Edge oder Chrome ohne Fenster; ohne Browser entsteht nur die HTML-Datei. Das Inhaltsverzeichnis
bekommt seine Seitenzahlen in einem zweiten Durchgang (pdftotext, wenn vorhanden).
"""
import base64
import html
import io
import os
import re
import shutil
import subprocess
import time

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(ROOT, 'docs', 'manual')
NAME = 'DokoCount-Handbuch'

CSS = """
@page { size: A4; margin: 14mm 16mm 13mm 16mm; }
body { font: 10.2pt/1.5 "Segoe UI", "Helvetica Neue", Arial, sans-serif; color: #1a1d1b; background: #fff; margin: 0; }
h1 { font-size: 40pt; margin: 0 0 1mm 0; letter-spacing: 1pt; color: #1d4a33; font-weight: 600; }
h2 { font-size: 19pt; margin: 0 0 4mm 0; padding-bottom: 2mm; border-bottom: 2px solid #c8923a; color: #1d4a33; font-weight: 600; }
h3 { font-size: 12pt; margin: 6mm 0 1.8mm 0; color: #8a5a1c; font-weight: 600; page-break-after: avoid; clear: both; }
p { margin: 0 0 3.2mm 0; text-align: left; orphans: 3; widows: 3; }
ul { margin: 0 0 3.2mm 0; padding-left: 6mm; list-style: none; }
li { margin: 1mm 0; }
ul > li { position: relative; }
ul > li::before { content: ''; position: absolute; left: -4.2mm; top: 0.62em; width: 1.6mm; height: 1.6mm; border-radius: 50%; background: #c8923a; }
code { font: 9.4pt Consolas, monospace; background: #f1ece2; padding: 0 1mm; border-radius: 2px; }
.cover { page-break-after: always; text-align: center; padding-top: 12mm; }
.cover img.logo { width: 34mm; display: block; margin: 0 auto 7mm auto; border-radius: 6mm; }
.cover p { text-align: center; }
.sub { color: #5b645f; font-size: 14pt; margin: 0; }
.cover .row { margin-top: 12mm; }
.facts { margin-top: 8mm; color: #5b645f; font-size: 10pt; }
.toc { page-break-after: always; }
.toc ol { list-style: none; padding: 0; margin: 0; }
.toc li { margin: 0; line-height: 1.12; }
.toc .top { margin-top: 1.2mm; font-weight: 600; font-size: 10.6pt; }
.toc .sec { margin-left: 6mm; color: #3a423e; font-size: 8.8pt; }
.toc a { color: inherit; text-decoration: none; display: flex; }
.toc a span.t { flex: 0 0 auto; }
.toc a span.d { flex: 1 1 auto; border-bottom: 1px dotted #b9b2a3; margin: 0 1.5mm 0.9em 1.5mm; }
.toc a span.n { flex: 0 0 auto; color: #5b645f; }
.chapter { page-break-before: always; }
.chapter > :last-child { margin-bottom: 0; }
.chapter ul li::before { background: #c8923a; }
.row { display: flex; justify-content: center; gap: 5mm; margin: 2mm 0 5mm 0; page-break-inside: avoid; }
figure { margin: 0; width: 43mm; flex: 0 0 auto; }
figure img { width: 100%; display: block; border-radius: 3mm; border: 0.3mm solid #cfcabc; }
figcaption { color: #4d5651; font-size: 8.6pt; line-height: 1.35; margin-top: 1.6mm; font-style: italic; text-align: left; }
.row.one { float: right; display: block; width: 48mm; margin: 1mm 0 3mm 6mm; page-break-inside: avoid; }
.row.one figure { width: 48mm; }
figure.wide { width: 80mm; }
.row.solo figure.wide { width: 128mm; }
.cover figure.wide { width: 120mm; }
.chapter::after { content: ''; display: block; clear: both; height: 0; }
.cover .row { float: none; }
table { border-collapse: collapse; width: 100%; font-size: 9.5pt; margin: 2mm 0 5mm 0; page-break-inside: avoid; }
tr { page-break-inside: avoid; }
th { text-align: left; color: #4d5651; font-weight: 600; border-bottom: 1.5px solid #c8923a; padding: 1mm 1.5mm; }
td { border-bottom: 1px solid #ece6d8; padding: 1mm 1.5mm; vertical-align: top; }
"""


def read(path):
    return open(os.path.join(ROOT, path), encoding='utf-8').read()


def inline(text):
    t = html.escape(text)
    t = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', t)
    t = re.sub(r'`([^`]+)`', r'<code>\1</code>', t)
    return t


def picture(name, width=720):
    path = os.path.join(OUT, 'shots', name + '.jpg')
    if not os.path.exists(path):
        print('Bild fehlt:', name)
        return ''
    im = Image.open(path).convert('RGB')
    if im.width > width:
        im = im.resize((width, round(im.height * width / im.width)), Image.LANCZOS)
    buf = io.BytesIO()
    im.save(buf, 'JPEG', quality=84, optimize=True)
    return 'data:image/jpeg;base64,' + base64.b64encode(buf.getvalue()).decode('ascii')


def wide(name):
    """Whether a shot is landscape (PC, Steam Deck) rather than the phone's portrait."""
    path = os.path.join(OUT, 'shots', name + '.jpg')
    if not os.path.exists(path):
        return False
    w, h = Image.open(path).size
    return w > h


def table(head, rows):
    out = ['<table><tr>' + ''.join(f'<th>{inline(h)}</th>' for h in head) + '</tr>']
    for r in rows:
        out.append('<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>')
    return '\n'.join(out) + '</table>'


def anchor(text):
    return re.sub(r'\W+', '-', text.lower()).strip('-')


def version():
    m = re.search(r'project\(\s*DokoCount\s+VERSION\s+([0-9.]+)', read('CMakeLists.txt'))
    return m.group(1) if m else ''


def render(chapters):
    """The chapters as HTML; returns the contents (level, title, anchor) and the body."""
    body, toc = [], []
    open_chapter = False
    number = 0
    for block in re.split(r'\n\s*\n', chapters.strip()):
        lines = block.strip().split('\n')
        first = lines[0]
        if first.startswith('# '):
            if open_chapter:
                body.append('</div>')
            number += 1
            title = first[2:].strip()
            toc.append((1, f'{number}  {title}', anchor(title)))
            body.append(f'<div class="chapter" id="{anchor(title)}"><h2>{number}  {html.escape(title)}</h2>')
            open_chapter = True
            lines = lines[1:]
            if not lines:
                continue
            first = lines[0]
        if first.startswith('## '):
            title = first[3:].strip()
            toc.append((2, title, anchor(title)))
            body.append(f'<h3 id="{anchor(title)}">{html.escape(title)}</h3>')
            lines = lines[1:]
            if not lines:
                continue
            first = lines[0]
        text = '\n'.join(lines)
        if first.startswith('[shot '):
            figs, wides = [], []
            for name, caption in re.findall(r'\[shot (\w+)\s*\|\s*([^\]]*)\]', text):
                # Landscape pictures are drawn larger and wider (the HTML width of the picture: 1280 pixels).
                src = picture(name, 1280 if wide(name) else 720)
                if src:
                    wides.append(wide(name))
                    figs.append(f'<figure{" class=\"wide\"" if wide(name) else ""}><img src="{src}" '
                                f'alt="{html.escape(caption)}"><figcaption>{inline(caption)}</figcaption></figure>')
            if figs:
                kind = ''
                if len(figs) == 1:
                    kind = ' solo' if wides[0] else ' one'
                row = '<div class="row%s">%s</div>' % (kind, ''.join(figs))
                # A single portrait picture floats at the right of the paragraph before it (the text wraps around it).
                if kind == ' one' and body and body[-1].startswith('<p>'):
                    body.insert(len(body) - 1, row)
                else:
                    body.append(row)
        elif first.startswith('|'):
            rows = [[c.strip() for c in l.strip().strip('|').split('|')] for l in lines if not re.match(r'\|\s*-', l)]
            body.append(table(rows[0], rows[1:]))
        elif first.startswith('- '):
            items = []
            for line in lines:
                if line.startswith('- '):
                    items.append(line[2:])
                else:
                    items[-1] += ' ' + line.strip()
            body.append('<ul>' + ''.join(f'<li>{inline(i)}</li>' for i in items) + '</ul>')
        else:
            body.append(f'<p>{inline(" ".join(l.strip() for l in lines))}</p>')
    if open_chapter:
        body.append('</div>')
    return toc, body


def find_browser():
    for p in (r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe',
              r'C:\Program Files\Microsoft\Edge\Application\msedge.exe',
              r'C:\Program Files\Google\Chrome\Application\chrome.exe'):
        if os.path.exists(p):
            return p
    return None


def logo():
    data = open(os.path.join(ROOT, 'assets', 'icon.png'), 'rb').read()
    return 'data:image/png;base64,' + base64.b64encode(data).decode('ascii')


def page_html(toc, body, pages):
    """The whole page; `pages` maps an anchor to its page number (empty in the first pass)."""
    items = []
    for level, title, a in toc:
        n = pages.get(a, '')
        items.append(f'<li class="{"top" if level == 1 else "sec"}"><a href="#{a}"><span class="t">{html.escape(title)}</span>'
                     f'<span class="d"></span><span class="n">{n}</span></a></li>')
    cover = (f'<div class="cover"><img class="logo" src="{logo()}" alt=""><h1>DokoCount</h1>'
             f'<p class="sub">Handbuch &middot; Version {version()}</p>'
             f'<div class="row">' +
             f'<figure class="wide"><img src="{picture("home_q", 1280)}" alt=""></figure>'
             f'<figure><img src="{picture("home")}" alt=""></figure>' +
             '</div><p class="facts">Doppelkopf lernen, Schritt für Schritt &middot; für Windows, Linux (Steam Deck) und '
             'Android</p></div>'
             f'<div class="toc"><h2>Inhalt</h2><ol>{"".join(items)}</ol></div>')
    return (f'<!DOCTYPE html><html lang="de"><head><meta charset="utf-8"><title>DokoCount Handbuch</title>'
            f'<style>{CSS}</style></head><body>{cover}{"".join(body)}</body></html>')


def print_pdf(browser, out_html, pdf):
    if os.path.exists(pdf):
        os.remove(pdf)
    url = 'file:///' + out_html.replace('\\', '/')
    # A profile of its own, or a browser already running takes the call over and prints nothing.
    profile = os.path.join(ROOT, 'work', 'edge-profile')
    subprocess.run([browser, '--headless=new', '--disable-gpu', '--no-pdf-header-footer', '--user-data-dir=' + profile,
                    '--print-to-pdf=' + pdf, url], check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                   timeout=300)
    # The launcher may return before its child has printed: wait until the file stops growing.
    size = -1
    for _ in range(240):
        time.sleep(0.5)
        now = os.path.getsize(pdf) if os.path.exists(pdf) else -1
        if now > 0 and now == size:
            break
        size = now


def pages_of(pdf, toc):
    """The page of each heading (pdftotext, page by page); the contents' own pages are skipped."""
    tool = shutil.which('pdftotext')
    if not tool:
        return {}
    text = subprocess.run([tool, '-enc', 'UTF-8', '-layout', pdf, '-'], capture_output=True, text=True, encoding='utf-8').stdout
    pages = text.split('\f')
    found = {}
    start = 2  # the cover and the contents come first
    for level, title, a in toc:
        needle = re.sub(r'^\d+\s+', '', title)
        for i in range(start, len(pages)):
            lines = [re.sub(r'^\d+\s+', '', l.strip()) for l in pages[i].split('\n')]
            # A heading is alone on its line or followed by a gap (a picture beside it).
            if any(l == needle or (l.startswith(needle) and re.match(r'\s{2,}', l[len(needle):])) for l in lines):
                found[a] = i + 1
                start = i
                break
    return found


def main():
    toc, body = render(read('tools/manual/chapters_de.txt'))
    os.makedirs(OUT, exist_ok=True)
    out_html = os.path.join(OUT, NAME + '.html')
    browser = find_browser()
    pdf = os.path.join(OUT, NAME + '.pdf')
    pages = {}
    for attempt in range(2 if browser else 1):
        open(out_html, 'w', encoding='utf-8', newline='\n').write(page_html(toc, body, pages))
        if not browser:
            print('kein Browser: die HTML-Datei von Hand drucken')
            break
        print_pdf(browser, out_html, pdf)
        if attempt == 0:
            pages = pages_of(pdf, toc)
    print('geschrieben', out_html, f'{os.path.getsize(out_html) // 1024} KB')
    if os.path.exists(pdf):
        print('geschrieben', pdf, f'{os.path.getsize(pdf) // 1024} KB')
    else:
        print('PDF fehlgeschlagen')


main()
