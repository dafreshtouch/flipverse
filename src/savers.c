/*
 * Flippywood - src/savers.c
 * Utilise par : FW Screensavers
 *
 * Ecrans de veille retro. Tous tournent tout seuls ;
 * OK relance l'animation, Haut / Bas regle la vitesse des etoiles.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

/* =====================================================================
 * Champ d'etoiles
 * ===================================================================== */

static void stars_spawn(StarsState* s, uint8_t i, bool far) {
    s->x[i] = (int16_t)(rand() % 4001 - 2000);
    s->y[i] = (int16_t)(rand() % 2001 - 1000);
    s->z[i] = far ? 1000 : (int16_t)(200 + rand() % 800);
}

static void stars_enter(App* app) {
    StarsState* s = &app->s.stars;
    s->speed = 2;
    for(uint8_t i = 0; i < STARS_COUNT; i++) stars_spawn(s, i, false);
}

static void stars_tick(App* app) {
    StarsState* s = &app->s.stars;
    for(uint8_t i = 0; i < STARS_COUNT; i++) {
        s->z[i] -= s->speed * 10;
        if(s->z[i] < 20) {
            stars_spawn(s, i, true);
            continue;
        }
        int32_t sx = 64 + (int32_t)s->x[i] * 32 / s->z[i];
        int32_t sy = 32 + (int32_t)s->y[i] * 32 / s->z[i];
        if(sx < 0 || sx >= HH_W || sy < 0 || sy >= HH_H) stars_spawn(s, i, true);
    }
}

static void stars_draw(Canvas* canvas, App* app) {
    StarsState* s = &app->s.stars;
    hh_fg(canvas, app);
    for(uint8_t i = 0; i < STARS_COUNT; i++) {
        int32_t sx = 64 + (int32_t)s->x[i] * 32 / s->z[i];
        int32_t sy = 32 + (int32_t)s->y[i] * 32 / s->z[i];
        // Les etoiles proches sont plus grosses
        hh_box(canvas, sx, sy, s->z[i] < 350 ? 2 : 1, s->z[i] < 350 ? 2 : 1);
    }
}

/* =====================================================================
 * Pluie de code
 * ===================================================================== */

static const char rain_chars[] = "0123456789ABCDEF<>*+=#$%&@?/";

static char rain_char(void) {
    return rain_chars[rand() % (sizeof(rain_chars) - 1)];
}

static void rain_reset_col(RainState* r, uint8_t col) {
    r->head[col] = (int8_t)(-(rand() % 10));
    r->len[col] = 3 + rand() % 5;
    r->div[col] = 1 + rand() % 3;
}

static void rain_enter(App* app) {
    RainState* r = &app->s.rain;
    for(uint8_t row = 0; row < RAIN_ROWS; row++) {
        for(uint8_t col = 0; col < RAIN_COLS; col++) r->grid[row][col] = rain_char();
    }
    for(uint8_t col = 0; col < RAIN_COLS; col++) rain_reset_col(r, col);
}

static void rain_tick(App* app) {
    RainState* r = &app->s.rain;
    for(uint8_t col = 0; col < RAIN_COLS; col++) {
        if(app->ticks % r->div[col]) continue;
        r->head[col]++;
        if(r->head[col] - r->len[col] >= RAIN_ROWS) rain_reset_col(r, col);
    }
    // Quelques caracteres changent en permanence
    for(uint8_t i = 0; i < 4; i++) {
        r->grid[rand() % RAIN_ROWS][rand() % RAIN_COLS] = rain_char();
    }
}

static void rain_draw(Canvas* canvas, App* app) {
    RainState* r = &app->s.rain;
    char ch[2] = {0, 0};
    canvas_set_font(canvas, FontBatteryPercent); // petite police 5x7
    for(uint8_t col = 0; col < RAIN_COLS; col++) {
        for(int8_t row = 0; row < RAIN_ROWS; row++) {
            if(row > r->head[col] || row <= r->head[col] - r->len[col]) continue;
            ch[0] = r->grid[row][col];
            hh_fg(canvas, app);
            if(row == r->head[col]) {
                // Tete de colonne en negatif : elle "brille"
                canvas_draw_box(canvas, col * 5 + 1, row * 8, 5, 8);
                hh_bg(canvas, app);
            }
            canvas_draw_str(canvas, col * 5 + 1, row * 8 + 7, ch);
        }
    }
}

/* =====================================================================
 * Tuyaux
 * ===================================================================== */

#define PIPE_E     0x01 // segment vers la case de droite
#define PIPE_S     0x02 // segment vers la case du dessous
#define PIPE_JOINT 0x04 // coude
#define PIPE_USED  0x08

