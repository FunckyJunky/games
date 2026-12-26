/* how Glovia comes to the studio today, when day.json says "arrival": 5. (0-4 are the ready-made ways of the first week: the door that says "duw!",
 * a bike without brakes, the gull Admiraal, an umbrella in the storm, a cart full of fish.) The camera, the building, Harmen behind the glass, the fall into the
 * studio and the shaking are done by app.c. The world outside is 400 by 300, the ground is at y=EG, the door at x=DRX (24 wide, 45 high).
 * way_move(u,D,w): u = seconds since the action begins (it starts at about -0.9 and ends at D): set w->X, w->Y (her feet), show, flip (looks left), run (legs run),
 *   arm (0 hang, 1 up, 2 forward, 3 book, 5 on hips), sit, sway (-3..4 leaning), lift (pixels off the ground), fall (0..1 the door falls in), hit (0..1 a blow: the camera jumps).
 * way_back(u,w) / way_front(u,w): things behind / in front of her, drawn with xr(x,y,w,h,colour) in the world, wheel(x,y,angle,r); fish() and umbrella() take
 *   screen places: (X-ex_)*ez, (Y-ey_)*ez, scale ez.
 * way_land(x,y,w): what she still carries when she has fallen into the studio; screen places, x = her middle, y = top of her box, she is drawn twice her size; fr_(x,y,w,h,colour). */
static void way_move(float u,float D,Way*w){(void)u;(void)D;(void)w;}
static void way_back(float u,Way*w){(void)u;(void)w;}
static void way_front(float u,Way*w){(void)u;(void)w;}
static void way_land(int x,int y,float w){(void)x;(void)y;(void)w;}
