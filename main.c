#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#define WIN_W 800
#define WIN_H 600

#define PADDLE_W      20.0f
#define PADDLE_H      100.0f
#define PADDLE_SPEED  400.0f
#define PADDLE_MARGIN 30.0f

#define BALL_SIZE       20.0f
#define BALL_SPEED      400.0f
#define BALL_SPEED_STEP 25.0f
#define BALL_SPEED_MAX  800.0f

#define MAX_BOUNCE_ANGLE 1.0f // radians. ~57deg

#define DIGIT_W 30.0f
#define DIGIT_H 50.0f
#define DIGIT_T 6.0f  // segment thickness

#define SAMPLE_RATE 44100

#define COUNT(a) ((int) (sizeof(a) / sizeof((a)[0])))

#define SHAKE_TIME 0.15f // seconds
#define SHAKE_AMP  3.0f  // pixels
#define SHAKE_FREQ 80.0f // radians per second of timer

#define TRAIL_LEN      12
#define TRAIL_INTERVAL 0.012f

#define BG_R 0.2f
#define BG_G 0.2f
#define BG_B 0.4f

#define WIN_SCORE 7

/* bit 0 = a, bit 1 = b, ... bit 6 = g */
static const unsigned char seg_masks[10] = {
    0x3F, /* 0: a b c d e f   */
    0x06, /* 1: b c           */
    0x5B, /* 2: a b d e g     */
    0x4F, /* 3: a b c d g     */
    0x66, /* 4: b c f g       */
    0x6D, /* 5: a c d f g     */
    0x7D, /* 6: a c d e f g   */
    0x07, /* 7: a b c         */
    0x7F, /* 8: all seven     */
    0x6F, /* 9: a b c d f g   */
};

/* 3x5 font, A-Z. One byte per row, top row first, bit 2 = left column. */
static const unsigned char font3x5[26][5] = {
    {2,5,7,5,5}, /* A */  {6,5,6,5,6}, /* B */  {3,4,4,4,3}, /* C */
    {6,5,5,5,6}, /* D */  {7,4,6,4,7}, /* E */  {7,4,6,4,4}, /* F */
    {3,4,5,5,3}, /* G */  {5,5,7,5,5}, /* H */  {7,2,2,2,7}, /* I */
    {1,1,1,5,2}, /* J */  {5,5,6,5,5}, /* K */  {4,4,4,4,7}, /* L */
    {5,7,7,5,5}, /* M */  {6,5,5,5,5}, /* N */  {2,5,5,5,2}, /* O */
    {6,5,6,4,4}, /* P */  {2,5,5,6,3}, /* Q */  {6,5,6,5,5}, /* R */
    {3,4,2,1,6}, /* S */  {7,2,2,2,2}, /* T */  {5,5,5,5,7}, /* U */
    {5,5,5,5,2}, /* V */  {5,5,7,7,5}, /* W */  {5,5,2,5,5}, /* X */
    {5,5,2,2,2}, /* Y */  {7,1,2,4,7}, /* Z */
};

static GLint pos_loc, size_loc, color_loc, alpha_loc;

