"""One groove per kit, written for this plugin. A bar is 16 steps:  X hard  x normal  o softer  - quiet  g ghost  . nothing
   Drunk, not sloppy: every drum has its own clock. The snare comes early, the kick falls in late, the hats walk almost straight.
   The shifts (FEEL) are parts of a step and the same in every round, that is what turns a mistake into a groove.
   SAG comes on top when it is played."""
V={'X':.94,'x':.78,'o':.60,'-':.38,'g':.09}
LANE={'rim':'snare','h_t':'hat','h_l':'hat','h_h':'hat','h_f':'hat','ride':'hat','t14':'tom','t15':'tom','t18':'tom','crash':'kick','china':'kick'}
G={
 # head nodder: the hats stay sober, everybody else has had a few
 'DRY':dict(bpm=88,bars=[
   dict(crash='x...............',kick='X......x..x.....',snare='....X..g....X...',h_t='..o.x.o.x.o.x.o.'),
   dict(kick='X.o....x..X....o',snare='....X....g..X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X......x..x.....',snare='....X..g....X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X.o....x..X.....',snare='....X....g..X..g',h_t='x.o.x.o.x.o.x...',h_h='..............o.'),
   dict(kick='X......x..x.....',snare='....X..g....X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X.o....x..X....o',snare='....X....g..X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X......x..x.....',snare='....X..g....X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X.o....x..x.....',snare='....X....g..X.xx',h_t='x.o.x.o.x.o.x...')],
   feel=dict(kick={0:.05,2:.14,7:.30,10:.17,15:.34,18:.12,23:.26,26:.21,31:.36},snare={4:-.17,12:-.12,20:-.19,28:-.13},ghost=.14,hat={2:.03,6:.05,10:.02,14:.06})),
 # slow and plain, the big room does the rest; here the hats limp and the kick drags behind them
 'HALL':dict(bpm=76,bars=[
   dict(crash='X...............',kick='X.....x..x......',snare='....X.......X...',h_t='....x.o.x.o.x.o.'),
   dict(kick='X..x....x.x.....',snare='....X.......X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X.....x..x......',snare='....X.......X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X..x....x.x.....',snare='....X.......X...',h_t='x.o.x.o.x.o.x...',h_h='..............o.'),
   dict(kick='X.....x..x......',snare='....X.......X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X..x....x.x.....',snare='....X.......X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X.....x..x......',snare='....X.......X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X..x....x.x.....',snare='....X...........',h_t='x.o.x.o.x.......',t14='..........x.x...',t18='..............X.')],
   feel=dict(kick={0:.04,6:.20,9:.30,19:.28,24:.08,26:.24},snare={4:-.15,12:-.10,20:-.16,28:-.11},ghost=.12,hat={2:.12,6:.15,10:.12,14:.17},tom={10:.10,12:.05,14:.16})),
 # the drunkest one: ghosts under everything, the kick nearly falls over before it lands
 'DARK':dict(bpm=78,bars=[
   dict(kick='X......o..x.....',snare='....X..g.g..X...',h_t='x.o.x.o.x.o.x.o.'),
   dict(kick='X..x......x..o..',snare='....X..g....X.g.',h_t='x.o.x.o.x.o.x...',h_h='..............o.'),
   dict(kick='X......o..x.....',snare='....X..g.g..X...',ride='x.o.x.o.x.o.x.o.',h_f='....x.......x...'),
   dict(kick='X..x......x.....',snare='....X..g..g.X...',ride='x.o.x.o.x.o.....',h_f='....x.......x...',t18='.............oxX')],
   feel=dict(kick={0:.06,7:.30,10:.20,19:.27,26:.22,29:.31},snare={4:-.20,12:-.13,20:-.21,28:-.15},ghost=.18,hat={2:.06,6:.10,10:.05,14:.11},tom={29:.24,30:.12,31:.20})),
 # stomp with one glass too many
 'HARD':dict(bpm=94,bars=[
   dict(crash='X...............',kick='X.X.......X.x...',rim='....X.......X...',h_l='....x...x...x...'),
   dict(kick='X.X...x...X.....',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X.X.......X.x...',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X.X...x.........',rim='....X...........',snare='........x.xxX...',h_l='x...x...........',t14='.............x..',t18='..............X.'),
   dict(china='X...............',kick='X.X.......X.x...',rim='....X.......X...',h_l='....x...x...x...'),
   dict(kick='X.X...x...X.....',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X.X.......X.x..x',rim='....X.......X...',h_l='x...x...x...x...'),
   dict(kick='X...x...X...x...',snare='..xX..xX........',t14='........xx......',t15='..........xx....',t18='............XxXX')],
   feel=dict(kick={0:.03,2:.18,10:.20,12:.06,15:.28,18:.16,22:.22,26:.18},snare={4:-.14,12:-.10,20:-.15,28:-.11},ghost=.10,hat={},tom={k:(.16 if k%2 else .04) for k in range(32)})),
 # quick wrist: the right hand never stops and never swings, the kick does
 'SNAP':dict(bpm=98,bars=[
   dict(kick='X..x......x.....',snare='....X.g..g..X..g',h_t='x-o-x-o-x-o-x-o-'),
   dict(kick='x.x....x..x.....',snare='....X....g.gX...',h_t='x-o-x-o-x-o-x-..',h_h='..............o.'),
   dict(kick='X..x......x..x..',snare='....X.g..g..X...',h_t='x-o-x-o-x-o-x-o-'),
   dict(kick='x.x....x..x.....',snare='....X....x..X.xx',h_t='x-o-x-o-x-o-x...')],
   feel=dict(kick={0:.05,3:.32,10:.16,13:.30,18:.13,23:.28,26:.20},snare={4:-.18,12:-.12,20:-.18,28:-.14},ghost=.14,hat={i:(.05 if i%2 else 0) for i in range(16)}))}
def groove(n,drunk=1.):                              # -> events [seconds, drum, velocity], length, bpm;  drunk 0 = everybody on the grid
    g=G[n]; s=60/g['bpm']/4; ev=[]; F=g['feel']; T=len(g['bars'])*16
    for b,bar in enumerate(g['bars']):
        for k,p in bar.items():
            assert len(p)==16,(n,b,k,len(p)); o=LANE.get(k,k)
            for i,c in enumerate(p):
                if c=='.': continue
                f=F.get(o,{}); q=F['ghost'] if c=='g' else f.get((b%2)*16+i,f.get(i,(.2 if i%2 and o!='hat' else 0)))
                ev.append([round(max(0,b*16+i+drunk*q)*s,4),k,V[c]])
    return sorted(ev),T*s,g['bpm']
