"""Crea riferimenti/indice-trascrizioni.js a partire dalla cartella trascrizioni/.

Uso (dalla cartella del progetto):   python strumenti/indicizza_trascrizioni.py

Per ogni video sceglie la trascrizione migliore (italiano originale > italiano >
inglese), la divide per minuti, riconosce dispositivi/marche/effetti citati e
individua i passaggi con settaggi numerici ("gain a 6", "mid 4"...).
Il risultato è un file .js che Pedal Lab carica anche offline (doppio clic).
"""
import base64, gzip, html, json, re, sys, time
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "trascrizioni"
OUT = ROOT / "riferimenti" / "indice-trascrizioni.js"

LANG_PREF = ["it-orig", "it", "en-orig", "en"]
NAME_RE = re.compile(r"^(?P<base>.+?) \[(?P<id>[\w-]{11})\]\.(?P<lang>[\w-]+)\.(?P<ext>txt|vtt)$")
TXT_MIN_RE = re.compile(r"^\[(\d+)'\]\s*(.*)$")
VTT_TIME_RE = re.compile(r"^(\d+):(\d+):(\d+)\.\d+\s+-->")
TAG_RE = re.compile(r"<[^>]+>")
NOISE_RE = re.compile(r"\[(Musica|Music|Risate|Applausi|Applause)\]\s*", re.I)

# Etichetta -> espressione regolare (cercata in titolo + testo, senza maiuscole)
TAGS = {
    # piattaforme / modeler
    "NAM": r"\bnam\b|neural amp", "IR": r"\bir\b|\birs\b|impulse response|risposta all'impulso",
    "Tonex": r"tone ?x\b", "Helix": r"\bhelix|hx ?stomp|pod go", "Fractal": r"fractal|axe ?fx|\bfm ?[39]\b|vp4",
    "Quad Cortex": r"quad ?cortex|nano ?cortex", "Kemper": r"kemper", "Headrush": r"headrush",
    "Boss": r"\bboss\b|\bgt-?1000|\bgx-?100", "Line 6": r"line ?6", "Mooer": r"mooer", "Valeton": r"valeton",
    "Sonicake": r"sonicake", "Hotone": r"hotone|ampero", "Nux": r"\bnux\b", "Zoom": r"\bzoom (?:g|ms)",
    "THU": r"\bthu\b|overloud", "Stompstation": r"stompstation", "Darkglass": r"darkglass|anagram",
    "Tone3000": r"tone ?3000|tonehunt",
    # ampli
    "Marshall": r"marshall|plexi|jcm ?\d|jvm|\b1959\b", "Fender": r"fender|twin reverb|deluxe reverb|bassman|princeton",
    "Vox": r"\bvox\b|ac ?30", "Mesa": r"mesa|boogie|rectifier|mark ?(?:iv|v|vii|7)", "Dumble": r"dumble|\bods\b",
    "Friedman": r"friedman|be-?100", "Soldano": r"soldano|slo", "Bogner": r"bogner", "Peavey/EVH": r"5150|evh|peavey",
    "Two Rock": r"two ?rock", "Fryette": r"fryette", "Diezel": r"diezel", "Orange": r"\borange\b", "Victory": r"victory",
    # effetti
    "Overdrive": r"overdrive|tube ?screamer|\bts ?-?(?:9|808)\b|klon|blues ?driver", "Distorsione": r"distorsor|distortion|\brat\b",
    "Fuzz": r"\bfuzz|big ?muff", "Boost": r"\bboost", "Compressore": r"compress", "Delay": r"\bdelay|\becho\b|eco ",
    "Riverbero": r"riverber|\breverb", "Chorus": r"chorus", "Phaser": r"phaser|phase ?90", "Flanger": r"flanger",
    "Tremolo": r"tremolo", "Wah": r"\bwah", "Pitch/Shimmer": r"shimmer|pitch ?shift|octaver|whammy|harmonizer",
    "Noise gate": r"noise ?gate|\bgate\b", "EQ": r"\beq\b|equalizz",
    # stili e argomenti
    "Clean": r"\bclean|pulit", "Crunch": r"crunch", "High gain": r"high ?gain|metal", "Blues": r"\bblues",
    "Ambient": r"ambient", "Tutorial": r"tutorial|come si |come fare|guida", "Confronto": r"\bvs\b|confronto|comparison",
    "Preset": r"\bpreset|\bpatch", "Cattura/Profilo": r"cattur|capture|profil",
}
TAGS = {k: re.compile(v, re.I) for k, v in TAGS.items()}

# Settaggi: parametro seguito (entro poche parole) da un numero
PARAMS = r"gain|guadagno|drive|bass|bassi|basse|mid|medi|middle|medie|treble|alti|acute|presence|presenza|master|volume|level|livello|tone|tono|feedback|mix|decay|depth|rate|threshold|soglia|sag|bright|resonance|depth"
# solo numeri scritti in cifre: le parole ("una", "due") danno troppi falsi positivi
SETTING_RE = re.compile(rf"\b({PARAMS})\b(?:\s+[^\s\d]+){{0,2}}?\s+(?:a|al|su|sul|sulle|sui|on|at|to|circa)?\s*(\d{{1,3}}(?:[.,]\d)?)\b(?!\s*(?:anni|euro|€|%|volte|minuti|secondi|video|preset))", re.I)