static void draw_rect_a(float x, float y, float w, float h, float r, float g, float b, float a) {
    glUniform2f(pos_loc, x, y);
    glUniform2f(size_loc, w, h);
    glUniform3f(color_loc, r, g, b);
    glUniform1f(alpha_loc, a);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

static void draw_rect(float x, float y, float w, float h, float r, float g, float b) {
    draw_rect_a(x, y, w, h, r, g, b, 1.0f);
}

static void draw_digit(int d, float cx, float cy)
{
    const float W = DIGIT_W, H = DIGIT_H, T = DIGIT_T;

    /* x offset, y offset, width, height for segments a..g (relative to centre) */
    float seg[7][4] = {
        {  0.0f,           -(H - T) / 2.0f, W,    T       },  /* a */
        {  (W - T) / 2.0f, -H / 4.0f,       T,    H / 2.0f }, /* b */
        {  (W - T) / 2.0f,  H / 4.0f,       T,    H / 2.0f }, /* c */
        {  0.0f,            (H - T) / 2.0f, W,    T       },  /* d */
        { -(W - T) / 2.0f,  H / 4.0f,       T,    H / 2.0f }, /* e */
        { -(W - T) / 2.0f, -H / 4.0f,       T,    H / 2.0f }, /* f */
        {  0.0f,            0.0f,           W,    T       },  /* g */
    };

    for (int i = 0; i < 7; i++) {
        if ((seg_masks[d] >> i) & 1) {
            draw_rect(cx + seg[i][0], cy - seg[i][1], seg[i][2], seg[i][3], 1.0f, 1.0f, 1.0f);
        }
    }
}

static void draw_score(int n, float cx, float cy)
{
    if (n > 99) {
        n = 99;
    }

    float gap = DIGIT_W + 12.0f;

    if (n >= 10) {
        draw_digit(n / 10, cx - gap / 2.0f, cy);
        draw_digit(n % 10, cx + gap / 2.0f, cy);
    } else {
        draw_digit(n, cx, cy);
    }
}

static void draw_text(const char *s, float cx, float cy, float px)
{
    int len = (int) strlen(s);
    float total_w = (float) (len * 4 - 1) * px;  // 3 columns + 1 gap per char
    float x0 = cx - total_w / 2.0f + px / 2.0f;

    for (int i = 0; i < len; i++) {
        char ch = s[i];
        if (ch < 'A' || ch > 'Z') {
            continue;  // spaces (and anything unsupported) = leave a gap
        }
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 3; col++) {
                if ((font3x5[ch - 'A'][row] >> (2 - col)) & 1) {
                    draw_rect(x0 + (float) (i * 4 + col) * px,
                              cy + (float) (2 - row) * px,
                              px, px, 1.0f, 1.0f, 1.0f);
                }
            }
        }
    }
}

