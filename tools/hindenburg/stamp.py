# After any change in public/hindenburg/js: writes one version into index.html's import map, so old and new modules never mix.
import re,glob,hashlib,os
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../public/hindenburg/'); h=hashlib.sha1()
F=sorted(glob.glob(D+'js/*'))
for f in F: h.update(open(f,'rb').read())
v=h.hexdigest()[:8]; m=''.join(f',"./js/{os.path.basename(f)}":"./js/{os.path.basename(f)}?v={v}"' for f in F if f.endswith('.js') and not f.endswith('main.js'))
s=open(D+'index.html').read(); C='https://cdn.jsdelivr.net/npm/three@0.187.0/'
s=re.sub(r'<script type="importmap">.*?</script>',lambda _:'<script type="importmap">{"imports":{"three":"'+C+'build/three.module.js","three/addons/":"'+C+'examples/jsm/"'+m+'}}</script>',s,flags=re.S)
s=re.sub(r'src="js/main\.js[^"]*"',f'src="js/main.js?v={v}"',s); open(D+'index.html','w').write(s); print(v)
