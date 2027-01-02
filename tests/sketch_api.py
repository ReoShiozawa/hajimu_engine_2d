"""Independent Python f64 oracle and optional GPU equivalence of display annotations."""
import json,math,random,subprocess,sys,tempfile
from pathlib import Path
rt,pkg=map(lambda x:Path(x).resolve(),sys.argv[1:3])
render=Path(sys.argv[3]).resolve() if len(sys.argv)>3 else None
j=lambda x:json.dumps(x,ensure_ascii=False,separators=(",",":"))
rng=random.Random(126)
world=[float(a) for _ in range(1024) for a in (1e9+rng.randrange(-100,100)/8,-1e9+rng.randrange(-100,100)/8)]
view=[1e9,-1e9,64,48,8,37.5,1]
c,s=math.cos(math.radians(view[5])),math.sin(math.radians(view[5]))
expected=[]
for x,y in zip(world[::2],world[1::2]):
    dx,dy=x-view[0],y-view[1]
    expected.extend((64+8*(c*dx-s*dy),48-8*(s*dx+c*dy)))
script=f'''import {j(str(pkg))} as D
function verify(ok,s):
    if not ok:
        print(s)
        exit(1)
    end
end
var state={j(view)}
var source={j(world)}
var projected=D["スケッチ点列変換"](state,source,false)
var expected={j(expected)}
var recovered=D["スケッチ点列変換"](state,projected,true)
var n=0
while n < len(source):
    verify(abs(projected[n]-expected[n])<1e-9,"independent screen")
    verify(abs(recovered[n]-source[n])<1.3e-7,"f64 back")
    n+=1
end
var first=[projected[0],projected[1]]
var zoomed=D["スケッチ基準ズーム"](state,first,3.25)
var moved=D["スケッチ点列変換"](zoomed,[source[0],source[1]],false)
verify(abs(moved[0]-first[0])<1e-9 and abs(moved[1]-first[1])<1e-9,"anchor")
var panned=D["スケッチ平行移動"](zoomed,8,-4)
moved=D["スケッチ点列変換"](panned,[source[0],source[1]],false)
verify(abs(moved[0]-first[0]-8)<1e-9 and abs(moved[1]-first[1]+4)<1e-9,"pan logical")
verify(D["スケッチ基準ズーム"](state,first,0)==null,"reject scale")
verify(D["スケッチ点列変換"](state,[1,2,3],false)==null,"odd vector")
verify(D["スケッチ点列変換"]([0,0,0,0,0,0,1],[1,2],false)==null,"invalid view")
'''
if render:
    script += f'''import {j(str(render))} as E
E["オフスクリーン作成"](64,64)
var new_frame=E["描画先作成"](96,64)
var old_frame=E["描画先作成"](96,64)
var place_view=[1000000000,1000000000,24,20,16,0,1]
var endpoints=D["スケッチ点列変換"](place_view,[1000000000,1000000000,1000000003,1000000000],false)
var dim=D["スケッチ寸法表示線"]([endpoints[0],endpoints[1]],[endpoints[2],endpoints[3]],12,5)
var ref=[24,20,24,36,72,20,72,36,24,32,72,32,24,32,29,34,24,32,29,30,72,32,67,34,72,32,67,30,48,40]
var i=0
while i < 30:
    verify(dim[i]==ref[i],"annotation layout")
    i+=1
end
verify(E["描画先開始"](new_frame,0,0,0,0),"frame begin")
i=0
while i < 28:
    verify(E["連続線描画"]([dim[i],dim[i+1],dim[i+2],dim[i+3]],false,1.5,1,1,1,1),"draw annotation")
    i+=4
end
verify(E["描画先終了"](),"frame end")
verify(E["描画先開始"](old_frame,0,0,0,0),"baseline begin")
i=0
while i < 28:
    verify(E["連続線描画"]([ref[i],ref[i+1],ref[i+2],ref[i+3]],false,1.5,1,1,1,1),"draw baseline")
    i+=4
end
verify(E["描画先終了"](),"baseline end")
var old_pixels=E["描画先画素"](old_frame,0,0,96,64)
var new_pixels=E["描画先画素"](new_frame,0,0,96,64)
i=0
var rendered=0
while i < len(old_pixels):
    verify(old_pixels[i]==new_pixels[i],"GPU exact")
    if new_pixels[i]>0:
        rendered+=1
    end
    i+=1
end
verify(rendered>100,"actual draw occurred")
E["ウィンドウ削除"]()
print("24,576 identical annotation RGBA bytes")
'''
script+='print("sketch API: PASS")\n'
with tempfile.TemporaryDirectory() as td:
    p=Path(td)/"check.jp";p.write_text(script,encoding="utf-8")
    result=subprocess.run([rt,p],cwd=td,capture_output=True,text=True,timeout=30)
    assert result.returncode==0 and "sketch API: PASS" in result.stdout,(result.stdout,result.stderr)
print(result.stdout.strip())
print("PASS independent 2,048 projected F64 components and 2,048 inverse coordinates")
