"""Build the interactive hero viewer's backplate. No file textures or gameplay dependencies."""
from pathlib import Path
import sys
import unreal
root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0,str(root/"Tools"))
from ue_surfaces import build_master, pick

# The plate fills the 1152px studio target. All line edges use at least
# 1.4 pixels of transition, including at polar-coordinate seams.
SKY=r"""
float2 p = (SheetUV - 0.5) * 2.0;
float2 q = p * float2(1.0,0.956);
float r = length(q);
float2 d = q / max(r,0.0001);
float ang = atan2(d.y,d.x);
float pi = 3.14159265;
float aa = 0.0029;
float halo = exp2(-3.6*r*r);
float fade = 1.0 - smoothstep(0.55,1.19,r);
float3 tint = saturate(Dye.rgb / max(0.12, max(Dye.r,max(Dye.g,Dye.b))));
float3 col = float3(.0045,.007,.0095) + halo * (float3(.017,.032,.041) + 0.033*tint);
float2 tilted = float2(.929*q.x-.370*q.y,.370*q.x+.929*q.y);
float ellipse = length(tilted * float2(.94,1.18));
float ellLine = 1.0 - smoothstep(.0006,.0006+aa,abs(ellipse-0.759));
float rings = 1.0 - smoothstep(.0009,.0009+aa,min(abs(r-.784),abs(r-.84)));
float arc = 1.0 - smoothstep(.001,.001+aa,abs(r-.68));
float dial = abs(frac(ang*(48./pi)+.5)-.5)*.053;
float major = abs(frac(ang*(6./pi)+.5)-.5)*.419;
float leg = lerp(.008,.035,1.0-smoothstep(.002,.014,major));
float marks = (1.0-smoothstep(.0009,.0009+aa,dial)) * (1.0-smoothstep(leg,leg+aa,abs(r-.814)));
float diamond = abs(abs(r-.812) + .80*major - .023);
float inlay = 1.0-smoothstep(.0007,.0007+aa,diamond);
float dots = 1.0-smoothstep(.004,.004+aa,length(float2(major,r-.812)));
float brass = .64*rings + .52*marks + .41*ellLine + .19*arc + inlay + 1.7*dots;
col += brass * float3(.062,.043,.019) * (.67+.33*fade);
float sparks = 0.;
[unroll]
for (int j=0;j<2;j++)
{
    float2 grid = p * (6.+5.*float(j)) + float2(.045*Moment,.103*Moment);
    float2 idx = floor(grid);
    float seed = frac(sin(dot(idx+float(j),float2(127.1,311.7)))*43758.5453);
    float2 pos = float2(frac(19.17*seed), frac(48.331*seed))*.76+.12;
    float2 dust = frac(grid)-pos;
    float light = .62+.38*sin(Moment*(.57+seed)+seed*8.);
    sparks += (1.-smoothstep(.009,.027+.013*float(j),length(dust)))*step(.77,seed)*light;
}
col += fade*sparks*float3(.23,.155,.074);
float edge = smoothstep(.76,1.025,max(abs(p.x),abs(p.y)));
return col*(1.-.62*edge);
"""

def fill(g):
    links={"SheetUV":g.node("TextureCoordinate"),"Dye":g.vector("Dye",(.13,.4,.69,1.)),"Moment":g.scalar("Moment",0.)}
    pins=[]
    for key in links:
        p=unreal.CustomInput()
        p.set_editor_property("InputName",key)
        pins.append(p)
    sky=g.node("Custom",Code=SKY,Description="Tidal astrolabe",
               OutputType=pick(unreal.CustomMaterialOutputType,"CMOT_Float3"),Inputs=pins)
    for key,value in links.items():g.link(value,sky,key)
    g.out(sky,"MP_EmissiveColor")

if __name__=="__main__":
    build_master("M_StudioTide","BLEND_Opaque",True,fill,TwoSided=True)
    unreal.log("STUDIO material ready")
