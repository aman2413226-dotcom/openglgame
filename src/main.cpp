#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

struct V { float x, y, z; };
static V operator+(V a, V b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
static V operator*(V a, float s) { return {a.x*s, a.y*s, a.z*s}; }
static float dot(V a, V b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static V cross(V a, V b) { return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
static V norm(V a) { return a * (1.0f / std::sqrt(dot(a,a))); }

// Keep in step with ground() in the water shader
static float height(float x, float z) {
    float fall = std::max(0.0f, 1.0f - (x*x + z*z) / 10000.0f);
    float hills = 6 + 3*std::sin(x*.08f)*std::cos(z*.07f) + 2*std::sin((x+z)*.13f)
                + 11*std::exp(-((x-12)*(x-12) + (z+8)*(z+8)) / 300.0f)
                + 9*std::exp(-((x+45)*(x+45) + (z+35)*(z+35)) / 500.0f);
    float h = hills*fall - 2.5f;
    float k = std::clamp((std::hypot(x-5, z-45) - 16) / 10, 0.0f, 1.0f);   // flat home plot
    return 3 + (h-3)*k*k*(3-2*k);
}

// ---------- Meshes: position + color ----------
static std::vector<float> data;
static void tri(V a, V b, V c, V col) {
    for (V p : {a, b, c}) data.insert(data.end(), {p.x, p.y, p.z, col.x, col.y, col.z});
}

static void cone(V base, float radius, float h, int sides, V col) {
    V top = base + V{0,h,0};
    for (int i=0; i<sides; ++i) {
        float a = i*6.2832f/sides, b = (i+1)*6.2832f/sides;
        tri(base + V{std::cos(a)*radius, 0, std::sin(a)*radius},
            base + V{std::cos(b)*radius, 0, std::sin(b)*radius}, top, col);
    }
}

extern std::vector<V> treeSpots;
std::vector<V> treeSpots;
static void buildIsland() {
    auto ground = [](V a, V b, V c) {
        float h = (a.y+b.y+c.y)/3;
        V col = h < .8f ? V{.93f,.78f,.52f} : h < 7 ? V{.36f,.62f,.27f}
              : h < 11 ? V{.47f,.42f,.40f} : V{.95f,.92f,.94f};
        tri(a, b, c, col * (0.93f + 0.14f*(std::rand()%100)/100.0f));
    };
    auto at = [](float x, float z) { return V{x, height(x,z), z}; };
    for (float x=-105; x<105; x+=1.5f) for (float z=-105; z<105; z+=1.5f) {
        if (x*x + z*z > 10600) continue;
        ground(at(x,z), at(x+1.5f,z), at(x+1.5f,z+1.5f));
        ground(at(x,z), at(x+1.5f,z+1.5f), at(x,z+1.5f));
    }
    int placed = 0;
    for (int i=0; i<9000 && placed<380; ++i) {
        float x = float(std::rand()%200 - 100), z = float(std::rand()%200 - 100);
        float h = height(x,z);
        if (h < 1.2f || h > 6.5f || std::hypot(x-5, z-45) < 20) continue;
        float s = 0.8f + (std::rand()%60)/100.0f;
        V base = {x, h-0.3f, z};
        cone(base, .3f*s, 3*s, 8, {.40f,.24f,.15f});
        cone(base + V{0,1.0f*s,0}, 1.6f*s, 2.0f*s, 11, {.13f,.42f,.24f});
        cone(base + V{0,1.9f*s,0}, 1.25f*s, 1.8f*s, 11, {.16f,.47f,.26f});
        cone(base + V{0,2.8f*s,0}, .9f*s, 1.6f*s, 11, {.20f,.53f,.29f});
        treeSpots.push_back(base);
        ++placed;
    }
}

static void buildSea() {
    V c = {.05f,.30f,.42f};
    auto quad = [&](float x, float z, float n) {
        tri({x,0,z}, {x+n,0,z}, {x+n,0,z+n}, c);
        tri({x,0,z}, {x+n,0,z+n}, {x,0,z+n}, c);
    };
    for (float x=-120; x<120; x+=3) for (float z=-120; z<120; z+=3)       // detailed near the island
        if (std::min({height(x,z), height(x+3,z), height(x,z+3), height(x+3,z+3)}) < .6f) quad(x,z,3);
    for (float x=-240; x<240; x+=24) for (float z=-240; z<240; z+=24)     // cheap far away
        if (x < -120 || x >= 120 || z < -120 || z >= 120) quad(x,z,24);
}

struct Mesh { GLuint vao; GLsizei count; };
static Mesh upload() {
    Mesh m{0, GLsizei(data.size()/6)};
    GLuint vbo;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size()*sizeof(float), data.data(), GL_STATIC_DRAW);
    for (int i=0; i<2; ++i) {
        glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)(i*3*sizeof(float)));
        glEnableVertexAttribArray(i);
    }
    data.clear();
    return m;
}

