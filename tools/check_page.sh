#!/bin/bash
# Run before building the firmware: the browser page (GamePage.h) must be valid JavaScript and still define the functions its frame loop calls.
# A syntax error or a cut-off function does not stop the C++ build, but it leaves the page BLACK ("Da ket noi" and nothing else).
set -e
cd "$(dirname "$0")/.."
python3 - <<'PY'
import re,subprocess,sys,tempfile,os
s=open('GamePage.h').read();a=s.index('R"GAMEPAGE(');b=s.index(')GAMEPAGE"',a);html=s[a+11:b]
js=html[html.index('<script>')+8:html.rindex('</script>')]
f=tempfile.NamedTemporaryFile('w',suffix='.js',delete=False);f.write(js);f.close()
r=subprocess.run(['node','--check',f.name],capture_output=True,text=True);os.unlink(f.name)
if r.returncode:print('PAGE SCRIPT HAS A SYNTAX ERROR:\n'+r.stderr[:600]);sys.exit(1)
need=['glRoadLamps','glBuildObjects','glHouseLights','glStreetLamp','glLampFree','glCyberTower0','glBillboard','glRender','glBuildTile','glTileUpdate','evtFireworks','evtGreeting','evtLakes','makeRealWorld','setWorld','loadCity']
missing=[n for n in need if not re.search(r'function\s+'+n+r'\b',js)]
if missing:print('PAGE IS MISSING FUNCTIONS:',missing);sys.exit(1)
print('page script OK (%d KB, all %d required functions present)'%(len(js)//1024,len(need)))
PY
