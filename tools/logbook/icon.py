# the icon of the logbook: a cloth book with a ribbon and one beacon on the sea. python3 tools/logbook/icon.py
import cairocffi as c, math, os
O=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../public/logbook/')
def draw(n):
    s=c.ImageSurface(c.FORMAT_RGB24,n,n);x=c.Context(s);x.scale(n/512,n/512)
    x.set_source_rgb(.055,.133,.188);x.paint()
    x.set_source_rgb(.93,.96,.95);x.rectangle(128,96,276,336);x.fill()
    x.set_source_rgb(.76,.84,.86);[x.rectangle(396-i*0,100+i*8,8,3) or x.fill() for i in range(41)]
    g=c.LinearGradient(0,84,0,420);g.add_color_stop_rgb(0,.13,.32,.41);g.add_color_stop_rgb(1,.06,.17,.25);x.set_source(g);x.rectangle(112,84,276,336);x.fill()
    x.set_source_rgb(.04,.12,.18);x.rectangle(112,84,26,336);x.fill()
    r=c.RadialGradient(264,214,0,264,214,120);r.add_color_stop_rgba(0,1,.86,.5,.95);r.add_color_stop_rgba(.25,1,.8,.4,.35);r.add_color_stop_rgba(1,1,.8,.4,0);x.set_source(r);x.rectangle(138,90,250,250);x.fill()
    x.set_source_rgb(1,.97,.86);x.arc(264,214,20,0,7);x.fill()
    for i in range(7):
        w=30+i*13;x.set_source_rgba(1,.83,.45,.85-i*.11);x.rectangle(264-w/2+(6 if i%2 else -6),282+i*17,w,6);x.fill()
    x.set_source_rgb(.72,.26,.235);x.move_to(330,84);x.line_to(362,84);x.line_to(362,190);x.line_to(346,172);x.line_to(330,190);x.close_path();x.fill()
    s.write_to_png(O+f'icon-{n}.png')
for n in(180,192,512):draw(n)