#include "wild.h"

// ---------- Shaders ----------
// Shared by the sky and the fog so the horizon blends
#define SKY R"(
const vec3 SUN = normalize(vec3(-0.6, 0.16, -0.75));
vec3 sky(vec3 d) {
    float h = clamp(d.y, 0.0, 1.0);
    vec3 c = mix(vec3(1.0,0.55,0.32), vec3(0.72,0.34,0.52), smoothstep(0.0,0.2,h));
    c = mix(c, vec3(0.13,0.15,0.38), smoothstep(0.15,0.7,h));
    float s = max(dot(d, SUN), 0.0);
    return c + vec3(1.0,0.6,0.25)*pow(s,12.0)*0.45 + vec3(1.0,0.9,0.65)*smoothstep(0.9990,0.9994,s);
})"

static const char* worldVS = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aCol;
uniform vec3 uEye, uRight, uUp, uFwd;
uniform float uTime, uAspect;
uniform int uWater;
out vec3 vPos, vCol;
void main() {
    vec3 p = aPos;
    if (uWater == 1)
        p.y += (0.22*sin(p.x*0.35 + uTime*1.4) + 0.18*sin(p.z*0.43 + p.x*0.1 + uTime*1.1))
               * (1.0 - smoothstep(90.0, 118.0, max(abs(p.x), abs(p.z))));
    vPos = p; vCol = aCol;
    vec3 r = p - uEye;
    float x = dot(r,uRight), y = dot(r,uUp), z = dot(r,uFwd);
    const float F = 1.5, N = 0.1, FAR = 600.0;
    gl_Position = vec4(x*F/uAspect, y*F, (z*(FAR+N) - 2.0*FAR*N)/(FAR-N), z);
})";

static const char* worldFS = "#version 330 core\n" SKY R"(
in vec3 vPos, vCol;
uniform vec3 uEye;
uniform int uWater;
uniform float uTime;
out vec4 color;
float ground(vec2 p) {
    float fall = max(0.0, 1.0 - dot(p,p)/10000.0);
    float hills = 6.0 + 3.0*sin(p.x*0.08)*cos(p.y*0.07) + 2.0*sin((p.x+p.y)*0.13)
        + 11.0*exp(-dot(p-vec2(12,-8), p-vec2(12,-8))/300.0)
        + 9.0*exp(-dot(p-vec2(-45,-35), p-vec2(-45,-35))/500.0);
    return mix(3.0, hills*fall - 2.5, smoothstep(16.0, 26.0, distance(p, vec2(5.0,45.0))));
}
void main() {
    vec3 n = normalize(cross(dFdx(vPos), dFdy(vPos)));   // flat low-poly faces
    vec3 view = normalize(vPos - uEye);
    vec3 c = vCol * (vec3(0.38,0.34,0.52) + vec3(1.15,0.72,0.45)*max(dot(n,SUN),0.0));
    float alpha = 1.0;
    if (uWater == 1) {
        float far = smoothstep(30.0, 65.0, length(vPos - uEye));   // 0 near, 1 far
        vec2 p = vPos.xz, slope = vec2(0.0);
        for (int i=0; i<6; ++i) {                                 // fine ripples
            float a = float(i)*2.4, k = 0.8*pow(1.45, float(i));
            vec2 d = vec2(cos(a), sin(a));
            slope += d*cos(dot(d,p)*k + uTime*(1.2 + 0.35*float(i)))*0.07;
        }
        vec3 wn = normalize(mix(normalize(vec3(-slope.x, 1.0, -slope.y)), n, far));
        vec2 cell = floor(p/5.0) + 0.5*step(1.0, fract(p.x/5.0) + fract(p.y/5.0));
        float tint = fract(sin(dot(cell, vec2(12.9898,78.233)))*43758.5453);
        float depth = max(-ground(p), 0.0);
        vec3 body = mix(vec3(0.10,0.52,0.52), vec3(0.02,0.16,0.30), smoothstep(0.0, 2.5, depth));
        body *= mix(1.0, 0.75 + 0.5*tint, far);                   // low-poly facets far away
        vec3 refl = reflect(view, wn);
        refl.y = abs(refl.y);
        float fres = pow(1.0 - clamp(dot(-view,wn), 0.0, 1.0), 4.0);
        c = mix(body, sky(refl), 0.08 + 0.8*fres);
        c += vec3(1.0,0.72,0.38)*pow(max(dot(refl,SUN),0.0), 220.0)*1.5*(1.0 - 0.6*far);
        float wash = sin(depth*22.0 - uTime*2.5 + sin(p.x*1.3) + sin(p.y*1.7));
        float foam = (1.0 - smoothstep(0.0, 0.55, depth)) * smoothstep(-0.2, 0.9, wash) * (1.0 - far);
        c = mix(c, vec3(1.0,0.93,0.88), foam);
        alpha = max(mix(0.4, 0.93, smoothstep(0.0, 2.0, depth)) + foam*0.5, smoothstep(92.0, 100.0, length(p)));
    }
    float fog = smoothstep(60.0, 230.0, length(vPos - uEye));
    color = vec4(mix(c, sky(normalize(vec3(view.x, 0.0, view.z))), fog), alpha);
})";