def parse_list(path):
    """_elenco.txt: data | titolo | url"""
    out = {}
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        parts = [p.strip() for p in line.split("|")]
        if len(parts) < 3:
            continue
        m = re.search(r"v=([\w-]{11})", parts[-1])
        if m:
            out[m.group(1)] = {"date": parts[0], "title": " | ".join(parts[1:-1])}
    return out


def read_txt(path):
    segs = {}
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = TXT_MIN_RE.match(line.strip())
        if m:
            segs.setdefault(int(m.group(1)), []).append(m.group(2))
        elif line.strip() and segs:
            segs[max(segs)].append(line.strip())
    return segs


def read_vtt(path):
    """Sottotitoli automatici YouTube: le righe con i tag <c> contengono le parole nuove."""
    segs, minute, last = {}, 0, None
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    tagged = any("<c>" in l for l in lines)
    for line in lines:
        m = VTT_TIME_RE.match(line)
        if m:
            minute = int(m.group(1)) * 60 + int(m.group(2))
            continue
        if not line.strip() or line.startswith(("WEBVTT", "Kind:", "Language:")) or "-->" in line:
            continue
        if tagged and "<c>" not in line and "<" not in line:
            continue  # riga ripetuta del cue precedente
        text = TAG_RE.sub("", line).strip()
        if text and text != last:
            segs.setdefault(minute, []).append(text)
            last = text
    return segs


def clean(s):
    s = html.unescape(s).replace(">>", " ")
    return re.sub(r"\s+", " ", NOISE_RE.sub("", s)).strip()


def main():
    t0 = time.time()
    videos, settings_total = [], 0
    tag_count, lang_count = Counter(), Counter()
    for chdir in sorted(p for p in SRC.iterdir() if p.is_dir()):
        listing = parse_list(chdir / "_elenco.txt")
        files = {}
        for f in chdir.iterdir():
            m = NAME_RE.match(f.name)
            if m:
                files.setdefault(m.group("id"), {}).setdefault(m.group("lang"), {})[m.group("ext")] = f
                listing.setdefault(m.group("id"), {"date": m.group("base")[:8], "title": m.group("base")[11:]})
        for vid, info in listing.items():
            segs, lang = {}, None
            for lg in LANG_PREF:
                cand = files.get(vid, {}).get(lg)
                if cand:
                    segs = read_txt(cand["txt"]) if "txt" in cand else read_vtt(cand["vtt"])
                    lang = lg
                    break
            seg_list = []
            for minute in sorted(segs):
                txt = clean(" ".join(segs[minute]))
                if txt:
                    seg_list.append([minute, txt])
            full = info["title"] + " " + " ".join(t for _, t in seg_list)
            # tag se citato nel titolo, oppure se ricorre spesso rispetto alla durata
            # (nei video lunghi una citazione ogni tanto non basta)
            need = max(3, round(len(seg_list) * 0.25))
            tags = [k for k, rx in TAGS.items() if rx.search(info["title"]) or len(rx.findall(full)) >= need]
            sets = []
            for minute, txt in seg_list:
                for m in SETTING_RE.finditer(txt):
                    a, b = max(0, m.start() - 60), min(len(txt), m.end() + 40)
                    sets.append([minute, m.group(1).lower(), m.group(2).lower(), txt[a:b]])
            settings_total += len(sets)
            tag_count.update(tags)
            lang_count[lang or "nessuna"] += 1
            d = info["date"]
            videos.append({"id": vid, "ch": chdir.name, "date": f"{d[:4]}-{d[4:6]}-{d[6:8]}" if len(d) == 8 else d,
                           "title": info["title"], "lang": lang, "tags": tags, "set": sets[:60], "seg": seg_list})
    videos.sort(key=lambda v: v["date"], reverse=True)
    OUT.parent.mkdir(exist_ok=True)
    payload = {"generated": time.strftime("%Y-%m-%d %H:%M"), "channels": sorted({v["ch"] for v in videos}), "videos": videos}
    # JSON compresso (gzip) e codificato base64: Pedal Lab lo decomprime nel browser.
    # Così il file resta ~4 volte più piccolo e si carica anche aprendo index con doppio clic.
    raw = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    b64 = base64.b64encode(gzip.compress(raw, 9)).decode("ascii")
    OUT.write_text(f'window.PEDAL_REFS_GZ="{b64}";\n', encoding="ascii")
    print(f"JSON {len(raw)/1e6:.1f} MB -> compresso {len(b64)/1e6:.1f} MB")
    print(f"Video: {len(videos)}  con trascrizione: {sum(1 for v in videos if v['seg'])}")
    print("Lingue:", dict(lang_count))
    print(f"Passaggi con settaggi: {settings_total}")
    print("Tag più frequenti:", tag_count.most_common(40))
    print(f"Scritto {OUT.relative_to(ROOT)} ({OUT.stat().st_size/1e6:.1f} MB) in {time.time()-t0:.1f}s")


if __name__ == "__main__":
    sys.exit(main())