static const int8_t dir_dx[4] = {0, 1, 0, -1}; // N, E, S, O
static const int8_t dir_dy[4] = {-1, 0, 1, 0};

static void pipes_start(App* app) {
    PipesState* p = &app->s.pipes;
    for(uint8_t tries = 0; tries < 30; tries++) {
        int8_t x = rand() % PIPES_W;
        int8_t y = rand() % PIPES_H;
        if(p->cell[y][x] & PIPE_USED) continue;
        p->x = x;
        p->y = y;
        p->dir = rand() % 4;
        p->cell[y][x] |= PIPE_USED | PIPE_JOINT;
        p->filled++;
        return;
    }
    p->pause = 40; // plus de place : on admire, puis on efface
}

static bool pipes_free(PipesState* p, uint8_t dir) {
    int8_t x = p->x + dir_dx[dir];
    int8_t y = p->y + dir_dy[dir];
    if(x < 0 || x >= PIPES_W || y < 0 || y >= PIPES_H) return false;
    return !(p->cell[y][x] & PIPE_USED);
}

static void pipes_tick(App* app) {
    PipesState* p = &app->s.pipes;

    if(p->pause) {
        if(--p->pause == 0) {
            memset(p, 0, sizeof(PipesState));
            pipes_start(app);
        }
        return;
    }
    if(p->filled > PIPES_W * PIPES_H * 6 / 10) {
        p->pause = 40;
        return;
    }

    // Direction : tout droit le plus souvent, sinon un coude
    uint8_t turn = (rand() % 2) ? 1 : 3;
    uint8_t options[3] = {p->dir, (p->dir + turn) % 4, (p->dir + turn + 2) % 4};
    if(rand() % 4 == 0) {
        options[0] = options[1];
        options[1] = p->dir;
    }
    for(uint8_t i = 0; i < 3; i++) {
        uint8_t dir = options[i];
        if(!pipes_free(p, dir)) continue;

        int8_t nx = p->x + dir_dx[dir];
        int8_t ny = p->y + dir_dy[dir];
        if(dir == 1) p->cell[p->y][p->x] |= PIPE_E;
        if(dir == 3) p->cell[ny][nx] |= PIPE_E;
        if(dir == 2) p->cell[p->y][p->x] |= PIPE_S;
        if(dir == 0) p->cell[ny][nx] |= PIPE_S;
        if(dir != p->dir) p->cell[p->y][p->x] |= PIPE_JOINT;

        p->x = nx;
        p->y = ny;
        p->dir = dir;
        p->cell[ny][nx] |= PIPE_USED;
        p->filled++;
        return;
    }

    // Coince : on bouche le tuyau et on en demarre un autre
    p->cell[p->y][p->x] |= PIPE_JOINT;
    pipes_start(app);
}

static void pipes_draw(Canvas* canvas, App* app) {
    PipesState* p = &app->s.pipes;
    hh_fg(canvas, app);
    for(uint8_t y = 0; y < PIPES_H; y++) {
        for(uint8_t x = 0; x < PIPES_W; x++) {
            uint8_t cell = p->cell[y][x];
            if(!cell) continue;
            int32_t px = x * 4 + 1;
            int32_t py = y * 4 + 1;
            if(cell & PIPE_E) canvas_draw_box(canvas, px, py, 6, 2);
            if(cell & PIPE_S) canvas_draw_box(canvas, px, py, 2, 6);
            if(cell & PIPE_JOINT) canvas_draw_box(canvas, px - 1, py - 1, 4, 4);
        }
    }
    if(!p->pause) canvas_draw_box(canvas, p->x * 4, p->y * 4, 4, 4);
}

/* =====================================================================
 * Labyrinthe 3D en fil de fer
 * ===================================================================== */

#define MAZE_VISITED 0x10

