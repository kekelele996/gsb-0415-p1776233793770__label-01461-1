/* main.c — 3D Terrain Game entry point */
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>

#include "mathlib.h"
#include "terrain.h"
#include "renderer.h"
#include "physics.h"
#include "player.h"

/* ---- globals ---- */
static int win_w = 1280, win_h = 720;
static Player g_player;

/* ---- callbacks ---- */
static void cb_framebuffer(GLFWwindow *w, int width, int height) {
    (void)w;
    win_w = width; win_h = height;
    glViewport(0, 0, width, height);
}

static void cb_cursor(GLFWwindow *w, double xpos, double ypos) {
    (void)w;
    player_mouse(&g_player, (float)xpos, (float)ypos);
}

static void cb_key(GLFWwindow *w, int key, int scancode, int action, int mods) {
    (void)scancode; (void)mods;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(w, GLFW_TRUE);
}

/* Suppress char input callback — prevents IME from intercepting WASD */
static void cb_char(GLFWwindow *w, unsigned int codepoint) {
    (void)w; (void)codepoint;
}

int main(void) {
    /* ---- GLFW init ---- */
    if (!glfwInit()) {
        fprintf(stderr, "Failed to init GLFW\n");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow *window = glfwCreateWindow(win_w, win_h, "3D Terrain", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create window\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, cb_framebuffer);
    glfwSetCursorPosCallback(window, cb_cursor);
    glfwSetKeyCallback(window, cb_key);
    glfwSetCharCallback(window, cb_char);  /* suppress IME / char input */
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    /* Disable IME so WASD are not intercepted (GLFW 3.4+; fallback when header has no GLFW_IME) */
#ifndef GLFW_IME
    #define GLFW_IME 0x00033007  /* input mode in GLFW 3.4, try on all platforms */
#endif
    glfwSetInputMode(window, GLFW_IME, GLFW_FALSE);

    glfwSwapInterval(1); /* vsync */

    /* ---- GLEW init ---- */
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to init GLEW\n");
        return 1;
    }

    /* ---- OpenGL state ---- */
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    /* Sky color: light blue */
    glClearColor(0.53f, 0.81f, 0.98f, 1.0f);

    /* ---- Generate terrain ---- */
    perlin_init(42);
    Terrain terrain = terrain_generate(512, 2.0f);
    GPUMesh terrain_mesh = gpu_mesh_upload(terrain.vertices, terrain.vertex_count,
                                           terrain.indices, terrain.index_count);

    /* ---- Compile shaders ---- */
    GLuint shader = create_program(terrain_vs, terrain_fs);
    GLint loc_mvp      = glGetUniformLocation(shader, "uMVP");
    GLint loc_model    = glGetUniformLocation(shader, "uModel");
    GLint loc_lightdir = glGetUniformLocation(shader, "uLightDir");
    GLint loc_viewpos  = glGetUniformLocation(shader, "uViewPos");

    /* Wireframe overlay shader */
    GLuint wire_shader = create_program(wire_vs, wire_fs);
    GLint wloc_mvp     = glGetUniformLocation(wire_shader, "uMVP");
    GLint wloc_viewpos = glGetUniformLocation(wire_shader, "uViewPos");
    GLint wloc_center  = glGetUniformLocation(wire_shader, "uCenter");

    /* ---- Init HUD ---- */
    hud_init();

    /* ---- Init player ---- */
    float start_y = terrain_height_at(&terrain, 0.0f, 0.0f);
    g_player = player_init(v3(0.0f, start_y + 0.1f, 0.0f));

    /* ---- Light direction (sun) ---- */
    vec3 light_dir = v3_norm(v3(0.4f, 0.8f, 0.3f));

    /* ---- Main loop ---- */
    double last_time = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - last_time);
        last_time = now;
        if (dt > 0.05f) dt = 0.05f; /* clamp large spikes */

        /* Use current framebuffer size (ensures HUD and viewport match; fixes first-frame / HiDPI) */
        {
            int fb_w = 0, fb_h = 0;
            glfwGetFramebufferSize(window, &fb_w, &fb_h);
            if (fb_w > 0 && fb_h > 0) {
                win_w = fb_w;
                win_h = fb_h;
                glViewport(0, 0, win_w, win_h);
            }
        }

        /* Input */
        glfwPollEvents();
        player_input(&g_player, window, dt);

        /* Physics */
        float ground_y = terrain_height_at(&terrain,
                            g_player.body.position.x,
                            g_player.body.position.z);
        physics_update(&g_player.body, ground_y, dt);

        /* Camera */
        vec3 eye    = player_eye(&g_player);
        vec3 front  = player_front_3d(&g_player);
        vec3 center = v3_add(eye, front);
        mat4 view   = m4_look_at(eye, center, v3(0, 1, 0));
        float aspect = (float)win_w / (float)(win_h > 0 ? win_h : 1);
        mat4 proj   = m4_perspective(70.0f, aspect, 0.1f, 1200.0f);
        mat4 model  = m4_identity();
        mat4 mvp    = m4_mul(proj, view);

        /* ---- Render ---- */
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        /* 1) Solid terrain */
        glUseProgram(shader);
        glUniformMatrix4fv(loc_mvp,   1, GL_FALSE, mvp.m);
        glUniformMatrix4fv(loc_model, 1, GL_FALSE, model.m);
        glUniform3f(loc_lightdir, light_dir.x, light_dir.y, light_dir.z);
        glUniform3f(loc_viewpos,  eye.x, eye.y, eye.z);
        gpu_mesh_draw(&terrain_mesh);

        /* 2) Wireframe overlay — triangle grid lines */
        glUseProgram(wire_shader);
        glUniformMatrix4fv(wloc_mvp, 1, GL_FALSE, mvp.m);
        glUniform3f(wloc_viewpos, eye.x, eye.y, eye.z);
        glUniform3f(wloc_center, g_player.body.position.x,
                    g_player.body.position.y, g_player.body.position.z);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        gpu_mesh_draw_wireframe(&terrain_mesh);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_BLEND);

        /* 3) HUD — controls hint (top-left), scale by content scale for HiDPI/Retina */
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);  /* HUD quads are screen-aligned; avoid culling */
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        float scale_x = 1.0f, scale_y = 1.0f;
        glfwGetWindowContentScale(window, &scale_x, &scale_y);
        if (scale_x < 1.0f) scale_x = 1.0f;
        if (scale_y < 1.0f) scale_y = 1.0f;
        /* 较小字号、更紧凑，视觉更精致 */
        float hud_scale = 1.5f * (scale_x > scale_y ? scale_x : scale_y);
        if (hud_scale < 1.2f) hud_scale = 1.2f;
        float hud_x = 14.0f * scale_x, hud_y = 14.0f * scale_y;
        float line_h = 14.0f * scale_y;
        float shadow_off = 0.6f;

        /* Shadow pass */
        hud_draw_text("WASD - Move    Shift - Sprint",
                      hud_x + shadow_off, hud_y + shadow_off, hud_scale, 0.0f, 0.0f, 0.0f, 0.5f, win_w, win_h);
        hud_draw_text("Space - Jump   Mouse - Look",
                      hud_x + shadow_off, hud_y + line_h + shadow_off, hud_scale, 0.0f, 0.0f, 0.0f, 0.5f, win_w, win_h);
        hud_draw_text("ESC - Quit",
                      hud_x + shadow_off, hud_y + line_h * 2.0f + shadow_off, hud_scale, 0.0f, 0.0f, 0.0f, 0.5f, win_w, win_h);
        /* Foreground pass */
        hud_draw_text("WASD - Move    Shift - Sprint",
                      hud_x, hud_y, hud_scale, 1.0f, 1.0f, 1.0f, 0.92f, win_w, win_h);
        hud_draw_text("Space - Jump   Mouse - Look",
                      hud_x, hud_y + line_h, hud_scale, 1.0f, 1.0f, 1.0f, 0.92f, win_w, win_h);
        hud_draw_text("ESC - Quit",
                      hud_x, hud_y + line_h * 2.0f, hud_scale, 1.0f, 1.0f, 1.0f, 0.92f, win_w, win_h);

        /* Crosshair — 与提示同尺度 */
        hud_draw_text("+", (float)win_w * 0.5f - 4.0f, (float)win_h * 0.5f - 5.0f,
                      hud_scale, 1.0f, 1.0f, 1.0f, 0.75f, win_w, win_h);

        glDepthMask(GL_TRUE);

        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);

        glfwSwapBuffers(window);
    }

    /* ---- Cleanup ---- */
    hud_free();
    gpu_mesh_free(&terrain_mesh);
    terrain_free(&terrain);
    glDeleteProgram(shader);
    glDeleteProgram(wire_shader);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