static const char* skyVS = R"(#version 330 core
out vec2 vUv;
void main() {
    vUv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0;
    gl_Position = vec4(vUv, 0.0, 1.0);
})";

static const char* skyFS = "#version 330 core\n" SKY R"(
in vec2 vUv;
uniform vec3 uRight, uUp, uFwd;
uniform float uAspect, uTime;
out vec4 color;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f*f*(3.0 - 2.0*f);
    return mix(mix(hash(i), hash(i+vec2(1,0)), f.x), mix(hash(i+vec2(0,1)), hash(i+vec2(1,1)), f.x), f.y);
}
float fbm(vec2 p) {
    float v = 0.0, a = 0.5;
    for (int i=0; i<5; ++i) { v += a*noise(p); p *= 2.1; a *= 0.5; }
    return v;
}
void main() {
    vec3 d = normalize(uFwd + uRight*vUv.x*uAspect/1.5 + uUp*vUv.y/1.5);
    vec3 c = sky(d);
    if (d.y > 0.0) {
        vec2 p = d.xz / (d.y + 0.18) * 1.6 + uTime*vec2(0.025, 0.01);   // drifting
        float n = fbm(p);
        float cover = smoothstep(0.48, 0.72, n) * smoothstep(0.02, 0.15, d.y);
        float lit = clamp((n - fbm(p + SUN.xz*0.18))*4.0 + 0.5, 0.0, 1.0);
        vec3 cloud = mix(vec3(0.46,0.28,0.50), vec3(1.0,0.72,0.55), lit);
        c = mix(c, cloud, cover*0.92);
    }
    color = vec4(c, 1.0);
})";

