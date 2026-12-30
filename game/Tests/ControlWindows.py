from pathlib import Path
import csv,re
t=Path(__file__).resolve().parent
game=t.parent
src=game/'Source/Dock07Run'
tide=(src/'Tide.h').read_text(encoding='utf8')
brood=(src/'ShoreCrabs.cpp').read_text(encoding='utf8')
walk=(src/'DockMotion.cpp').read_text(encoding='utf8')
def found(pattern,string):
    return tuple(float(v) for v in re.search(pattern,string).groups())
prime=found(r'Prime=([.\d]+)f',tide)[0]
delay=found(r'Delayed\?([.\d]+)f:0',tide)[0]
assert delay==.32
frost,red=found(r'float Radius\(\) const \{ return Frost\?([\d.]+)f:([\d.]+)f',tide)
blue,green=found(r'Chill>0\?([.\d]+)f:Linked\(\)\?([.\d]+)f',tide)
coldstart,burnstart=found(r'Fuse.Frost\?(\d+):(\d+)',brood)
run,ads,hip=found(r'Running\?([\d.]+)f:bAim\?([\d.]+)f:([\d.]+)f',walk)
low=found(r'MaxWalkSpeedCrouched=Pace\*([\d.]+)f',walk)[0]
assert (prime,red,frost,burnstart,coldstart,green,blue)==(.86,216,254,124,148,.57,.36)
with (game/'Validation/ControlWindows.csv').open('w',newline='',encoding='utf-8') as f:
    w=csv.writer(f);w.writerow(['crab','condition','motion','speed_cap_cm_s','required_at_trigger_edge_cm','prime_ms','min_travel_ms','ideal_margin_ms'])
    for crab,dist in [('red',red-burnstart),('frost',frost-coldstart)]:
        for state,mult in [('normal',1),('tethered',green),('frozen',blue)]:
            for mode,speed in [('crouch',low),('ADS',ads),('walk',hip),('forward_sprint',run)]:
                fuse=prime+(delay if crab=='red' and state=='frozen' else 0)
                duration=dist/(speed*mult)
                w.writerow([crab,state,mode,round(speed*mult,3),int(dist),round(1000*fuse),round(1000*duration,1),round(1000*(fuse-duration),1)])
                if state=='frozen' and mode in ('ADS','walk'):print(crab,mode,'travel + spare ms:',round(duration*1000),round((fuse-duration)*1000))