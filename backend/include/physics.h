#ifndef PHYSICS_H
#define PHYSICS_H

#include "mathlib.h"

/* ============================================================
 * Minimal physics engine — gravity, ground collision, jumping
 * ============================================================ */

#define GRAVITY       -20.0f   /* m/s^2 — slightly stronger for game feel */
#define PLAYER_HEIGHT   1.75f  /* eye height above feet */
#define GROUND_OFFSET   0.0f   /* feet offset from terrain surface */

typedef struct {
    vec3  position;     /* feet position */
    vec3  velocity;
    float eye_height;
    int   on_ground;
} PhysicsBody;

static PhysicsBody physics_body_init(vec3 pos) {
    PhysicsBody b;
    b.position   = pos;
    b.velocity   = v3(0, 0, 0);
    b.eye_height = PLAYER_HEIGHT;
    b.on_ground  = 0;
    return b;
}

/* Integrate + collide with terrain height */
static void physics_update(PhysicsBody *b, float ground_y, float dt) {
    /* Apply gravity */
    b->velocity.y += GRAVITY * dt;

    /* Integrate position */
    b->position = v3_add(b->position, v3_scale(b->velocity, dt));

    /* Ground collision */
    float feet_y = ground_y + GROUND_OFFSET;
    if (b->position.y <= feet_y) {
        b->position.y = feet_y;
        if (b->velocity.y < 0.0f)
            b->velocity.y = 0.0f;
        b->on_ground = 1;
    } else {
        b->on_ground = 0;
    }
}

static void physics_jump(PhysicsBody *b, float impulse) {
    if (b->on_ground) {
        b->velocity.y = impulse;
        b->on_ground = 0;
    }
}

#endif /* PHYSICS_H */
