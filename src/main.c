/*
 * Hello SDL: one source file that runs unchanged on Windows, iOS and Android.
 *
 * Tap or click to add a bouncing box.
 *
 * There is no main() here. With SDL_MAIN_USE_CALLBACKS, SDL owns the main loop
 * and calls the four SDL_App* functions below. That matters on mobile, where
 * the operating system (not the app) drives the loop, and it is why this file
 * needs no per-platform code.
 */

#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#define MAX_BOXES 256
#define BOX_SIZE 48.0f
#define MARGIN 16.0f
#define MAX_TEXT_SCALE 2.0f

typedef struct Box {
    float x, y;   /* top-left corner */
    float vx, vy; /* velocity, per second */
    SDL_Color color;
} Box;

typedef struct App {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Uint64 last_tick_ns;
    Box boxes[MAX_BOXES];
    int box_count;
} App;

static const SDL_Color palette[] = {
    { 239, 71, 111, 255 },
    { 255, 209, 102, 255 },
    { 6, 214, 160, 255 },
    { 17, 138, 178, 255 },
    { 155, 93, 229, 255 },
};

static void add_box(App *app, float center_x, float center_y)
{
    if (app->box_count == MAX_BOXES) {
        return;
    }

    const float angle = SDL_randf() * 2.0f * SDL_PI_F;
    const float speed = 120.0f + SDL_randf() * 180.0f;

    Box *box = &app->boxes[app->box_count++];
    box->x = center_x - BOX_SIZE / 2.0f;
    box->y = center_y - BOX_SIZE / 2.0f;
    box->vx = SDL_cosf(angle) * speed;
    box->vy = SDL_sinf(angle) * speed;
    box->color = palette[SDL_rand((Sint32)SDL_arraysize(palette))];
}

/*
 * Screens differ a lot in pixel density: a phone packs about three times as
 * many pixels into an inch as a desktop monitor. Scaling the renderer by the
 * display scale lets everything below use density-independent units, so a box
 * is the same physical size everywhere.
 */
static float apply_display_scale(App *app)
{
    float scale = SDL_GetWindowDisplayScale(app->window);
    if (scale <= 0.0f) {
        scale = 1.0f;
    }
    SDL_SetRenderScale(app->renderer, scale, scale);
    return scale;
}

/* Moves one coordinate and bounces it off the ends of [min, max]. */
static void move_and_bounce(float *position, float *velocity, float min, float max, float dt)
{
    if (max < min) {
        max = min;
    }

    *position += *velocity * dt;
    if (*position < min) {
        *position = min;
        *velocity = SDL_fabsf(*velocity);
    } else if (*position > max) {
        *position = max;
        *velocity = -SDL_fabsf(*velocity);
    }
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    SDL_SetAppMetadata("Hello SDL", "1.0.0", "com.example.hellosdl");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    App *app = SDL_calloc(1, sizeof(*app));
    if (!app) {
        return SDL_APP_FAILURE;
    }
    *appstate = app;

    /* The size only matters on desktop. On a phone the window fills the screen. */
    if (!SDL_CreateWindowAndRenderer("Hello SDL", 960, 540,
                                     SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                     &app->window, &app->renderer)) {
        SDL_Log("Could not create the window: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderVSync(app->renderer, 1);

    /* Start with a few boxes in the middle of the screen. */
    const float scale = apply_display_scale(app);
    int width = 0, height = 0;
    SDL_GetRenderOutputSize(app->renderer, &width, &height);
    for (int i = 0; i < 5; i++) {
        add_box(app, (float)width / scale / 2.0f, (float)height / scale / 2.0f);
    }

    app->last_tick_ns = SDL_GetTicksNS();
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    App *app = appstate;

    switch (event->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;

    case SDL_EVENT_KEY_DOWN:
        if (event->key.key == SDLK_ESCAPE) {
            return SDL_APP_SUCCESS;
        }
        break;

    case SDL_EVENT_FINGER_DOWN:
        /* Finger positions arrive as 0..1 fractions of the window. This turns
           them into the renderer's coordinates, display scale included. */
        SDL_ConvertEventToRenderCoordinates(app->renderer, event);
        add_box(app, event->tfinger.x, event->tfinger.y);
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        /* SDL also reports each touch as a fake mouse click, so that
           mouse-only apps work on phones. Skip those: the touch was already
           handled above. */
        if (event->button.which != SDL_TOUCH_MOUSEID) {
            SDL_ConvertEventToRenderCoordinates(app->renderer, event);
            add_box(app, event->button.x, event->button.y);
        }
        break;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    App *app = appstate;
    SDL_Renderer *renderer = app->renderer;

    /* Seconds since the last frame, capped so the boxes do not teleport after
       the app has been in the background. */
    const Uint64 now_ns = SDL_GetTicksNS();
    const float dt = SDL_min((float)(now_ns - app->last_tick_ns) / 1e9f, 0.1f);
    app->last_tick_ns = now_ns;

    const float scale = apply_display_scale(app);

    /* The safe area is the part of the screen not covered by a notch, rounded
       corners or system bars. On desktop it is simply the whole window. */
    SDL_Rect safe_area;
    SDL_GetRenderSafeArea(renderer, &safe_area);
    const SDL_FRect safe = {
        (float)safe_area.x, (float)safe_area.y, (float)safe_area.w, (float)safe_area.h
    };

    for (int i = 0; i < app->box_count; i++) {
        Box *box = &app->boxes[i];
        move_and_bounce(&box->x, &box->vx, safe.x, safe.x + safe.w - BOX_SIZE, dt);
        move_and_bounce(&box->y, &box->vy, safe.y, safe.y + safe.h - BOX_SIZE, dt);
    }

    /* Draw edge to edge, with the safe area slightly lighter. */
    SDL_SetRenderDrawColor(renderer, 13, 17, 23, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 27, 34, 45, 255);
    SDL_RenderFillRect(renderer, &safe);

    for (int i = 0; i < app->box_count; i++) {
        const Box *box = &app->boxes[i];
        const SDL_FRect rect = { box->x, box->y, BOX_SIZE, BOX_SIZE };
        SDL_SetRenderDrawColor(renderer, box->color.r, box->color.g, box->color.b, 255);
        SDL_RenderFillRect(renderer, &rect);
    }

    /* SDL's built-in debug font is 8 pixels square, so magnify it. A phone
       held upright is narrow, though, so never past what fits the width. */
    static const char hint[] = "Tap or click to add a box";
    const float hint_width = (float)SDL_strlen(hint) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    const float text_scale = SDL_clamp((safe.w - 2.0f * MARGIN) / hint_width, 1.0f, MAX_TEXT_SCALE);
    const float text_x = (safe.x + MARGIN) / text_scale;
    const float text_y = (safe.y + MARGIN) / text_scale;
    SDL_SetRenderScale(renderer, scale * text_scale, scale * text_scale);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugTextFormat(renderer, text_x, text_y, "Hello from %s!", SDL_GetPlatform());
    SDL_SetRenderDrawColor(renderer, 160, 170, 185, 255);
    SDL_RenderDebugText(renderer, text_x, text_y + 14.0f, hint);

    /* Put the scale back. SDL_ConvertEventToRenderCoordinates() uses whatever
       scale is current when the next input event arrives. */
    SDL_SetRenderScale(renderer, scale, scale);

    SDL_RenderPresent(renderer);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)result;

    /* SDL destroys the window and renderer and shuts itself down after this. */
    SDL_free(appstate);
}
