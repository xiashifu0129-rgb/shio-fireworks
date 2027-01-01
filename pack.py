import base64,json,re
from pathlib import Path as P
b64=lambda f:base64.b64encode(P('art/'+f).read_bytes()).decode()
assets=dict(wasm=b64('engine.wasm'),pics=['data:image/'+n.split('.')[1]+';base64,'+b64(n) for n in ['plate.webp','map.webp','eyes.webp','word.png']]);s=P('index.tpl').read_text().replace('@ASSETS@',json.dumps(assets))
for n in ['runtime','sound','code','app']:s=s.replace('@'+n.upper()+'@',P(n+'.js').read_text())
assert len(re.findall('</script',s))==1
P('shio.html').write_text(s)
