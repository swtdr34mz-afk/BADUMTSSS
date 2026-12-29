"""One groove per kit, written for this plugin. A bar is 16 steps:  X hard  x normal  o softer  - quiet  g ghost  . nothing
   The timing is straight (or swung) on paper; the lazy hand comes from SAG when it is played."""
import json,os
V={'X':.94,'x':.78,'o':.60,'-':.38,'g':.09}
HERE=os.path.dirname(os.path.abspath(__file__))
G={
 # slow half time, one big stroke in the middle of the bar, lots of air for the room
 'HALL':dict(bpm=70,swing=.5,bars=[
   dict(crash='X...............',kick='X.....o.........',snare='........X.......',h_l='....x.-.x.-.x.-.'),
   dict(kick='X..o......x...o.',snare='........X......g',h_l='x.-.x.-.x.-.x...',h_h='..............x.'),
   dict(kick='X.....x....o....',snare='........X.......',h_l='x.-.x.-.x.-.x.-.'),
   dict(kick='X.........x.....',snare='........X..g....',h_l='x.-.x.-.x.......',t14='............X...',t15='.............x..',t18='..............XX')]),
 # behind the beat, swung sixteenths, ghosts under everything
 'DARK':dict(bpm=78,swing=.60,bars=[
   dict(kick='X......o..x.....',snare='....X..g.g..X...',h_t='x.o.x.o.x.o.x.o.',h_f='................'),
   dict(kick='X..x......x..o..',snare='....X..g....X.g.',h_t='x.o.x.o.x.o.x...',h_h='..............o.'),
   dict(kick='X......o..x.....',snare='....X..g.g..X...',ride='x.o.x.o.x.o.x.o.',h_f='....x.......x...'),
   dict(kick='X..x..x...x.....',snare='....X..g..g.X...',ride='x.o.x.o.x.o.....',h_f='....x.......x...',t18='.............oxX')]),
 # stomp: both feet on the floor
 'HARD':dict(bpm=112,swing=.5,bars=[
   dict(crash='X...............',kick='X.X.......X.x...',rim='....X.......X...',h_l='....x...x...x...'),
   dict(kick='X.X...x...X.....',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X.X.......X.x...',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X.X...x.........',rim='....X...........',snare='........x.xxX...',h_l='x...x...........',t14='.............x..',t18='..............X.'),
   dict(china='X...............',kick='X.X.......X.x...',rim='....X.......X...',h_l='....x...x...x...'),
   dict(kick='X.X...x...X.....',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X.X.......X.x..x',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X...x...X...x...',snare='..xX..xX........',h_l='................',t14='........xx......',t15='..........xx....',t18='............XxXX')]),
 # quick wrist, right hand never stops
 'SNAP':dict(bpm=104,swing=.54,bars=[
   dict(kick='X..x......x.....',snare='....X.g..g..X..g',h_t='x-o-x-o-x-o-x-o-'),
   dict(kick='x.x....x..x.....',snare='....X....g.gX...',h_t='x-o-x-o-x-o-x-..',h_h='..............o.'),
   dict(kick='X..x......x..x..',snare='....X.g..g..X...',h_t='x-o-x-o-x-o-x-o-'),
   dict(kick='x.x....x..x.....',snare='....X....x..X.xx',h_t='x-o-x-o-x-o-x...')])}
def groove(n):                                       # -> events [seconds, drum, velocity], length, bpm
    if n=='DRY':
        t0=10.45; ev=json.load(open(os.path.join(HERE,'demo.json'))); L=8*4*60/92; return [[round(t-t0,4),k,round(v,2)] for t,k,v in ev if t>10.3 and t-t0<L-.002],L,92
    g=G[n]; s=60/g['bpm']/4; ev=[]
    for b,bar in enumerate(g['bars']):
        for k,p in bar.items():
            assert len(p)==16,(n,b,k,len(p))
            for i,c in enumerate(p):
                if c!='.': ev.append([round((b*16+i+(2*g['swing']-1 if i%2 else 0))*s,4),k,V[c]])
    return sorted(ev),len(g['bars'])*16*s,g['bpm']