static GLuint compile_shader(GLenum type, const char *src) {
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

static GLuint create_program(const char *vsrc, const char *fsrc) {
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

static void ortho(float *m, float left, float right, float top, float bottom) {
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

static int rects_overlap(float ax, float ay, float aw, float ah,
                         float bx, float by, float bw, float bh)
{
    return fabsf(ax - bx) < (aw + bw) / 2.0f
        && fabsf(ay - by) < (ah + bh) / 2.0f;
}

static void serve(float *vx, float *vy, int dir) {
    // random angle between -0.5 and 0.5 rad
    float angle = ((float) rand() / (float) RAND_MAX - 0.5f);
    *vx = dir * BALL_SPEED * cosf(angle);
    *vy = BALL_SPEED * sinf(angle);
}

static float snd_paddle[SAMPLE_RATE / 10];
static float snd_wall[SAMPLE_RATE / 12];
static float snd_score[SAMPLE_RATE / 3];

static void make_tone(float *buf, int n, float freq)
{
    for (int i = 0; i < n; i++) {
        float t = (float) i / SAMPLE_RATE;
        float square = (fmodf(t * freq, 1.0f) < 0.5f) ? 1.0f : -1.0f;
        float fade = 1.0f - (float) i / n;
        buf[i] = square * fade * 0.2f;
    }
}

static void play_sound(SDL_AudioStream *audio, const float *buf, int n)
{
    SDL_ClearAudioStream(audio);
    SDL_PutAudioStreamData(audio, buf, n * (int) sizeof(float));
}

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

#define MAX_PARTICLES 64

typedef struct {
    float x, y, vx, vy;
    float life, max_life;
} Particle;

static Particle particles[MAX_PARTICLES];

static float frand(void) {
    return (float) rand() / (float) RAND_MAX;
}

static void spawn_puff(float x, float y, float dir) {
    int to_spawn = 24;
    for (int i = 0; i < MAX_PARTICLES && to_spawn > 0; i++) {
        if (particles[i].life > 0.0f) {
            continue;
        }

        float angle = (frand() - 0.5f) * 2.0f; // spread around the outward direction
        float speed = 40.0f + frand() * 120.0f;
        particles[i].x = x;
        particles[i].y = y + (frand() - 0.5f) * BALL_SIZE;
        particles[i].vx = dir * speed * cosf(angle);
        particles[i].vy = speed * sinf(angle);
        particles[i].max_life = 0.5f + frand() * 0.4f;
        particles[i].life = particles[i].max_life;
        to_spawn--;
    }
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    SDL_Window *window = SDL_CreateWindow("Pong", WIN_W, WIN_H, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    if (!ctx) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return 1;
    }

    if (!gladLoadGLLoader((GLADloadproc) SDL_GL_GetProcAddress)) {
        fprintf(stderr, "Failed to load GL functions\n");
        return 1;
    }

    SDL_GL_SetSwapInterval(1); /* vsync */

    printf("GL version: %s\n", (const char *)glGetString(GL_VERSION));

    char *vsrc = read_shader("rect.vert");
    char *fsrc = read_shader("rect.frag");

    if (!vsrc || !fsrc) {
        free(vsrc);
        free(fsrc);
        return 1;
    }

    GLuint program = create_program(vsrc, fsrc);
    free(vsrc);
    free(fsrc);
    if (!program) {
        return 1;
    }
    printf("Shader program OK (id %u)\n", program);


    float proj[16];
    ortho(proj, 0.0f, (float) WIN_W, (float) WIN_H, 0.0f);

    GLint proj_loc = glGetUniformLocation(program, "uProjection");
    if (proj_loc < 0) {
        fprintf(stderr, "uProjection not found");
    }

    glUseProgram(program);
    glUniformMatrix4fv(proj_loc, 1, GL_FALSE, proj);

    pos_loc   = glGetUniformLocation(program, "uPos");
    size_loc  = glGetUniformLocation(program, "uSize");
    color_loc = glGetUniformLocation(program, "uColor");
    alpha_loc = glGetUniformLocation(program, "uAlpha");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float x = WIN_W / 2.0f;
    float y = WIN_H / 2.0f;

    float vx = 0.0f; // pixels per second
    float vy = 0.0f;

    int score_l = 0;
    int score_r = 0;
    int serve_dir = 1;
    float ball_speed = BALL_SPEED;
    float serve_timer = 1.0f; // seconds until the ball launches

    srand((unsigned) time(NULL));

    float left_y  = WIN_H / 2.0f;
    float right_y = WIN_H / 2.0f;

    float shake_l = 0.0f;
    float shake_r = 0.0f;

    float trail_x[TRAIL_LEN];
    float trail_y[TRAIL_LEN];
    int trail_count = 0;
    float trail_timer = 0.0f;

    Uint64 last = SDL_GetTicksNS();
    

    float vertices[] = {
        -0.5f, -0.5f,
         0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f,  0.5f,
    };

    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);


    SDL_AudioSpec spec = { SDL_AUDIO_F32, 1, SAMPLE_RATE };
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    SDL_AudioStream *audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    
    if (!audio) {
        fprintf(stderr, "Audio open failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_ResumeAudioStreamDevice(audio);


    make_tone(snd_paddle, SAMPLE_RATE / 10, 660.0f);
    make_tone(snd_wall,   SAMPLE_RATE / 12, 330.0f);
    make_tone(snd_score,  SAMPLE_RATE /  3, 165.0f);

    int running = 1;
    int winner = 0; // 0 = none, 1 = left, 2 = right
    float blink = 0.0f;
    bool paused = false;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = 0;
            }

            if (e.type == SDL_EVENT_KEY_DOWN) {
                if (e.key.key == SDLK_ESCAPE) {
                    running = 0;
                }

                if ((e.key.key == SDLK_P || e.key.key == SDLK_SPACE) && !e.key.repeat) {
                    paused = !paused;
                }

                if (winner && !e.key.repeat && (e.key.key == SDLK_R || e.key.key == SDLK_RETURN)) {
                    score_l = 0;
                    score_r = 0;
                    winner = 0;
                    ball_speed = BALL_SPEED;
                    serve_dir = 1;
                    serve_timer = 1.0f;
                    x = WIN_W / 2.0f;
                    y = WIN_H / 2.0f;
                    vx = 0.0f;
                    vy = 0.0f;
                    trail_count = 0;
                }
            }
        }


        Uint64 now = SDL_GetTicksNS();
        float dt   = (float) (now - last) / 1000000000.0f;
        last = now;

        if (paused) {
            dt = 0.0f;
        }

        blink += dt;

        if (shake_l > 0.0f) shake_l -= dt;
        if (shake_r > 0.0f) shake_r -= dt;

        float half = BALL_SIZE / 2.0f;

        if (serve_timer > 0.0f && winner == 0) {
            serve_timer -= dt;
            if (serve_timer <= 0.0f) {
                serve(&vx, &vy, serve_dir);
            }
        }

        x += vx * dt;
        y += vy * dt;

        // top and bottom walls
        if (y - half < 0.0f) {
            y = half;
            vy = -vy;
            play_sound(audio, snd_wall, COUNT(snd_wall));
        }
        if (y + half > WIN_H) {
            y = WIN_H - half;
            vy = -vy;
            play_sound(audio, snd_wall, COUNT(snd_wall));
        }

        // ball left the court
        if (x + half < 0.0f || x - half > WIN_W) {
            if (x < 0.0f) {
                score_r ++;
            } else {
                score_l ++;
            }

            if (score_l >= WIN_SCORE) winner = 1;
            if (score_r >= WIN_SCORE) winner = 2;

            play_sound(audio, snd_score, COUNT(snd_score));

            float edge_x = (x < 0.0f) ? 0.0f : (float) WIN_W;
            float into_court = (x < 0.0f) ? 1.0f : -1.0f;
            spawn_puff(edge_x, y, into_court);

            // serve towards the player that just lost the point
            serve_dir = (x < 0.0f) ? -1 : 1;
            x = WIN_W / 2.0f;
            y = WIN_H / 2.0f;
            vx = 0.0f;
            vy = 0.0f;
            serve_timer = 1.0f;
            trail_count = 0;
            ball_speed = BALL_SPEED;
        }


        float left_x  = PADDLE_MARGIN;
        float right_x = WIN_W - PADDLE_MARGIN;

        // left paddle
        if (vx < 0.0f && rects_overlap(x, y, BALL_SIZE, BALL_SIZE, left_x, left_y, PADDLE_W, PADDLE_H)) {
            ball_speed = fminf(ball_speed + BALL_SPEED_STEP, BALL_SPEED_MAX);
            float offset = (y - left_y) / ((PADDLE_H + BALL_SIZE) / 2.0f);
            float angle = offset * MAX_BOUNCE_ANGLE;
            vx = ball_speed * cosf(angle);
            vy = ball_speed * sinf(angle);
            x = left_x + (PADDLE_W + BALL_SIZE) / 2.0f;
            play_sound(audio, snd_paddle, COUNT(snd_paddle));
            shake_l = SHAKE_TIME;
        }

        // right paddle
        if (vx > 0.0f && rects_overlap(x, y, BALL_SIZE, BALL_SIZE, right_x, right_y, PADDLE_W, PADDLE_H)) {
            ball_speed = fminf(ball_speed + BALL_SPEED_STEP, BALL_SPEED_MAX);
            float offset = (y - right_y) / ((PADDLE_H + BALL_SIZE) / 2.0f);
            float angle = offset * MAX_BOUNCE_ANGLE;
            vx = -ball_speed * cosf(angle);
            vy =  ball_speed * sinf(angle);
            x = right_x - (PADDLE_W + BALL_SIZE) / 2.0f;
            play_sound(audio, snd_paddle, COUNT(snd_paddle));
            shake_r = SHAKE_TIME;
        }


        const bool *keys = SDL_GetKeyboardState(NULL);
        
        if (keys[SDL_SCANCODE_W])    left_y  += PADDLE_SPEED * dt;
        if (keys[SDL_SCANCODE_S])    left_y  -= PADDLE_SPEED * dt;
        if (keys[SDL_SCANCODE_UP])   right_y += PADDLE_SPEED * dt;
        if (keys[SDL_SCANCODE_DOWN]) right_y -= PADDLE_SPEED * dt;

        // keep the paddles on screen
        float min_y = PADDLE_H / 2.0f;
        float max_y = WIN_H - PADDLE_H / 2.0f;

        if (left_y  < min_y) left_y  = min_y;
        if (left_y  > max_y) left_y  = max_y;
        if (right_y < min_y) right_y = min_y;
        if (right_y > max_y) right_y = max_y;

        trail_timer += dt;
        if (trail_timer >= TRAIL_INTERVAL) {
            trail_timer -= TRAIL_INTERVAL;

            /* shift everything one slot older, newest goes at index 0 */
            memmove(&trail_x[1], &trail_x[0], (TRAIL_LEN - 1) * sizeof(float));
            memmove(&trail_y[1], &trail_y[0], (TRAIL_LEN - 1) * sizeof(float));
            
            trail_x[0] = x;
            trail_y[0] = y;

            if (trail_count < TRAIL_LEN) {
                trail_count ++;
            }
        }

        for (int i = 0; i < MAX_PARTICLES; i++) {
            if (particles[i].life <= 0.0f) {
                continue;
            }

            particles[i].life -= dt;
            particles[i].x += particles[i].vx * dt;
            particles[i].y += particles[i].vy * dt;
            particles[i].vx -= particles[i].vx * 3.0f * dt; // drag
            particles[i].vy -= particles[i].vy * 3.0f * dt;
        }


        int pw, ph;
        SDL_GetWindowSizeInPixels(window, &pw, &ph);

        float scale = fminf((float) pw / WIN_W, (float) ph / WIN_H);
        int vw = (int) (WIN_W * scale);
        int vh = (int) (WIN_H * scale);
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
        glClearColor(BG_R, BG_G, BG_B, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(program);
        glBindVertexArray(vao);

        for (float dy = 10.0f; dy < WIN_H; dy += 30.0f) {
            draw_rect(WIN_W / 2.0f, dy, 4.0f, 16.0f, 0.4f, 0.4f, 0.4f);
        }

        float off_l = (shake_l > 0.0f) ? sinf(shake_l * SHAKE_FREQ) * SHAKE_AMP * (shake_l / SHAKE_TIME) : 0.0f;
        float off_r = (shake_r > 0.0f) ? sinf(shake_r * SHAKE_FREQ) * SHAKE_AMP * (shake_r / SHAKE_TIME) : 0.0f;

        for (int i = trail_count - 1; i >= 0; i--) {
            float f = 1.0f - (float) (i + 1) / (float) (TRAIL_LEN + 1);
            float r = BG_R + (1.0f - BG_R) * f;
            float g = BG_G + (1.0f - BG_G) * f;
            float b = BG_B + (1.0f - BG_B) * f;
            draw_rect(trail_x[i], trail_y[i], BALL_SIZE * f, BALL_SIZE * f, r, g, b);
        }

        for (int i = 0; i < MAX_PARTICLES; i++) {
            if (particles[i].life <= 0.0f) {
                continue;
            }

            float t = particles[i].life / particles[i].max_life; // 1 -> 0
            float size = 8.0f + 24.0f * (1.0f - t);
            draw_rect_a(particles[i].x, particles[i].y, size, size, 0.8f, 0.8f, 0.85f, 0.5 * t);
        }

        draw_rect(left_x  + off_l, left_y,  PADDLE_W, PADDLE_H, 1.0f, 1.0f, 1.0f);
        draw_rect(right_x + off_r, right_y, PADDLE_W, PADDLE_H, 1.0f, 1.0f, 1.0f);

        if (!winner) {
            draw_rect(x, y, BALL_SIZE, BALL_SIZE, 1.0f, 0.8f, 0.2f);
        }

        int blink_off = fmodf(blink, 0.6f) >= 0.3f;

        if (!(winner == 1 && blink_off)) {
            draw_score(score_l, WIN_W / 4.0f,        WIN_H - 50.0f);
        }

        if (!(winner == 2 && blink_off)) {
            draw_score(score_r, WIN_W * 3.0f / 4.0f, WIN_H - 50.0f);
        }

        if (winner) {
            draw_text(winner == 1 ? "LEFT WINS" : "RIGHT WINS", WIN_W / 2.0f, WIN_H / 2.0f + 40.0f, 8.0f);
            draw_text("PRESS R TO RESTART", WIN_W / 2.0f, WIN_H / 2.0f - 40.0f, 4.0f);
        }

        if (paused) {
            draw_rect(WIN_W / 2.0f - 16.0f, WIN_H / 2.0f, 12.0f, 50.0f, 1.0f, 1.0f, 1.0f);
            draw_rect(WIN_W / 2.0f + 16.0f, WIN_H / 2.0f, 12.0f, 50.0f, 1.0f, 1.0f, 1.0f);
        }

        SDL_GL_SwapWindow(window);
    }

    glDeleteProgram(program);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);

    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(window);
    SDL_DestroyAudioStream(audio);
    SDL_Quit();
    return 0;
}