#include "gfx.h"

#include <glad/glad.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GLuint program, vao, vbo;
static GLint pos_loc, size_loc, color_loc, alpha_loc;
static float world_w, world_h;

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Could not open %s\n", path);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buf = malloc((size_t) size + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }

    size_t got = fread(buf, 1, (size_t) size, f);
    buf[got] = '\0';
    fclose(f);
    return buf;
}

static char *read_shader(const char *name)
{
    const char *base = SDL_GetBasePath();
    if (!base) {
        base = ""; /* fall back to the cwd */
    }

    size_t len = strlen(base);
    const char *sep = (len > 0 && base[len - 1] != '/') ? "/" : "";

    char path[1024];
    int n = snprintf(path, sizeof(path), "%s%sshaders/%s", base, sep, name);
    if (n < 0 || (size_t) n >= sizeof(path)) {
        fprintf(stderr, "Shader path too long: %s\n", name);
        return NULL;
    }

    return read_file(path);
}

static GLuint compile_shader(GLenum type, const char *src)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);

    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "Shader compile error:\n%s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint create_program(const char *vsrc, const char *fsrc)
{
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fsrc);

    if (!vs || !fs) {
        glDeleteShader(vs);
        glDeleteShader(fs);
        return 0;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(prog, sizeof(log), NULL, log);
        fprintf(stderr, "Program link error:\n%s\n", log);
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

static void ortho(float *m, float left, float right, float top, float bottom)
{
    for (int i = 0; i < 16; i++) {
        m[i] = 0.0f;
    }

    m[0]  = 2.0f / (right - left);
    m[5]  = 2.0f / (top - bottom);
    m[10] = -1.0f;
    m[12] = -(right + left) / (right - left);
    m[13] = -(top + bottom) / (top - bottom);
    m[15] = 1.0f;
}

bool gfx_init(float w, float h)
{
    world_w = w;
    world_h = h;

    char *vsrc = read_shader("rect.vert");
    char *fsrc = read_shader("rect.frag");
    if (!vsrc || !fsrc) {
        free(vsrc);
        free(fsrc);
        return false;
    }

    program = create_program(vsrc, fsrc);
    free(vsrc);
    free(fsrc);
    if (!program) {
        return false;
    }

    float proj[16];
    ortho(proj, 0.0f, world_w, world_h, 0.0f);

    glUseProgram(program);
    GLint proj_loc = glGetUniformLocation(program, "uProjection");
    if (proj_loc < 0) {
        fprintf(stderr, "uProjection not found\n");
    }
    glUniformMatrix4fv(proj_loc, 1, GL_FALSE, proj);

    pos_loc   = glGetUniformLocation(program, "uPos");
    size_loc  = glGetUniformLocation(program, "uSize");
    color_loc = glGetUniformLocation(program, "uColor");
    alpha_loc = glGetUniformLocation(program, "uAlpha");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float vertices[] = {
        -0.5f, -0.5f,
         0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f,  0.5f,
    };

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);

    return true;
}

void gfx_begin_frame(SDL_Window *window)
{
    int pw, ph;
    SDL_GetWindowSizeInPixels(window, &pw, &ph);

    float scale = fminf((float) pw / world_w, (float) ph / world_h);
    int vw = (int) (world_w * scale);
    int vh = (int) (world_h * scale);
    int vx = (pw - vw) / 2;
    int vy = (ph - vh) / 2;

    /* black bars */
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, pw, ph);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    /* playfield, clipped to letterbox area */
    glViewport(vx, vy, vw, vh);
    glEnable(GL_SCISSOR_TEST);
    glScissor(vx, vy, vw, vh);
    glClearColor(0.2f, 0.2f, 0.4f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(program);
    glBindVertexArray(vao);
}

void draw_rect_a(float x, float y, float w, float h, float r, float g, float b, float a)
{
    glUniform2f(pos_loc, x, y);
    glUniform2f(size_loc, w, h);
    glUniform3f(color_loc, r, g, b);
    glUniform1f(alpha_loc, a);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void draw_rect(float x, float y, float w, float h, float r, float g, float b)
{
    draw_rect_a(x, y, w, h, r, g, b, 1.0f);
}

void gfx_shutdown(void)
{
    glDeleteProgram(program);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}