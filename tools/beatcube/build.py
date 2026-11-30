#!/usr/bin/env python3
# one page: template + font + the scripts
#   python3 tools/beatcube/build.py            -> public/beat/index.html
#   python3 tools/beatcube/build.py OUT.html   -> somewhere else
import base64, pathlib, sys
root = pathlib.Path(__file__).parent
font = base64.b64encode((root / 'vt323-latin-400-normal.woff2').read_bytes()).decode()   # VT323, SIL Open Font License
js = '\n'.join((root / 'src' / f).read_text() for f in ['theory.js', 'dsp.js', 'gen.js', 'engine.js', 'model.js', 'vary.js', 'listen.js', 'ui.js'])
js = "'use strict';\n" + js.replace('</script', '<\\/script')
html = (root / 'template.html').read_text().replace('/*FONT*/', font).replace('/*JS*/', js)
out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else root.parent.parent / 'public' / 'beat' / 'index.html'
out.parent.mkdir(exist_ok=True)
out.write_text(html)
print(out, len(html) // 1024, 'KB')