static void maze_generate(App* app) {
    MazeState* m = &app->s.maze;
    uint8_t stack[MAZE_SIZE * MAZE_SIZE];
    uint8_t sp = 0;

    memset(m, 0, sizeof(MazeState));
    memset(m->walls, 0x0F, sizeof(m->walls)); // 4 murs partout : N=1, E=2, S=4, O=8
    m->walls[0][0] |= MAZE_VISITED;
    stack[sp++] = 0;

    // Parcours en profondeur : on creuse vers un voisin pas encore visite
    while(sp) {
        uint8_t x = stack[sp - 1] % MAZE_SIZE;
        uint8_t y = stack[sp - 1] / MAZE_SIZE;
        uint8_t options[4];
        uint8_t count = 0;
        for(uint8_t dir = 0; dir < 4; dir++) {
            int8_t nx = x + dir_dx[dir];
            int8_t ny = y + dir_dy[dir];
            if(nx < 0 || nx >= MAZE_SIZE || ny < 0 || ny >= MAZE_SIZE) continue;
            if(!(m->walls[ny][nx] & MAZE_VISITED)) options[count++] = dir;
        }
        if(!count) {
            sp--;
            continue;
        }
        uint8_t dir = options[rand() % count];
        uint8_t nx = x + dir_dx[dir];
        uint8_t ny = y + dir_dy[dir];
        m->walls[y][x] &= ~(1 << dir);
        m->walls[ny][nx] &= ~(1 << ((dir + 2) % 4));
        m->walls[ny][nx] |= MAZE_VISITED;
        stack[sp++] = ny * MAZE_SIZE + nx;
    }

    // Depart en haut a gauche, face a une ouverture
    m->dir = (m->walls[0][0] & 0x02) ? 2 : 1;
}

static void maze_tick(App* app) {
    MazeState* m = &app->s.maze;
    if(app->ticks % 5) return;

    // Regle de la main droite
    uint8_t walls = m->walls[m->y][m->x];
    uint8_t right = (m->dir + 1) % 4;
    if(!m->turned && !(walls & (1 << right))) {
        m->dir = right;
        m->turned = true;
    } else if(!(walls & (1 << m->dir))) {
        m->x += dir_dx[m->dir];
        m->y += dir_dy[m->dir];
        m->turned = false;
        m->steps++;
        // Sortie atteinte (ou promenade trop longue) : nouveau labyrinthe
        if((m->x == MAZE_SIZE - 1 && m->y == MAZE_SIZE - 1) || m->steps > 200) {
            maze_generate(app);
        }
    } else {
        m->dir = (m->dir + 3) % 4;
        m->turned = true;
    }
}

static const uint8_t maze_left[6] = {0, 22, 38, 49, 56, 60};
static const uint8_t maze_top[6] = {0, 11, 19, 25, 28, 30};

static void maze_draw(Canvas* canvas, App* app) {
    MazeState* m = &app->s.maze;
    uint8_t left = (m->dir + 3) % 4;
    uint8_t right = (m->dir + 1) % 4;

    hh_fg(canvas, app);
    for(uint8_t depth = 0; depth < 5; depth++) {
        int8_t cx = m->x + dir_dx[m->dir] * depth;
        int8_t cy = m->y + dir_dy[m->dir] * depth;
        if(cx < 0 || cx >= MAZE_SIZE || cy < 0 || cy >= MAZE_SIZE) break;
        uint8_t walls = m->walls[cy][cx];

        int32_t l0 = maze_left[depth], l1 = maze_left[depth + 1];
        int32_t t0 = maze_top[depth], t1 = maze_top[depth + 1];
        int32_t r0 = HH_W - 1 - l0, r1 = HH_W - 1 - l1;
        int32_t b0 = HH_H - 1 - t0, b1 = HH_H - 1 - t1;

        if(walls & (1 << left)) {
            canvas_draw_line(canvas, l0, t0, l1, t1);
            canvas_draw_line(canvas, l0, b0, l1, b1);
        } else {
            // Couloir lateral : on voit son mur du fond
            canvas_draw_line(canvas, l0, t1, l1, t1);
            canvas_draw_line(canvas, l0, b1, l1, b1);
            if(depth) canvas_draw_line(canvas, l0, t0, l0, b0);
        }
        canvas_draw_line(canvas, l1, t1, l1, b1);

        if(walls & (1 << right)) {
            canvas_draw_line(canvas, r0, t0, r1, t1);
            canvas_draw_line(canvas, r0, b0, r1, b1);
        } else {
            canvas_draw_line(canvas, r0, t1, r1, t1);
            canvas_draw_line(canvas, r0, b1, r1, b1);
            if(depth) canvas_draw_line(canvas, r0, t0, r0, b0);
        }
        canvas_draw_line(canvas, r1, t1, r1, b1);

        if(walls & (1 << m->dir)) {
            // Mur en face : on ferme la perspective
            canvas_draw_line(canvas, l1, t1, r1, t1);
            canvas_draw_line(canvas, l1, b1, r1, b1);
            break;
        }
    }
}

/* =====================================================================
 * Disquettes volantes
 * ===================================================================== */

#define FLOPPY_SIZE 15

