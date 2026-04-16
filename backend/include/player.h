#ifndef PLAYER_H
#define PLAYER_H

#include "mathlib.h"
#include "physics.h"
#include <GLFW/glfw3.h>

/* ============================================================
 * First-person player controller
 * WASD move, Space jump, Shift sprint, mouse look
 * ============================================================ */

#define WALK_SPEED   6.0f
#define SPRINT_SPEED 24.0f
#define JUMP_IMPULSE 8.5f
#define MOUSE_SENS   0.08f

typedef struct {
    PhysicsBody body;
    float       yaw;
    float       pitch;
    float       last_mx, last_my;
    int         first_mouse;
} Player;

static Player player_init(vec3 start_pos) {
    Player p;
    p.body = physics_body_init(start_pos);
    p.yaw   = -90.0f;
    p.pitch = 0.0f;
    p.last_mx = 0; p.last_my = 0;
    p.first_mouse = 1;
    return p;
}

static vec3 player_eye(const Player *p) {
    return v3(p->body.position.x,
              p->body.position.y + p->body.eye_height,
              p->body.position.z);
}

static vec3 player_forward(const Player *p) {
    float yr = DEG2RAD(p->yaw);
    float pr = DEG2RAD(p->pitch);
    return v3_norm(v3(cosf(yr)*cosf(pr), 0.0f, sinf(yr)*cosf(pr)));
}

static vec3 player_front_3d(const Player *p) {
    float yr = DEG2RAD(p->yaw);
    float pr = DEG2RAD(p->pitch);
    return v3_norm(v3(cosf(yr)*cosf(pr), sinf(pr), sinf(yr)*cosf(pr)));
}

static void player_mouse(Player *p, float mx, float my) {
    if (p->first_mouse) {
        p->last_mx = mx;
        p->last_my = my;
        p->first_mouse = 0;
        return;
    }
    float dx = (mx - p->last_mx) * MOUSE_SENS;
    float dy = (p->last_my - my) * MOUSE_SENS;
    p->last_mx = mx;
    p->last_my = my;
    p->yaw   += dx;
    p->pitch += dy;
    if (p->pitch >  89.0f) p->pitch =  89.0f;
    if (p->pitch < -89.0f) p->pitch = -89.0f;
}

static void player_input(Player *p, GLFWwindow *win, float dt) {
    int sprint = glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                 glfwGetKey(win, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    float speed = sprint ? SPRINT_SPEED : WALK_SPEED;

    vec3 fwd   = player_forward(p);
    vec3 right = v3_norm(v3_cross(fwd, v3(0, 1, 0)));
    vec3 move  = v3(0, 0, 0);

    if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) move = v3_add(move, fwd);
    if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) move = v3_sub(move, fwd);
    if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS) move = v3_sub(move, right);
    if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS) move = v3_add(move, right);

    float len = v3_len(move);
    if (len > 0.001f) {
        move = v3_scale(v3_norm(move), speed);
    } else {
        move = v3(0, 0, 0);
    }

    /* Apply horizontal velocity (keep vertical from physics) */
    p->body.velocity.x = move.x;
    p->body.velocity.z = move.z;

    /* Jump */
    if (glfwGetKey(win, GLFW_KEY_SPACE) == GLFW_PRESS)
        physics_jump(&p->body, JUMP_IMPULSE);

    (void)dt;
}

#endif /* PLAYER_H */