static GLuint makeProgram(const char* vs, const char* fs) {
    GLuint p = glCreateProgram();
    const char* src[2] = {vs, fs};
    GLenum type[2] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER};
    for (int i=0; i<2; ++i) {
        GLuint s = glCreateShader(type[i]);
        glShaderSource(s, 1, &src[i], nullptr);
        glCompileShader(s);
        GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log); std::cerr << log << '\n'; }
        glAttachShader(p, s);
        glDeleteShader(s);
    }
    glLinkProgram(p);
    return p;
}

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win = glfwCreateWindow(1100, 650, "Ember Isle", nullptr, nullptr);
    if (!win) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(win);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;
    glfwSwapInterval(1);
    glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    GLuint world = makeProgram(worldVS, worldFS), skyProg = makeProgram(skyVS, skyFS);
    buildIsland(); Mesh island = upload();
    buildSea();    Mesh sea = upload();
    Wild wild; trees = treeSpots; wild.init(5, 15);
    startAudio();
    GLuint empty; glGenVertexArrays(1, &empty);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float px = 5, pz = 47, vx = 0, vz = 0, vy = 0, jump = 0, bob = 0, yaw = 1.5708f, pitch = 0;
    double mx, my, last = glfwGetTime();
    glfwGetCursorPos(win, &mx, &my);

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        double now = glfwGetTime(), x, y;
        float dt = std::min(float(now-last), .05f);
        last = now;
        glfwGetCursorPos(win, &x, &y);
        yaw += float(x-mx)*.0025f;
        pitch = std::clamp(pitch - float(y-my)*.0025f, -1.4f, 1.4f);
        mx = x; my = y;
        auto key = [&](int k) { return glfwGetKey(win, k) == GLFW_PRESS; };
        if (key(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(win, 1);

        float f = float(key(GLFW_KEY_W)) - float(key(GLFW_KEY_S));
        float s = float(key(GLFW_KEY_D)) - float(key(GLFW_KEY_A));
        float len = std::max(1.0f, std::hypot(f,s));
        float speed = (key(GLFW_KEY_LEFT_SHIFT) ? 7.5f : 4.2f) * (wild.ground(px,pz) < 0 ? .6f : 1.f) / len;
        float k = std::min(1.0f, dt*10);                     // ease in and out
        vx += ((std::cos(yaw)*f - std::sin(yaw)*s)*speed - vx)*k;
        vz += ((std::sin(yaw)*f + std::cos(yaw)*s)*speed - vz)*k;
        if (wild.ground(px+vx*dt,pz) > -.8f && !wild.blocked(px+vx*dt,pz)) px += vx*dt;
        if (wild.ground(px,pz+vz*dt) > -.8f && !wild.blocked(px,pz+vz*dt)) pz += vz*dt;

        if (jump == 0 && key(GLFW_KEY_SPACE)) vy = 5.5f;
        vy -= 16*dt;
        jump = std::max(0.0f, jump + vy*dt);
        if (jump == 0) vy = 0;
        float moving = std::hypot(vx,vz), before = bob;
        if (jump == 0) bob += moving*dt*1.9f;
        if (int(bob/3.14159f) != int(before/3.14159f)) playSound(0);
        float sway = std::fabs(std::sin(bob))*.09f*std::min(moving/4, 1.0f);

        V eye = {px, std::max(wild.ground(px,pz), -.3f) + 1.7f + jump + sway, pz};
        V fwd = {std::cos(pitch)*std::cos(yaw), std::sin(pitch), std::cos(pitch)*std::sin(yaw)};
        V right = norm(cross(fwd, {0,1,0})), up = cross(right, fwd);

        wild.update(win, dt, eye, fwd, right, up);

        int w, h; glfwGetFramebufferSize(win, &w, &h);
        float aspect = float(w)/float(std::max(h,1));
        glViewport(0, 0, w, h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        auto uniforms = [&](GLuint p) {
            glUseProgram(p);
            glUniform3f(glGetUniformLocation(p,"uEye"), eye.x, eye.y, eye.z);
            glUniform3f(glGetUniformLocation(p,"uRight"), right.x, right.y, right.z);
            glUniform3f(glGetUniformLocation(p,"uUp"), up.x, up.y, up.z);
            glUniform3f(glGetUniformLocation(p,"uFwd"), fwd.x, fwd.y, fwd.z);
            glUniform1f(glGetUniformLocation(p,"uAspect"), aspect);
            glUniform1f(glGetUniformLocation(p,"uTime"), float(now));
        };

        glDisable(GL_DEPTH_TEST);
        uniforms(skyProg);
        glBindVertexArray(empty);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glEnable(GL_DEPTH_TEST);
        uniforms(world);
        GLint water = glGetUniformLocation(world, "uWater");
        glUniform1i(water, 0);
        glBindVertexArray(island.vao);
        glDrawArrays(GL_TRIANGLES, 0, island.count);
        glBindVertexArray(wild.mesh.vao);
        glDrawArrays(GL_TRIANGLES, 0, wild.mesh.count);
        glEnable(GL_BLEND);
        glUniform1i(water, 1);
        glBindVertexArray(sea.vao);
        glDrawArrays(GL_TRIANGLES, 0, sea.count);
        glDisable(GL_BLEND);

        glEnable(GL_SCISSOR_TEST);
        glClearColor(1,1,1,1);
        glScissor(w/2-6, h/2-1, 12, 2); glClear(GL_COLOR_BUFFER_BIT);
        glScissor(w/2-1, h/2-6, 2, 12); glClear(GL_COLOR_BUFFER_BIT);
        wild.hud(w, h);
        glDisable(GL_SCISSOR_TEST);
        glfwSwapBuffers(win);
    }
    stopAudio();
    glfwTerminate();
    return 0;
}