static const uint16_t floppy_sprite[FLOPPY_SIZE] = {
    0x7FFC, // #############..
    0x4FE6, // #..#######..##.
    0x4F27, // #..####..#..###
    0x4F25, // #..####..#..#.#
    0x4FE5, // #..#######..#.#
    0x4001, // #.............#
    0x4001, // #.............#
    0x5FFD, // #.###########.#
    0x5005, // #.#.........#.#
    0x57F5, // #.#.#######.#.#
    0x5005, // #.#.........#.#
    0x57C5, // #.#.#####...#.#
    0x5005, // #.#.........#.#
    0x5FFD, // #.###########.#
    0x7FFF, // ###############
};

static void floppy_spawn(FloppyState* f, uint8_t i, bool anywhere) {
    // Coordonnees en quarts de pixel ; les disquettes arrivent par la droite ou le haut
    if(anywhere) {
        f->x[i] = (int16_t)((rand() % (HH_W + 40)) * 4);
        f->y[i] = (int16_t)((rand() % (HH_H + 20) - 20) * 4);
    } else if(rand() % 2) {
        f->x[i] = (int16_t)((HH_W + rand() % 20) * 4);
        f->y[i] = (int16_t)((rand() % HH_H - 20) * 4);
    } else {
        f->x[i] = (int16_t)((40 + rand() % (HH_W - 20)) * 4);
        f->y[i] = (int16_t)(-(FLOPPY_SIZE + rand() % 20) * 4);
    }
    f->speed[i] = 3 + rand() % 5;
}

static void floppy_enter(App* app) {
    for(uint8_t i = 0; i < FLOPPY_COUNT; i++) floppy_spawn(&app->s.floppy, i, true);
}

static void floppy_tick(App* app) {
    FloppyState* f = &app->s.floppy;
    for(uint8_t i = 0; i < FLOPPY_COUNT; i++) {
        f->x[i] -= f->speed[i];
        f->y[i] += f->speed[i] / 2;
        if(f->x[i] < -FLOPPY_SIZE * 4 || f->y[i] > HH_H * 4) floppy_spawn(f, i, false);
    }
}

static void floppy_draw(Canvas* canvas, App* app) {
    FloppyState* f = &app->s.floppy;

    // Quelques etoiles fixes en fond
    hh_fg(canvas, app);
    for(uint8_t i = 0; i < 24; i++) {
        canvas_draw_dot(canvas, (i * 53 + 17) % HH_W, (i * 29 + 5) % HH_H);
    }

    for(uint8_t i = 0; i < FLOPPY_COUNT; i++) {
        int32_t x = f->x[i] / 4;
        int32_t y = f->y[i] / 4;
        hh_bg(canvas, app);
        hh_box(canvas, x, y, FLOPPY_SIZE, FLOPPY_SIZE);
        hh_fg(canvas, app);
        hh_sprite(canvas, x, y, floppy_sprite, FLOPPY_SIZE, FLOPPY_SIZE);
    }
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void savers_enter(App* app) {
    switch(app->mode) {
    case ModeStars:
        stars_enter(app);
        break;
    case ModeRain:
        rain_enter(app);
        break;
    case ModePipes:
        pipes_start(app);
        break;
    case ModeMaze:
        maze_generate(app);
        break;
    case ModeFloppy:
        floppy_enter(app);
        break;
    default:
        break;
    }
}

void savers_tick(App* app) {
    switch(app->mode) {
    case ModeStars:
        stars_tick(app);
        break;
    case ModeRain:
        rain_tick(app);
        break;
    case ModePipes:
        pipes_tick(app);
        break;
    case ModeMaze:
        maze_tick(app);
        break;
    case ModeFloppy:
        floppy_tick(app);
        break;
    default:
        break;
    }
}

void savers_draw(Canvas* canvas, App* app) {
    switch(app->mode) {
    case ModeStars:
        stars_draw(canvas, app);
        break;
    case ModeRain:
        rain_draw(canvas, app);
        break;
    case ModePipes:
        pipes_draw(canvas, app);
        break;
    case ModeMaze:
        maze_draw(canvas, app);
        break;
    case ModeFloppy:
        floppy_draw(canvas, app);
        break;
    default:
        break;
    }
}

void savers_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;

    if(app->mode == ModeStars && key == InputKeyUp) {
        if(app->s.stars.speed < 6) app->s.stars.speed++;
    } else if(app->mode == ModeStars && key == InputKeyDown) {
        if(app->s.stars.speed > 1) app->s.stars.speed--;
    } else if(key == InputKeyOk && type == InputTypeShort) {
        Mode mode = app->mode;
        memset(&app->s, 0, sizeof(app->s));
        app->ticks = 0;
        app->mode = mode;
        savers_enter(app);
    }
}
