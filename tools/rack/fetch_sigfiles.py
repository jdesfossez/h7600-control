"""Load factory presets (bank change + Program Change) and save each one's quick sigfile (0B -> 0A)
in <H7600_DATA_DIR>/sigfiles, as NNNN_Name.sig (text) and .syx (the raw message). Read-only, but it
changes which program is loaded on the unit. Needs SETUP > MIDI > MIDI map = none.

  fetch_sigfiles.py                the short default list (the simple presets and the ones the tests name)
  fetch_sigfiles.py 513 4210 ...   these presets
  fetch_sigfiles.py all            every preset of the catalog (1114 presets, about 5 s each)
"""
import json, os, re, sys, h76
HERE = os.path.dirname(os.path.abspath(__file__))
CATALOG = {p["number"]: p["name"] for p in json.load(open(os.path.join(HERE, "../../resources/presets.json"), encoding="utf-8"))["presets"]}
DEFAULT = [11, 12, 13, 7010, 319, 316, 314, 312, 317, 311, 513, 4210]
args = sys.argv[1:]
numbers = sorted(CATALOG) if args == ["all"] else [int(a) for a in args] or DEFAULT
OUT = h76.data_dir("sigfiles")
norm = lambda s: re.sub(r"[^a-z0-9]", "", s.lower())
u = h76.Unit(log_path=os.path.join(h76.data_dir(), "rack.log"))
for num in numbers:
    name = CATALOG.get(num, "")
    for attempt in (1, 2):
        u.load(num); s, _ = u.sigfile()
        title = re.search(r'^HEAD\S* (?:\S+ )+?"([^"]*)"', u.lines(s)[0]).group(1)
        if not name or norm(title) == norm(name): break
    fn = f"{num:04d}_{re.sub(r'[^A-Za-z0-9]+', '_', name or title).strip('_')}"
    open(f"{OUT}/{fn}.syx", "wb").write(s)
    open(f"{OUT}/{fn}.sig", "wb").write(s[5:-1].replace(b"\x00", b""))
    print(f"{num} {name!r}: title {title!r} match={norm(title)==norm(name)} attempts={attempt} {len(s)} B -> {fn}.sig", flush=True)
print("saved in", OUT, "; the unit now has", numbers[-1], "loaded")
sys.stdout.flush(); os._exit(0)
