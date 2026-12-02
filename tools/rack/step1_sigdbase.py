"""Step 1: request the module database (0E) and save the 0C reply in the data folder (H7600_DATA_DIR):
sigdbase_0c.syx (the raw message) and sigdbase.txt (its text, what the app and the tests read)."""
import os, sys, time, h76
OUT = h76.data_dir()
u = h76.Unit(log_path=os.path.join(OUT, "rack.log"))
m = u.mark(); t0 = u.sysex(0x0E); print("TX", (h76.HDR + b"\x0e\xf7").hex(" "))
last_n, last_change, first = 0, time.time(), None
while True:
    time.sleep(0.5)
    got = u.since(m)
    n = sum(len(b) for _, b in got)
    if got and first is None:
        first = got[0][0]; print(f"first bytes after {first - t0:.2f}s")
    if n != last_n:
        last_n, last_change = n, time.time()
    done = any(h76.Unit.is_code(0x0C)(b) for _, b in got)
    if done or time.time() - last_change > 300:
        break
big = [b for _, b in got if h76.Unit.is_code(0x0C)(b)]
if big:
    open(os.path.join(OUT, "sigdbase_0c.syx"), "wb").write(big[0])
    open(os.path.join(OUT, "sigdbase.txt"), "wb").write(big[0][5:-1].replace(b"\x00", b""))
    print("saved", len(big[0]), "bytes in", OUT, "; total time", f"{got[-1][0] - t0:.1f}s")
for i, (t, b) in enumerate(got):
    print(f"[{i}] +{t - t0:.2f}s len={len(b)} {b[:16].hex(' ')} ... {b[-4:].hex(' ')}")
u.close()
