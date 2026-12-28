// Animals, bow and arrows. Included by main.cpp after upload().
#pragma once
#include <string>
#include <fstream>
void startAudio();
void stopAudio();
void playSound(int id);   // 0 step, 1 bow, 2 hit

static std::vector<V> trees;

static float rnd(float a, float b) { return a + (b-a)*(std::rand()%1000)/1000.0f; }

// Box from a center and three half-size axis vectors
static void box(V c, V x, V y, V z, V col) {
    V p[8];
    for (int i=0; i<8; ++i)
        p[i] = c + x*(i&1 ? 1.f : -1.f) + y*(i&2 ? 1.f : -1.f) + z*(i&4 ? 1.f : -1.f);
    static const int q[6][4] = {{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
    for (auto& f : q) { tri(p[f[0]],p[f[1]],p[f[2]],col); tri(p[f[0]],p[f[2]],p[f[3]],col); }
}

// Rounded shape (ellipsoid) from a center and three radius vectors
static void ball(V c, V x, V y, V z, V col) {
    auto at = [&](int i, int j) {
        float lat = -1.5708f + i*3.14159f/6, lon = j*6.2832f/10;
        return c + x*(std::cos(lat)*std::cos(lon)) + y*std::sin(lat) + z*(std::cos(lat)*std::sin(lon));
    };
    for (int i=0; i<6; ++i) for (int j=0; j<10; ++j) {
        tri(at(i,j), at(i,j+1), at(i+1,j+1), col);
        tri(at(i,j), at(i+1,j+1), at(i+1,j), col);
    }
}

enum Kind { Rabbit, Moose, Bear };
struct Animal { Kind kind; V pos; float dir, phase, timer, scared, down; int hp; };
struct Arrow { V pos, vel; float life; bool stuck; };

static void spawn(Animal& a, float px, float pz) {
    float x, z, h;
    do { x = rnd(-85,85); z = rnd(-85,85); h = height(x,z); }
    while (h < .8f || h > 7 || std::hypot(x-px, z-pz) < 15 || std::hypot(x-5, z-45) < 22);
    a.pos = {x,h,z}; a.dir = rnd(0,6.28f); a.phase = a.timer = a.scared = a.down = 0;
    a.hp = a.kind == Rabbit ? 1 : a.kind == Moose ? 3 : 4;
}

// Tapered six-sided tube between two points (necks, legs, ears)
static void limb(V a, V b, float ra, float rb, V col) {
    V d = norm(b + a*-1.f);
    V u = norm(cross(d, std::fabs(d.y) > .9f ? V{1,0,0} : V{0,1,0})), w = cross(d,u);
    for (int i=0; i<6; ++i) {
        float p = i*6.2832f/6, q = (i+1)*6.2832f/6;
        V m = u*std::cos(p) + w*std::sin(p), n = u*std::cos(q) + w*std::sin(q);
        tri(a+m*ra, a+n*ra, b+n*rb, col);
        tri(a+m*ra, b+n*rb, b+m*rb, col);
    }
}

static void drawAnimal(const Animal& a) {
    V F = {std::cos(a.dir),0,std::sin(a.dir)}, S = {-F.z,0,F.x}, U = {0,1,0};
    V base = a.pos;
    bool r = a.kind == Rabbit, m = a.kind == Moose;
    if (a.down > 0) { U = S; S = {0,-1,0}; base.y += r ? .16f : m ? .42f : .52f; }
    else if (r) base.y += std::fabs(std::sin(a.phase))*.25f;
    auto P = [&](float f, float y, float z) { return base + F*f + U*y + S*z; };
    auto oval = [&](float f, float y, float z, float rf, float ry, float rz, V col) {
        ball(P(f,y,z), F*rf, U*ry, S*rz, col);
    };
    auto dot3 = [&](float f, float y, float z, float n, V col) { box(P(f,y,z), F*n, U*n, S*n, col); };
    V black = {.04f,.03f,.03f};
    auto legs = [&](float front, float back, float side, float hip, float r1, float r2, V col, V foot) {
        for (float z : {-1.f,1.f}) for (float e : {-1.f,1.f}) {
            float ph = a.phase + (e*z > 0 ? 0 : 3.14f), f = e > 0 ? front : back;
            V top = P(f, hip, z*side);
            V end = P(f + std::sin(ph)*hip*.22f, r2 + std::max(0.f, std::cos(ph))*hip*.12f, z*side);
            V knee = (top + end)*.5f + F*(e*hip*.07f);
            limb(top, knee, r1, r2*1.15f, col);
            limb(knee, end, r2*1.15f, r2*.8f, col*.85f);
            box(end + F*(r2*.5f), F*(r2*1.3f), U*(r2*.7f), S*r2, foot);
        }
    };
    if (r) {
        V fur = {.62f,.52f,.42f}, pale = {.90f,.86f,.80f}, pink = {.85f,.55f,.55f};
        oval(-.10f,.28f,0, .22f,.20f,.17f, fur);
        oval(.10f,.25f,0, .17f,.15f,.13f, fur);
        oval(.04f,.19f,0, .20f,.10f,.12f, pale);
        oval(.27f,.43f,0, .13f,.12f,.11f, fur);
        oval(.36f,.39f,0, .07f,.06f,.07f, pale);
        dot3(.43f,.40f,0, .016f, pink);
        oval(-.32f,.31f,0, .08f,.08f,.08f, {.97f,.97f,.95f});
        for (float z : {-1.f,1.f}) {
            limb(P(.25f,.52f,z*.05f), P(.15f,.86f,z*.10f), .045f, .018f, fur);
            limb(P(.27f,.54f,z*.05f), P(.18f,.80f,z*.095f), .022f, .008f, pink);
            dot3(.33f,.46f,z*.09f, .022f, black);
        }
        legs(.17f,-.14f,.09f,.2f,.06f,.03f, fur, pale);
    } else if (m) {
        V fur = {.30f,.19f,.12f}, dark = {.18f,.12f,.09f}, bone = {.80f,.70f,.52f};
        oval(.45f,1.66f,0, .62f,.56f,.42f, fur);
        oval(-.55f,1.54f,0, .60f,.47f,.38f, fur);
        oval(0,1.48f,0, .75f,.44f,.39f, fur*.92f);
        limb(P(.75f,1.75f,0), P(1.35f,2.15f,0), .34f, .19f, fur);
        oval(1.45f,2.16f,0, .30f,.22f,.18f, fur);
        limb(P(1.55f,2.14f,0), P(1.98f,1.83f,0), .17f, .13f, dark);
        oval(1.98f,1.82f,0, .15f,.13f,.15f, dark);
        limb(P(1.35f,1.98f,0), P(1.33f,1.58f,0), .09f, .02f, dark);       // beard
        limb(P(-1.05f,1.7f,0), P(-1.2f,1.5f,0), .08f, .03f, dark);
        for (float z : {-1.f,1.f}) {
            limb(P(1.33f,2.3f,z*.14f), P(1.2f,2.52f,z*.30f), .08f, .02f, fur);
            dot3(1.66f,2.22f,z*.15f, .028f, black);
            limb(P(1.42f,2.34f,z*.1f), P(1.3f,2.55f,z*.55f), .055f, .045f, bone);
            oval(1.25f,2.62f,z*.80f, .30f,.07f,.32f, bone);
            for (int i=0; i<4; ++i)
                limb(P(1.45f-i*.15f,2.62f,z*(.9f+i*.04f)), P(1.55f-i*.2f,2.92f,z*(1.02f+i*.05f)), .04f, .01f, bone);
        }
        legs(.68f,-.72f,.26f,1.4f,.17f,.065f, fur*.9f, black);
    } else {
        V fur = {.24f,.14f,.08f}, tan = {.55f,.38f,.22f};
        oval(.40f,1.02f,0, .64f,.58f,.53f, fur);
        oval(.32f,1.40f,0, .42f,.30f,.38f, fur);                          // shoulder hump
        oval(-.50f,.97f,0, .63f,.56f,.53f, fur);
        oval(-.05f,.92f,0, .70f,.50f,.50f, fur*.92f);
        limb(P(.75f,1.15f,0), P(1.18f,1.22f,0), .40f, .29f, fur);
        oval(1.28f,1.23f,0, .34f,.30f,.31f, fur);
        limb(P(1.45f,1.17f,0), P(1.78f,1.08f,0), .17f, .11f, tan);
        oval(1.79f,1.10f,0, .08f,.07f,.09f, black);
        oval(-1.1f,1.1f,0, .12f,.11f,.11f, fur);
        for (float z : {-1.f,1.f}) {
            oval(1.18f,1.53f,z*.22f, .07f,.12f,.11f, fur);
            dot3(1.55f,1.33f,z*.15f, .03f, black);
        }
        legs(.62f,-.62f,.34f,.9f,.26f,.14f, fur*.9f, fur*.6f);
    }
}

// A seagull circling overhead; wings flap and glide
static void drawGull(int i, float t) {
    float R = 14.0f + (i*7)%23, ang = t*(.22f + (i%4)*.04f) + i*1.7f;
    V pos = {std::cos(ang)*R + (i%3-1)*18.f, 16.0f + (i*5)%11 + std::sin(t*.7f+i), std::sin(ang)*R + (i%5-2)*9.f};
    V F = {-std::sin(ang),0,std::cos(ang)}, S = {-F.z,0,F.x}, U = {0,1,0};
    V white = {.97f,.97f,.98f}, grey = {.62f,.65f,.70f}, black = {.08f,.08f,.09f};
    ball(pos, F*.42f, U*.13f, S*.13f, white);
    ball(pos + F*.42f + U*.07f, F*.13f, U*.10f, S*.10f, white);
    limb(pos + F*.52f + U*.06f, pos + F*.70f + U*.02f, .035f, .008f, {.95f,.70f,.10f});
    tri(pos + F*-.35f, pos + F*-.68f + S*.17f, pos + F*-.68f + S*-.17f, white);
    float flap = std::sin(t*6 + i*2) * (std::sin(t*.5f+i) > 0 ? 1.f : .15f);
    for (float z : {-1.f,1.f}) {
        V r1 = pos + F*.18f, r2 = pos + F*-.14f;
        V e1 = pos + F*.14f + S*(z*.62f) + U*(flap*.28f), e2 = e1 + F*-.30f;
        V tip = pos + F*-.12f + S*(z*1.25f) + U*(flap*.55f);
        tri(r1, e1, e2, grey); tri(r1, e2, r2, grey);
        V mid1 = (e1 + tip)*.5f, mid2 = (e2 + tip)*.5f;
        tri(e1, mid1, mid2, grey); tri(e1, mid2, e2, grey);
        tri(mid1, tip, mid2, black);
    }
}

// Home: the same rectangles are used for drawing and for collision
struct Wall { float x0, x1, z0, z1; };
static const Wall walls[] = {
    {1,9,36.9f,37.1f}, {.9f,1.1f,37,43}, {8.9f,9.1f,37,43}, {1,4.2f,42.9f,43.1f}, {5.8f,9,42.9f,43.1f},   // house
    {-5,15,34.9f,35.1f}, {-5.1f,-4.9f,35,55}, {14.9f,15.1f,35,55}, {-5,3.2f,54.9f,55.1f}, {6.8f,15,54.9f,55.1f}};  // fence

static bool hits(const Wall& w, float x, float z) {
    return x > w.x0-.35f && x < w.x1+.35f && z > w.z0-.35f && z < w.z1+.35f;
}
static void block(float x0, float x1, float y0, float y1, float z0, float z1, V col) {
    box({(x0+x1)/2, (y0+y1)/2, (z0+z1)/2}, {(x1-x0)/2,0,0}, {0,(y1-y0)/2,0}, {0,0,(z1-z0)/2}, col);
}
static void drawHome(float gate) {
    V plaster = {.90f,.80f,.62f}, timber = {.42f,.25f,.13f}, roof = {.62f,.20f,.14f}, glass = {1,.82f,.35f};
    for (int i=0; i<5; ++i) block(walls[i].x0, walls[i].x1, 3, 6, walls[i].z0, walls[i].z1, plaster);
    block(4.2f,5.8f, 5.4f,6, 42.9f,43.1f, plaster);                       // above the door
    block(1,9, 2.9f,3.04f, 37,43, timber*1.3f);                           // floor
    for (float x : {1.f,4.2f,5.8f,9.f}) block(x-.14f,x+.14f, 3,6, 42.85f,43.16f, timber);
    for (float x : {2.6f,7.4f}) {                                         // windows
        block(x-.7f,x+.7f, 4,5.2f, 43.08f,43.13f, timber);
        block(x-.58f,x+.58f, 4.1f,5.1f, 43.1f,43.16f, glass);
    }
    for (float z : {36.4f,43.6f}) {
        V a = {.5f,6,z}, b = {9.5f,6,z}, c = {9.5f,8.3f,40}, d = {.5f,8.3f,40};
        tri(a,b,c,roof); tri(a,c,d,roof);
    }
    for (float x : {1.f,9.f}) tri({x,6,36.6f}, {x,6,43.4f}, {x,8.2f,40}, plaster*.92f);
    block(7,7.8f, 6.5f,9, 38,38.8f, {.45f,.42f,.40f});                    // chimney
    for (int i=5; i<10; ++i) {                                            // fence posts and rails
        const Wall& w = walls[i];
        bool alongX = w.x1-w.x0 > w.z1-w.z0;
        float len = alongX ? w.x1-w.x0 : w.z1-w.z0;
        int n = int(std::ceil(len/1.6f));
        for (int j=0; j<=n; ++j) {
            float x = alongX ? w.x0 + len*j/n : (w.x0+w.x1)/2, z = alongX ? (w.z0+w.z1)/2 : w.z0 + len*j/n;
            block(x-.11f,x+.11f, 2.8f,4.35f, z-.11f,z+.11f, timber);
        }
        for (float y : {3.45f,3.95f}) block(w.x0,w.x1, y,y+.14f, w.z0+.04f,w.z1-.04f, timber*1.35f);
    }
    for (float side : {-1.f,1.f}) {                                       // swinging gate leaves
        V hinge = {side < 0 ? 3.2f : 6.8f, 3, 55};
        V dir = {-side*std::cos(gate*1.5f), 0, std::sin(gate*1.5f)}, thick = {-dir.z*.04f, 0, dir.x*.04f};
        for (int i=0; i<5; ++i)
            box(hinge + dir*(.2f + i*.36f) + V{0,.7f,0}, dir*.14f, {0,.6f,0}, thick, timber*1.5f);
        for (float y : {.4f,1.05f})
            box(hinge + dir*.9f + V{0,y,0}, dir*.9f, {0,.07f,0}, thick*2, timber);
    }
}

struct Wild {
    float gate = 0;
    std::vector<Animal> animals;
    std::vector<Arrow> arrows;
    float draw_ = 0;
    int meat[4] = {0,0,0,0};               // rabbit, moose, bear, fish
    int weapon = 0, cast = 0;              // weapon: 0 bow, 1 rod. cast: 0 idle, 1 flying, 2 waiting, 3 bite
    float dockX = 5, dockZ = 40, wait = 0, leap = 0;
    bool wasDown = false;
    V bobber{}, bobVel{};
    bool changed = true;
    float clock = 0;
    GLuint vbo = 0;
    Mesh mesh{};

    void init(float px, float pz) {
        for (int i=0; i<26; ++i) {
            Animal a{}; a.kind = i < 14 ? Rabbit : i < 21 ? Moose : Bear;
            spawn(a, px, pz); animals.push_back(a);
        }
        std::ifstream in("inventory.txt");
        for (int& n : meat) if (!(in >> n)) n = 0;
        dockZ = 103;                                   // find the outer shore
        while (dockZ > 0 && height(dockX, dockZ) < .8f) dockZ -= .25f;
        mesh = upload();
        GLint id; glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &id); vbo = id;
    }
    // Meat storage, top left: one slot per animal with a meat icon and a count
    static void rect(int x, int y, int w, int h, V c) {
        glClearColor(c.x, c.y, c.z, 1);
        glScissor(x, y, w, h);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    void hud(int width, int height) {
        if (weapon == 1 && cast == 3) {                      // bite alert: click now
            rect(width/2-4, height/2+28, 8, 30, {1,.9f,.1f});
            rect(width/2-4, height/2+16, 8, 8, {1,.9f,.1f});
        }
        static const char* fishIcon[10] = {
            "............", "....MMMM....", "..MMLLMMM..M", ".MMLMMMMMM.M", "MEMMMMMMMMMM",
            "MMMMMMMMMMMM", ".MMMMMMMMM.M", "..MMMMMMM..M", "....MMMM....", "............"};
        static const char* icon[10] = {
            "....MMMM....", "..MMMMMMMM..", ".MMLLLMMMMM.", ".MLLMMMMMMM.", ".MMMMMMMMM..",
            "..MMMMMMM...", "...MMMMB....", ".......BB...", "........BBB.", "........B.B."};
        static const char* digit[10] = {
            "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
            "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111"};
        const V meatCol[4] = {{.93f,.55f,.55f},{.72f,.27f,.20f},{.52f,.08f,.10f},{.40f,.65f,.88f}};
        for (int k=0; k<4; ++k) {
            int x = 12 + k*112, y = height - 60;
            rect(x, y, 104, 48, {.85f,.62f,.32f});           // frame
            rect(x+3, y+3, 98, 42, {.16f,.11f,.09f});        // slot
            for (int row=0; row<10; ++row) for (int c=0; c<12; ++c) {
                char p = (k == 3 ? fishIcon : icon)[row][c];
                if (p != '.') rect(x+8 + c*3, y+36 - row*3, 3, 3,
                    p == 'M' ? meatCol[k] : p == 'E' ? V{.05f,.05f,.08f} : p == 'L' ? V{1,.80f,.74f} : V{.96f,.93f,.84f});
            }
            int n = std::min(meat[k], 999);
            std::string text = std::to_string(n);
            for (int d=0; d<(int)text.size(); ++d)
                for (int i=0; i<15; ++i)
                    if (digit[text[d]-'0'][i] == '1')
                        rect(x+52 + d*15 + (i%3)*4, y+30 - (i/3)*4, 4, 4, {1,1,1});
        }
    }
    void save() {
        std::ofstream out("inventory.txt");
        for (int n : meat) out << n << ' ';
        changed = true;
    }
    bool onDock(float x, float z) { return std::fabs(x-dockX) < 1.4f && z >= dockZ && z <= dockZ+18; }
    float ground(float x, float z) { return onDock(x,z) ? std::max(height(x,z), .8f) : height(x,z); }

    void fish(bool click, float dt, V eye, V fwd, V tip) {
        float t = float(glfwGetTime());
        if (click) {
            if (cast == 0) {                                   // throw the line
                cast = 1; bobber = tip; bobVel = fwd*11.f + V{0,3,0}; playSound(1);
            } else {
                if (cast == 3) { ++meat[3]; save(); leap = 1; playSound(0); }
                cast = 0;                                      // reel in
            }
        }
        if (cast == 1) {
            bobVel.y -= 9.8f*dt;
            bobber = bobber + bobVel*dt;
            if (onDock(bobber.x,bobber.z) && bobber.y < .8f) cast = 0;
            else if (bobber.y < std::max(height(bobber.x,bobber.z), 0.f)) {
                if (height(bobber.x,bobber.z) > -.3f) cast = 0;        // missed the water
                else { cast = 2; wait = rnd(3,8); playSound(0); }
            }
        } else if (cast > 1) {
            float x = bobber.x, z = bobber.z;                  // ride the same waves as the sea
            bobber.y = .22f*std::sin(x*.35f + t*1.4f) + .18f*std::sin(z*.43f + x*.1f + t*1.1f) + .05f;
            if ((wait -= dt) <= 0) {
                if (cast == 2) { cast = 3; wait = 1.5f; playSound(2); }
                else { cast = 2; wait = rnd(3,8); }            // it got away
            }
            if (cast == 3) bobber.y -= .14f + .06f*std::sin(t*25);
        }
        if (cast && std::hypot(bobber.x-eye.x, bobber.z-eye.z) > 25) cast = 0;
    }
    bool blocked(float x, float z) {
        for (const Wall& w : walls) if (hits(w,x,z)) return true;
        if (gate < .7f && hits({3.2f,6.8f,54.9f,55.1f}, x, z)) return true;
        for (V t : trees) if (std::hypot(x-t.x, z-t.z) < .6f) return true;
        return false;
    }
    void update(GLFWwindow* win, float dt, V eye, V fwd, V right, V up) {
        if (glfwGetKey(win, GLFW_KEY_1) == GLFW_PRESS) { weapon = 0; cast = 0; }
        if (glfwGetKey(win, GLFW_KEY_2) == GLFW_PRESS) { weapon = 1; draw_ = 0; }
        bool down = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        bool click = down && !wasDown;
        wasDown = down;
        V rodTip = eye + fwd*1.5f + right*.35f + up*.2f;
        if (weapon == 1) fish(click, dt, eye, fwd, rodTip);
        // Bow: hold the left button to draw, release to shoot
        if (weapon == 0 && down)
            draw_ = std::min(1.0f, draw_ + dt*1.3f);
        else {
            if (draw_ > .2f) {
                arrows.push_back({eye + fwd*.5f, fwd*(15 + 30*draw_), 8, false});
                playSound(1);
            }
            draw_ = 0;
        }
        for (auto& a : animals) {
            if (a.down > 0) { if ((a.down -= dt) <= 0) spawn(a, eye.x, eye.z); continue; }
            float dx = a.pos.x - eye.x, dz = a.pos.z - eye.z;
            if (std::hypot(dx,dz) < (a.kind == Rabbit ? 9.f : 7.f)) a.scared = 3;
            a.scared -= dt; a.timer -= dt;
            if (a.scared > 0) a.dir = std::atan2(dz,dx);
            else if (a.timer <= 0) { a.timer = rnd(2,6); a.dir += rnd(-1.5f,1.5f); }
            bool resting = a.scared <= 0 && a.timer < 1.5f;
            float speed = resting ? 0 : a.scared > 0 ? (a.kind == Bear ? 3.5f : 5.5f) : 1.2f;
            float x = a.pos.x + std::cos(a.dir)*speed*dt, z = a.pos.z + std::sin(a.dir)*speed*dt;
            float h = height(x,z);
            if (h > .5f && h < 8 && std::hypot(x-5, z-45) > 17 && !blocked(x,z)) a.pos = {x,h,z};
            else { a.dir += 2.0f; a.scared = 0; a.timer = 3; }
            a.phase += speed*dt*(a.kind == Rabbit ? 2.5f : 3.0f);
        }
        for (auto& p : arrows) {
            p.life -= dt;
            for (int i=0; i<4 && !p.stuck; ++i) {
                p.vel.y -= 9.8f*dt/4;
                p.pos = p.pos + p.vel*(dt/4);
                if (p.pos.y < height(p.pos.x,p.pos.z)) p.stuck = true;
                for (auto& a : animals) {
                    float r = a.kind == Rabbit ? .5f : 1.2f, cy = a.kind == Rabbit ? .35f : a.kind == Moose ? 1.6f : 1.1f;
                    V d = p.pos + (a.pos + V{0,cy,0})*-1.f;
                    if (a.down > 0 || dot(d,d) > r*r) continue;
                    playSound(2); p.life = 0; p.stuck = true; a.scared = 6;
                    if (--a.hp <= 0) {
                        a.down = 5;
                        ++meat[a.kind];                      // one piece per kill
                        save();
                        changed = true;
                    }
                    break;
                }
            }
        }
        arrows.erase(std::remove_if(arrows.begin(), arrows.end(),
                     [](const Arrow& p) { return p.life <= 0; }), arrows.end());
        if (changed) {
            changed = false;
            std::string t = "Ember Isle | Meat - rabbit: " + std::to_string(meat[0])
                + "  moose: " + std::to_string(meat[1]) + "  bear: " + std::to_string(meat[2])
                + " | Fish: " + std::to_string(meat[3]) + " | 1: bow  2: rod";
            glfwSetWindowTitle(win, t.c_str());
        }
        clock += dt;
        for (int i=0; i<12; ++i) drawGull(i, clock);
        // Build this frame's moving geometry
        for (auto& a : animals)                                  // skip distant ones
            if (std::hypot(a.pos.x-eye.x, a.pos.z-eye.z) < 100) drawAnimal(a);
        V wood = {.45f,.28f,.14f}, tip = {.75f,.76f,.8f};
        auto arrow = [&](V pos, V dir) {
            V s = norm(cross(dir, {0,1,0.001f})), u = cross(s,dir);
            box(pos, dir*.35f, u*.008f, s*.008f, wood);
            box(pos + dir*.37f, dir*.04f, u*.025f, s*.025f, tip);
        };
        for (auto& p : arrows) arrow(p.pos, norm(p.vel));
        if (weapon == 0) {
            V hand = eye + fwd*.8f + right*.22f + up*-.18f;
            for (float s : {-1.f,1.f})
                box(hand + up*(s*.16f) + fwd*-.03f, fwd*.012f, up*.16f + fwd*(-s*.05f), right*.012f, wood);
            arrow(hand + fwd*(-.2f*draw_) + right*-.02f, fwd);
        } else {
            V grip = eye + fwd*.5f + right*.28f + up*-.34f;
            limb(grip, rodTip, .018f, .006f, wood);
            if (cast) {
                limb(rodTip, bobber, .004f, .004f, {.9f,.9f,.95f});
                ball(bobber, {.09f,0,0}, {0,.09f,0}, {0,0,.09f}, {.95f,.15f,.1f});
            } else limb(rodTip, rodTip + V{0,-.35f,0}, .003f, .003f, {.9f,.9f,.95f});
        }
        if (leap > 0) {                                       // the catch flies to you
            leap -= dt;
            V p = eye + fwd*(1.2f + leap*3) + V{0, std::sin(leap*3.14f) - .25f, 0};
            ball(p, right*.22f, up*.09f, fwd*.05f, {.55f,.72f,.85f});
            tri(p + right*.18f, p + right*.36f + up*.11f, p + right*.36f + up*-.11f, {.35f,.55f,.75f});
        }
        bool atGate = std::hypot(eye.x-5, eye.z-55) < 4.5f;
        if (atGate && gate == 0) playSound(2);                  // gate starts opening
        gate = std::clamp(gate + (atGate ? 1.6f : -1.0f)*dt, 0.0f, 1.0f);
        drawHome(gate);
        // The dock: planks and posts
        for (float d=0; d<=18; d+=.6f)
            box({dockX, .72f, dockZ+d}, {1.4f,0,0}, {0,.08f,0}, {0,0,.27f}, wood*(int(d/.6f+.5f)%2 ? 1.f : 1.18f));
        for (float d=0; d<=18; d+=4.5f) for (float sx : {-1.3f,1.3f})
            box({dockX+sx, -.4f, dockZ+d}, {.12f,0,0}, {0,1.5f,0}, {0,0,.12f}, wood*.7f);
        GLsizei count = GLsizei(data.size()/6);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size()*sizeof(float), data.data(), GL_STREAM_DRAW);
        mesh.count = count;
        data.clear();
    }
};