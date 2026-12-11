#!/usr/bin/env python3
"""Deterministic RTAL V0.5A rhythm bank, compatible with DTPattern v1."""
import struct, zlib, random, pathlib, sys, hashlib
styles=[('Classic',108,0,['Analog Grid','Studio Backbeat','Disco Pulse','Pocket Beat','Night Train','Funk Circuit','Solid Eight','Metro Pop','Dry Machine','Syncopator','Straight Edge','Vintage Snap','Clap Circuit','Open Groove','Tape Rhythm','Final Fill']),('House',124,10,['Deep Floor','Garage Swing','Chicago Jack','Late Night','Vocal Pocket','Classic Club','Filter House','Shuffle Deck','Warehouse','Sunset Club','Bassline Jack','French Touch','After Hours','Micro House','Soul Floor','Peak Time']),('Techno',138,0,['Steel Pulse','Detroit Grid','Berlin Tunnel','Acid Relay','Minimal Loop','Concrete','Machine Room','Dark Drive','Dub Tech','Peak Pressure','Sub Circuit','Hard Signal','Motor City','Modular Tick','Rave Engine','Terminal']),('Electro',126,5,['Robot Funk','Broken Circuit','Neon Drive','808 Grid','Body Electric','Data Funk','Cyber Beat','Street Voltage','Binary Step','Future Funk','Arcade Pulse','Space Break','Analog Code','Chrome Rhythm','Servo Groove','Digital Edge']),('Industrial',145,0,['Foundry','Iron Press','Heavy Gear','Factory Floor','Rivet Beat','Broken Motor','Pressure Valve','Steel Hammer','Cold Metal','Dark Forge','Piston','Shock Relay','Mechanical','Noise Floor','Gear Shift','Reactor']),('Hip-Hop',88,20,['Boom Bap','Dusty Break','Golden Pocket','Lazy Swing','Sidewalk','Old School','Chopped Beat','Vinyl Crackle','Deep Pocket','Broken Jazz','Head Nod','West Coast','Half Time','Street Loop','Loose Drums','Late Session']),('Dub / Ambient',76,10,['Echo Space','Deep Dub','Slow Tide','Fog Pulse','Night Drift','Sub Echo','Cloud Machine','Sparse Signal','Tape Space','Quiet Orbit','Glass Drops','Low Current','Desert Air','Distant Beat','Driftwood','Blue Hour']),('Experimental',112,5,['Odd Circuit','Phase Grid','Fractured','Euclid Three','Euclid Five','Prime Pulse','Asymmetric','Cross Rhythm','Shift Matrix','Off Axis','Fractal Beat','Clock Drift','Broken Grid','Random Logic','Nested Cycle','Pattern Lab'])]
def make(g,i):
 style,base,sw,names=styles[g]; rng=random.Random(15000+g*16+i)
 tempo=max(40,min(300,base+(i%8-3)*2)); swing=min(45,sw+(i%4)*5)
 lengths=[16 if i<8 else 32 if i<14 else 64]*4
 data=bytearray(2560)
 for v,L in enumerate(lengths):
  def put(t,s,vel,accent=False):
   if 0<=s<L: data[(v*10+t)*64+s]=min(127,max(1,vel))|(128 if accent else 0)
  for s in range(L):
   x=s%16; bar=s//16; end=x>=12
   if g==0: kick=x in ([0,8,10] if i%3==0 else [0,4,8,12] if i%3==1 else [0,6,8]); sn=x in (4,12); hat=x%2==0; oh=x==14 and i%2==0
   elif g==1: kick=x%4==0; sn=x in (4,12); hat=x%2==0 or (v>=2 and x%4==3); oh=x%4==2
   elif g==2: kick=x%4==0; sn=x==12 or (i%2 and x==4); hat=x%2==0 or (v>=1 and x%4==3); oh=x in (2,10,14)
   elif g==3: kick=x in ([0,6,10] if i%2 else [0,3,8,11]); sn=x in (4,12); hat=x%2==0 or (x+i)%5==0; oh=x in (7,15)
   elif g==4: kick=x%4==0 or (i%3==0 and x in (3,11)); sn=x in (4,12); hat=x%3==0; oh=x==14
   elif g==5: kick=x in ([0,7,10] if i%2 else [0,5,8,11]); sn=x in (4,12) if i<12 else x==8; hat=x%2==0; oh=x==14 and i%2==0
   elif g==6: kick=x in ([0,10] if i%2 else [0,8]); sn=x==12 and (bar%2==0 or v>0); hat=x in (2,6,10,14) and (i%3!=0 or x!=6); oh=x==14 and v>0
   else: kick=(s*(3+i%4)+v)%L<(3+i%5) or x==0; sn=(s+i)%7==4; hat=(s*5+v)%11<5; oh=(s+i)%13==6
   if kick: put(0,s,110+rng.randrange(13),x==0)
   if sn: put(1,s,96+rng.randrange(23),x==12)
   if sn and (g in (1,2,4) or i%4==0): put(2,s,85+rng.randrange(20))
   if hat: put(3,s,55+rng.randrange(39),x%4==2)
   if oh: put(4,s,69+rng.randrange(23))
   if (s+i+v)% (7+i%4)==0 and (g!=6 or v>=2): put(8,s,48+rng.randrange(35))
   if (g in (3,4,7) or v>=2) and (s*3+i)%19==0: put(6,s,65+rng.randrange(35))
   if v==3 and end and (x+i)%3==0: put(5+(x%3),s,80+rng.randrange(30))
   if v>=1 and x==0 and (bar%2==0): put(9,s,77+rng.randrange(23))
   if v>=2 and x in (3,11) and i%2: put(0,s,80+rng.randrange(22))
  assert any(data[v*640:(v+1)*640])
 name=names[i].upper().encode('ascii'); assert len(name)<24
 p=struct.pack('<24sHHH4BBB',name,tempo,0,0,*lengths,swing,0)+data
 assert len(p)==2596
 return struct.pack('<IHHII',0x50544452,1,16,len(p),zlib.crc32(p)&0xffffffff)+p,names[i],tempo,swing,lengths[0],style
if __name__=='__main__':
 root=pathlib.Path(sys.argv[1]); out=root/'RTAL_DRUMTRONIQUE'/'PATTERNS';out.mkdir(parents=True,exist_ok=True)
 rows=['Slot;Name;Style;BPM;Swing;Steps (each variation)']; digests=set()
 for g in range(8):
  for i in range(16):
   n=g*16+i;p,name,bpm,sw,L,style=make(g,i);(out/f'P{n:03}.rtp').write_bytes(p);rows.append(f'{n:03};{name};{style};{bpm};{sw};{L}');digests.add(hashlib.sha256(p[16+36:]).digest())
 assert len(digests)==128
 (root/'PATTERN_INDEX.csv').write_text('\n'.join(rows)+'\n',encoding='utf-8')
 print('PASS: 128 unique pattern grids, 512 variations')
