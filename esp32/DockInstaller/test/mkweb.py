# makes a test error.blue (web/) for the dock: a catalog with 4 apps and an error.dos 3.9 in 4 parts
#   python3 mkweb.py web [alpha version] [edition file]
import hashlib, json, os, random, shutil, sys
W = sys.argv[1]; ver = sys.argv[2] if len(sys.argv) > 2 else "1.0"
shutil.rmtree(W, ignore_errors=True)
os.makedirs(W + "/funkey/opk"); os.makedirs(W + "/funkey/fwparts/errordos-3.9"); os.makedirs(W + "/api/news")
sha = lambda b: hashlib.sha256(b).hexdigest()
progs = []
def app(id, data, folder="Applications", version="1.0"):
    open(f"{W}/funkey/opk/{id}.opk", "wb").write(data)
    progs.append({"id": id, "name": id.title(), "version": version, "folder": folder, "opk": f"opk/{id}.opk", "size": len(data), "sha256": sha(data)})
app("snake", open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../public/funkey/opk/snake.opk"), "rb").read())
random.seed(1)
app("alpha", random.randbytes(20000) + (b"v2" if ver != "1.0" else b""), version=ver)
app("beta", random.randbytes(30000))
app("gamma", random.randbytes(50000), folder="Games")
random.seed(9)
fw = random.randbytes(3 * 1048576 + 500000)
parts, P = [], 1048576
for i in range(0, len(fw), P):
    b = fw[i:i + P]; name = f"fwparts/errordos-3.9/FunKey-rootfs-errordos-3.9.fwu.{i // P:03d}"
    open(f"{W}/funkey/{name}", "wb").write(b)
    parts.append({"path": name, "size": len(b), "sha256": sha(b)})
cat = {"device": "FunKey S", "programs": progs, "firmware": [{"id": "errordos", "name": "error.dos", "version": "3.9",
       "file": "FunKey-rootfs-errordos-3.9.fwu", "url": "firmware/FunKey-rootfs-errordos-3.9.fwu", "size": len(fw), "sha256": sha(fw), "parts": parts}]}
json.dump(cat, open(W + "/funkey/catalog.json", "w"), indent=1)
open(W + "/fw.sha", "w").write(sha(fw))
shutil.copy(sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "edition.txt"), W + "/api/news/funkey")   # as error.blue/api/news/funkey gives it
