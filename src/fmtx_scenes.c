#include "fmtx_scenes.h"
#include "fmtx_anim.h"

#include <furi_hal.h>
#include <gui/elements.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <storage/storage.h>

enum {
    AboutPageLogo,
    AboutPageText,
};

enum {
    AboutSocialWebsite,
    AboutSocialInstagram,
    AboutSocialTiktok,
    AboutSocialGithub,
    AboutSocialYoutube,
};

typedef struct {
    uint8_t top;
    uint8_t bottom;
} AboutSocial;

typedef struct {
    uint8_t sequence_index;
} AboutModel;

enum {
    AboutTextWebsite,
    AboutTextAtYo3gnd = AboutTextWebsite + sizeof("www.yo3gnd.ro"),
    AboutTextYo3gnd = AboutTextAtYo3gnd + sizeof("@yo3gnd"),
    AboutTextWebsiteLabel = AboutTextYo3gnd + sizeof("yo3gnd"),
    AboutTextInstagram = AboutTextWebsiteLabel + sizeof("website"),
    AboutTextTiktok = AboutTextInstagram + sizeof("instagram"),
    AboutTextGithub = AboutTextTiktok + sizeof("tiktok"),
    AboutTextYoutube = AboutTextGithub + sizeof("github.com"),
};

static const uint8_t about_logo[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0xf8, 0x1f, 0x00,
    0x00, 0xfe, 0x7f, 0x00, 0x00, 0x06, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00,
    0x00, 0xf8, 0x1f, 0x00, 0x00, 0x38, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xc0, 0x03, 0x00, 0x00, 0x60, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x80, 0x01, 0x00, 0x00, 0xc0, 0x03, 0x00, 0x46, 0xc4, 0x23, 0x62, 0x46, 0x8c, 0x31, 0x62,
    0xc6, 0x0c, 0x30, 0x63, 0xc6, 0x18, 0x18, 0x63, 0xc6, 0x31, 0x8c, 0x63, 0x8c, 0x01, 0x80, 0x31,
    0x0c, 0x03, 0xc0, 0x30, 0x1e, 0x06, 0x60, 0x78, 0x3f, 0x04, 0x20, 0xfc, 0x31, 0x00, 0x00, 0x8c,
    0xe0, 0x00, 0x00, 0x07, 0xc0, 0x01, 0x80, 0x03, 0x80, 0x01, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00,
};

static const uint8_t about_callsign[] = {
    0x03, 0xc3, 0x0f, 0xfc, 0xc0, 0x0f, 0x03, 0xf3, 0x03, 0x03, 0xc3, 0x0f, 0xfc, 0xc0, 0x0f, 0x03,
    0xf3, 0x03, 0x03, 0x33, 0x30, 0x03, 0x33, 0x30, 0x03, 0x33, 0x0c, 0x03, 0x33, 0x30, 0x03, 0x33,
    0x30, 0x03, 0x33, 0x0c, 0xcc, 0x30, 0x30, 0x00, 0x33, 0x00, 0x0f, 0x33, 0x30, 0xcc, 0x30, 0x30,
    0x00, 0x33, 0x00, 0x0f, 0x33, 0x30, 0xcc, 0x30, 0x30, 0xf0, 0x30, 0x00, 0x33, 0x33, 0x30, 0xcc,
    0x30, 0x30, 0xf0, 0x30, 0x00, 0x33, 0x33, 0x30, 0x30, 0x30, 0x30, 0x00, 0x33, 0x3f, 0xc3, 0x33,
    0x30, 0x30, 0x30, 0x30, 0x00, 0x33, 0x3f, 0xc3, 0x33, 0x30, 0x30, 0x30, 0x30, 0x00, 0x33, 0x30,
    0x03, 0x33, 0x30, 0x30, 0x30, 0x30, 0x00, 0x33, 0x30, 0x03, 0x33, 0x30, 0x30, 0x30, 0x30, 0x03,
    0x33, 0x30, 0x03, 0x33, 0x0c, 0x30, 0x30, 0x30, 0x03, 0x33, 0x30, 0x03, 0x33, 0x0c, 0x30, 0xc0,
    0x0f, 0xfc, 0xc0, 0x0f, 0x03, 0xf3, 0x03, 0x30, 0xc0, 0x0f, 0xfc, 0xc0, 0x0f, 0x03, 0xf3, 0x03,
};

static const char about_social_text[] = "www.yo3gnd.ro\0"
                                        "@yo3gnd\0"
                                        "yo3gnd\0"
                                        "website\0"
                                        "instagram\0"
                                        "tiktok\0"
                                        "github.com\0"
                                        "youtube";

static const AboutSocial about_socials[] = {
    [AboutSocialWebsite] = {AboutTextWebsite, AboutTextWebsiteLabel},
    [AboutSocialInstagram] = {AboutTextAtYo3gnd, AboutTextInstagram},
    [AboutSocialTiktok] = {AboutTextAtYo3gnd, AboutTextTiktok},
    [AboutSocialGithub] = {AboutTextYo3gnd, AboutTextGithub},
    [AboutSocialYoutube] = {AboutTextAtYo3gnd, AboutTextYoutube},
};

static const uint8_t about_social_sequence[] = {
    AboutSocialWebsite,
    AboutSocialInstagram,
    AboutSocialTiktok,
    AboutSocialWebsite,
    AboutSocialInstagram,
    AboutSocialTiktok,
    AboutSocialGithub,
    AboutSocialYoutube,
};

const char abttext[] =
    "Version: 0.1.0\n"
    "Built by Richard, YO3GND, a ham radio operator who enjoys embedded engineering and DSP.\n\n"
    "This began as a Morse Flipper spike: send audio to a Baofeng without an audio lead. It worked, so it became its own thing.\n\n"
    "A first-order sigma-delta modulator turns PCM into one-bit PDM. Each bit selects a CC1101 FSK deviation, approximating narrowband FM audio.\n\n"
    "The CC1101 is not an audio transmitter. Its carrier can wander during long transmissions; receiver AFC and bandwidth tolerate some drift. FM capture does not fix it.";

static void about_draw(Canvas* canvas, void* model) {
    AboutModel* about = model;
    const AboutSocial* social = &about_socials[about_social_sequence[about->sequence_index]];

    canvas_clear(canvas);
    canvas_draw_xbm(canvas, 4, 16, 32, 32, about_logo);
    canvas_draw_xbm(canvas, 45, 8, 70, 16, about_callsign);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 82, 37, AlignCenter, AlignBottom, about_social_text + social->top);
    canvas_draw_str_aligned(
        canvas, 82, 50, AlignCenter, AlignBottom, about_social_text + social->bottom);
    elements_button_right(canvas, "Next");
}

static bool about_input(InputEvent* event, void* ctx) {
    App* app = ctx;
    if(!event || event->type != InputTypeShort || event->key != InputKeyRight) return false;
    view_dispatcher_send_custom_event(app->dispatcher, FmtxAboutNext);

    return true;
}

static void about_begin(App* app) {
    DateTime now;
    AboutModel* model = view_get_model(app->playback_view);

    furi_hal_rtc_get_datetime(&now);
    model->sequence_index = now.day % COUNT_OF(about_social_sequence);
    view_commit_model(app->playback_view, false);
}

static void about_rotate(App* app) {
    AboutModel* model = view_get_model(app->playback_view);

    model->sequence_index++;
    if(model->sequence_index >= COUNT_OF(about_social_sequence)) model->sequence_index = 0;
    view_commit_model(app->playback_view, true);
}

static void about_show_logo(App* app) {
    scene_manager_set_scene_state(app->scene_manager, ScAbout, AboutPageLogo);
    app->screen_started = furi_get_tick();
    view_dispatcher_switch_to_view(app->dispatcher, VPlay);
}

static void draw_filename(Canvas* canvas, const PlayModel* model, const char* title) {
    uint16_t width = canvas_string_width(canvas, title);
    if(width <= 124U) {
        canvas_draw_str_aligned(canvas, 64, 32, AlignCenter, AlignCenter, title);
        return;
    }

    uint32_t scroll = model->scroll > 10U ? model->scroll - 10U : 0U;
    scroll %= width + 16U;
    int32_t x = 2 - (int32_t)scroll;
    canvas_draw_str_aligned(canvas, x, 32, AlignLeft, AlignCenter, title);
    canvas_draw_str_aligned(canvas, x + width + 16, 32, AlignLeft, AlignCenter, title);
}

static void drawtriangle(Canvas* canvas, int32_t x, int32_t y, bool up) {
    for(int32_t i = 0; i < 4; i++) {
        int32_t n = up ? i : 3 - i;
        canvas_draw_line(canvas, x - n, y + i, x + n, y + i);
    }
}

void playdraw(Canvas* canvas, void* model) {
    PlayModel* m = model;
    char elapsed[12];
    char frequency[20];
    char g[16];
    char f[20];
    char u[10];
    const char* title = m->filename;
    uint32_t secs = m->elapsed_ms / 1000U;
    uint32_t khz;
    if(m->usb) {
        snprintf(g, sizeof(g), "%u%s", m->gain / 2, m->gain & 1 ? ".5x" : "x");
        snprintf(f, sizeof(f), "filt %s", m->filter ? "on" : "off");
        snprintf(u, sizeof(u), "usb:%s", m->usb_ok ? "ok" : "no");
        canvas_clear(canvas);
        canvas_set_font(canvas, FontSecondary);
        drawtriangle(canvas, 5, 55, true);
        canvas_draw_str(canvas, 12, 62, g);
        canvas_draw_str_aligned(canvas, 64, 62, AlignCenter, AlignBottom, u);
        drawtriangle(canvas, 119 - canvas_string_width(canvas, f), 55, false);
        canvas_draw_str_aligned(canvas, 126, 62, AlignRight, AlignBottom, f);
        return;
    }
    if(m->tx && txdraw(canvas, m->elapsed_ms)) return;
    if(m->paused) {
        uint32_t phase = m->pause_ms % 1200U;
        title = phase < 500U ? m->filename : phase < 700U ? "" : phase < 1000U ? "pause" : "";
    }
    snprintf(
        elapsed,
        sizeof(elapsed),
        "%02lu:%02lu",
        (unsigned long)(secs / 60U),
        (unsigned long)(secs % 60U));
    khz = (m->frequency_hz + 500U) / 1000U;
    snprintf(
        frequency,
        sizeof(frequency),
        "%lu.%03lu MHz",
        (unsigned long)(khz / 1000U),
        (unsigned long)(khz % 1000U));
    snprintf(g, sizeof(g), "%u%s", m->gain / 2, m->gain & 1 ? ".5x" : "x");
    snprintf(f, sizeof(f), "filt %s", m->filter ? "on" : "off");
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 8, AlignCenter, AlignBottom, "github.com/yo3gnd/fmtx");
    canvas_draw_str_aligned(canvas, 64, 24, AlignCenter, AlignBottom, elapsed);
    canvas_set_font(canvas, FontPrimary);
    draw_filename(canvas, m, title);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 48, AlignCenter, AlignBottom, frequency);
    drawtriangle(canvas, 5, 55, true);
    canvas_draw_str(canvas, 12, 62, g);
    canvas_draw_str_aligned(
        canvas, 58, 62, AlignCenter, AlignBottom, m->repeat_one ? "[1]" : m->shuffle ? "[RND]" : "[ALL]");
    drawtriangle(canvas, 119 - canvas_string_width(canvas, f), 55, false);
    canvas_draw_str_aligned(canvas, 126, 62, AlignRight, AlignBottom, f);
}

static void spdraw(Canvas* c, void* x) {
    PlayModel* m = x;
    txpic(c, m->elapsed_ms / furi_ms_to_ticks(500U));
}

static bool ismp3(const char* x) {
    size_t n = strlen(x);
    if(n < 4U || x[n - 4U] != '.') return false;

    return (x[n - 3U] | 0x20) == 'm' && (x[n - 2U] | 0x20) == 'p' && x[n - 1U] == '3';
}

static bool startsong(App* app, bool paused) {
    PlayReq req;
    PlayModel* m = view_get_model(app->playback_view);
    const char* path = furi_string_get_cstr(app->path);
    const char* slash = strrchr(path, '/');
    bool ok;
    txrand();
    fmtx_playback_request_init(&req, path, app->frequency_hz);
    ok = paused ? fmtx_playback_start_paused(app->playback, &req) :
                  fmtx_playback_start(app->playback, &req);
    m->elapsed_ms = fmtx_playback_position_ms(app->playback);
    m->pause_ms = 0;
    m->frequency_hz = app->frequency_hz;
    m->scroll = 0;
    m->gain = fmtx_playback_gain(app->playback);
    m->filter = fmtx_playback_filter_enabled(app->playback);
    m->tx = fmtx_playback_is_transmitting(app->playback);
    m->paused = ok && fmtx_playback_is_paused(app->playback);
    m->usb = false;
    m->repeat_one = app->repeat_one;
    m->shuffle = app->shuffle;
    strlcpy(m->filename, slash ? slash + 1 : path, sizeof(m->filename));
    if(m->paused) app->pause_started = furi_get_tick();
    view_commit_model(app->playback_view, true);

    return ok;
}

typedef struct {
    char folder[256];
    char current[256];
    char name[256];
    char first[256];
    char last[256];
    char prev[256];
    char next[256];
    char rand_pick[256];
    char chosen[256];
    char path[256];
} MoveBuf;

static bool movesong(App* app, int move) {
    MoveBuf* b = calloc(1, sizeof(MoveBuf));
    const char* selected = furi_string_get_cstr(app->path);
    char* slash;
    Storage* storage;
    File* dir;
    bool opened;
    FileInfo info;
    uint32_t other_count = 0U;
    int n;

    if(!b) return false;
    if(strlcpy(b->folder, selected, sizeof(b->folder)) >= sizeof(b->folder)) {
        free(b);
        return false;
    }
    slash = strrchr(b->folder, '/');
    if(!slash || slash == b->folder) {
        free(b);
        return false;
    }
    strlcpy(b->current, slash + 1, sizeof(b->current));
    *slash = 0;
    fmtx_playback_stop_keep_rf(app->playback);
    storage = furi_record_open(RECORD_STORAGE);
    dir = storage ? storage_file_alloc(storage) : NULL;
    opened = dir && storage_dir_open(dir, b->folder);
    // Neighbours + wrap targets + uniform random pick (reservoir sampling, O(1) RAM).
    while(opened && storage_dir_read(dir, &info, b->name, sizeof(b->name))) {
        if((info.flags & FSF_DIRECTORY) || !ismp3(b->name)) continue;
        if(!b->first[0] || strcmp(b->name, b->first) < 0)
            strlcpy(b->first, b->name, sizeof(b->first));
        if(!b->last[0] || strcmp(b->name, b->last) > 0)
            strlcpy(b->last, b->name, sizeof(b->last));
        if(strcmp(b->name, b->current) < 0 && (!b->prev[0] || strcmp(b->name, b->prev) > 0))
            strlcpy(b->prev, b->name, sizeof(b->prev));
        if(strcmp(b->name, b->current) > 0 && (!b->next[0] || strcmp(b->name, b->next) < 0))
            strlcpy(b->next, b->name, sizeof(b->next));
        if(app->shuffle && strcmp(b->name, b->current) != 0) {
            other_count++;
            if((furi_hal_random_get() % other_count) == 0U)
                strlcpy(b->rand_pick, b->name, sizeof(b->rand_pick));
        }
    }
    if(dir) {
        storage_dir_close(dir);
        storage_file_free(dir);
    }
    if(storage) furi_record_close(RECORD_STORAGE);
    if(!b->first[0]) {
        free(b);
        return startsong(app, false);
    }
    if(app->shuffle && b->rand_pick[0]) {
        strlcpy(b->chosen, b->rand_pick, sizeof(b->chosen));
    } else {
        strlcpy(
            b->chosen,
            move < 0 ? (b->prev[0] ? b->prev : b->last) : (b->next[0] ? b->next : b->first),
            sizeof(b->chosen));
    }
    n = snprintf(b->path, sizeof(b->path), "%s/%s", b->folder, b->chosen);
    if(n >= 0 && (size_t)n < sizeof(b->path)) furi_string_set_str(app->path, b->path);
    free(b);

    return startsong(app, false);
}

bool playinput(InputEvent* ev, void* ctx) {
    App* app = ctx;
    PlayModel* m;
    if(!ev) return false;
    if(app->source == FmtxSourceUsb && ev->key != InputKeyUp && ev->key != InputKeyDown)
        return false;
    txcancel(fmtx_playback_position_ms(app->playback));
    if(ev->key == InputKeyLeft || ev->key == InputKeyRight) {
        if(ev->type == InputTypePress) {
            app->held_key = ev->key;
            app->hold_started = furi_get_tick();
            app->holding = true;
            app->hold_handled = false;
        } else if(ev->type == InputTypeLong || ev->type == InputTypeRepeat) {
            app->hold_handled = true;
            (void)fmtx_playback_seek_ms(
                app->playback, ev->key == InputKeyLeft ? -5000 : 5000);
            m = view_get_model(app->playback_view);
            m->elapsed_ms = fmtx_playback_position_ms(app->playback);
            m->tx = fmtx_playback_is_transmitting(app->playback);
            m->paused = fmtx_playback_is_paused(app->playback);
            view_commit_model(app->playback_view, true);
        } else if(ev->type == InputTypeRelease) {
            app->holding = false;
        } else if(ev->type == InputTypeShort) {
            if(!app->hold_handled) {
                app->error_streak = 0;
                (void)movesong(app, ev->key == InputKeyLeft ? -1 : 1);
            }
        } else {
            return false;
        }
        return true;
    }
    if(ev->key == InputKeyUp && ev->type == InputTypeLong) {
        if(app->source == FmtxSourceUsb) return false;
        app->repeat_one = !app->repeat_one;
        m = view_get_model(app->playback_view);
        m->repeat_one = app->repeat_one;
        view_commit_model(app->playback_view, true);
        return true;
    }
    if(ev->type != InputTypeShort) return false;
    m = view_get_model(app->playback_view);
    if(ev->key == InputKeyUp)
        m->gain = fmtx_playback_cycle_gain(app->playback);
    else if(ev->key == InputKeyDown)
        m->filter = fmtx_playback_toggle_filter(app->playback);
    else if(ev->key == InputKeyOk) {
        if(!fmtx_playback_toggle_pause(app->playback)) {
            view_commit_model(app->playback_view, false);
            return false;
        }
        m->paused = fmtx_playback_is_paused(app->playback);
        m->pause_ms = 0;
        if(m->paused) app->pause_started = furi_get_tick();
        m->elapsed_ms = fmtx_playback_position_ms(app->playback);
    } else {
        view_commit_model(app->playback_view, false);
        return false;
    }
    m->tx = fmtx_playback_is_transmitting(app->playback);
    view_commit_model(app->playback_view, true);
    return true;
}

void vfodraw(Canvas* canvas, void* model) {
    FmtxVfoViewModel* m = model;
    fmtx_vfo_draw(m->vfo, canvas);
}

bool vfoinput(InputEvent* ev, void* ctx) {
    App* app = ctx;
    FmtxVfoViewModel* m = view_get_model(app->vfo_view);
    bool ok = false;
    bool h = fmtx_vfo_input(m->vfo, ev, &ok);
    view_commit_model(app->vfo_view, h);
    if(ok) {
        app->frequency_hz = fmtx_vfo_frequency(app->vfo);
        fmtx_save_app_config(app);
        view_dispatcher_send_custom_event(app->dispatcher, FmtxVfoDone);
    }
    return h;
}

void abtback(GuiButtonType b, InputType t, void* ctx) {
    App* a = ctx;
    if(t == InputTypeShort && b == GuiButtonTypeLeft)
        view_dispatcher_send_custom_event(a->dispatcher, FmtxAboutBack);
}

static void menucb(void* ctx, uint32_t id) {
    App* app = ctx;
    view_dispatcher_send_custom_event(app->dispatcher, id);
}

static void pickfile(App* app) {
    DialogsFileBrowserOptions opts;
    FuriString* out = furi_string_alloc();
    FuriString* at = furi_string_alloc_set(EXT_PATH("apps_assets/fmtx"));
    dialog_file_browser_set_basic_options(&opts, ".mp3", NULL);
    opts.base_path = EXT_PATH("");
    opts.skip_assets = false;
    if(out && at && dialog_file_browser_show(app->dialogs, out, at, &opts))
        furi_string_set(app->path, out);
    if(at) furi_string_free(at);
    if(out) furi_string_free(out);
}

static void mainin(void* ctx) {
    App* app = ctx;
    submenu_set_header(app->menu, "FM TX");
    submenu_add_item(app->menu, "Start", MStart, menucb, app);
    submenu_add_item(app->menu, "Choose file", MFile, menucb, app);
    submenu_add_item(app->menu, "Settings", MSet, menucb, app);
    submenu_add_item(app->menu, "About", MAbout, menucb, app);
    submenu_set_selected_item(
        app->menu, scene_manager_get_scene_state(app->scene_manager, ScMain));
    view_dispatcher_switch_to_view(app->dispatcher, VMain);
}

static void spin(void* x) {
    App* a = x;
    PlayModel* m = view_get_model(a->playback_view);
    txrand();
    a->screen_started = furi_get_tick();
    m->elapsed_ms = 0;
    view_set_draw_callback(a->playback_view, spdraw);
    view_set_input_callback(a->playback_view, NULL);
    view_commit_model(a->playback_view, true);
    view_dispatcher_switch_to_view(a->dispatcher, VPlay);
}

static bool spev(void* x, SceneManagerEvent ev) {
    App* a = x;
    PlayModel* m;
    uint32_t t;
    if(ev.type != SceneManagerEventTypeTick) return false;
    t = furi_get_tick() - a->screen_started;

    if(t >= furi_ms_to_ticks(2500U)) {
        scene_manager_next_scene(a->scene_manager, ScMain);
        return true;
    }

    m = view_get_model(a->playback_view);
    m->elapsed_ms = t;
    view_commit_model(a->playback_view, true);

    return true;
}

static void spout(void* x) {
    App* a = x;
    view_set_draw_callback(a->playback_view, playdraw);
    view_set_input_callback(a->playback_view, playinput);
}

void btwarn_draw(Canvas* canvas, void* model) {
    BtWarnModel* m = model;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(
        canvas, 64, 2, AlignCenter, AlignTop, "Disable Bluetooth!");
    canvas_draw_line(canvas, 6, 14, 122, 14);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 64, 18, AlignCenter, AlignTop, "Disconnect phone BLE");
    canvas_draw_str_aligned(
        canvas, 64, 28, AlignCenter, AlignTop, "or TX will not start");
    if(m->holding) {
        uint8_t fill = (uint8_t)((m->progress * 96U) / 100U);
        canvas_draw_frame(canvas, 14, 40, 100, 9);
        if(fill > 0U) {
            canvas_draw_box(canvas, 16, 42, fill, 5);
        }
    } else {
        canvas_draw_str_aligned(
            canvas, 64, 40, AlignCenter, AlignTop, "Hold < 3s: don't show");
    }
    elements_button_left(canvas, "3s:Off");
    elements_button_center(canvas, "OK");
}

bool btwarn_input(InputEvent* ev, void* ctx) {
    App* app = ctx;
    if(!ev) return false;
    if(ev->key == InputKeyOk && ev->type == InputTypeShort) {
        view_dispatcher_send_custom_event(app->dispatcher, FmtxBtWarnOk);
        return true;
    }
    if(ev->key == InputKeyLeft) {
        if(ev->type == InputTypePress) {
            app->bt_warn_holding = true;
            app->bt_warn_hold_tick = furi_get_tick();
            with_view_model(
                app->bt_warn_view,
                BtWarnModel * m,
                {
                    m->holding = true;
                    m->progress = 0;
                },
                true);
        } else if(ev->type == InputTypeRelease) {
            app->bt_warn_holding = false;
            with_view_model(
                app->bt_warn_view,
                BtWarnModel * m,
                {
                    m->holding = false;
                    m->progress = 0;
                },
                true);
        }
        return true;
    }
    return false;
}

static void btwarnin(void* ctx) {
    App* app = ctx;
    app->bt_warn_holding = false;
    with_view_model(
        app->bt_warn_view,
        BtWarnModel * m,
        {
            m->holding = false;
            m->progress = 0;
        },
        true);
    view_dispatcher_switch_to_view(app->dispatcher, FmtxViewBtWarn);
}

static bool btwarnev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeCustom && ev.event == FmtxBtWarnOk) {
        app->bt_warn_holding = false;
        scene_manager_search_and_switch_to_another_scene(app->scene_manager, ScMain);
        return true;
    }
    if(ev.type == SceneManagerEventTypeTick && app->bt_warn_holding) {
        uint32_t elapsed = furi_get_tick() - app->bt_warn_hold_tick;
        uint32_t target = furi_ms_to_ticks(3000U);
        if(target == 0U) target = 1U;
        if(elapsed >= target) {
            app->bt_warn_holding = false;
            app->bt_warn_enabled = false;
            fmtx_bt_warn_save(false);
            scene_manager_search_and_switch_to_another_scene(app->scene_manager, ScMain);
            return true;
        }
        uint8_t pct = (uint8_t)((elapsed * 100U) / target);
        with_view_model(
            app->bt_warn_view,
            BtWarnModel * m,
            {
                m->holding = true;
                m->progress = pct;
            },
            true);
        return true;
    }
    if(ev.type == SceneManagerEventTypeBack) {
        view_dispatcher_stop(app->dispatcher);
        return true;
    }
    return false;
}

static void btwarnout(void* ctx) {
    App* app = ctx;
    app->bt_warn_holding = false;
    with_view_model(
        app->bt_warn_view,
        BtWarnModel * m,
        {
            m->holding = false;
            m->progress = 0;
        },
        false);
}

static void radiodialogcb(DialogExResult result, void* ctx) {
    App* app = ctx;
    if(result == DialogExResultCenter)
        view_dispatcher_send_custom_event(app->dispatcher, FmtxRadioDialogOk);
}

static void missingin(void* ctx) {
    App* app = ctx;
    dialog_ex_set_header(
        app->radio_dialog, "External transmitter", 64, 15, AlignCenter, AlignCenter);
    dialog_ex_set_text(app->radio_dialog, "not detected", 64, 35, AlignCenter, AlignCenter);
    dialog_ex_set_center_button_text(app->radio_dialog, "OK");
    dialog_ex_set_result_callback(app->radio_dialog, radiodialogcb);
    dialog_ex_set_context(app->radio_dialog, app);
    view_dispatcher_switch_to_view(app->dispatcher, FmtxViewRadioDialog);
}

static bool missingev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeCustom && ev.event == FmtxRadioDialogOk) {
        scene_manager_next_scene(app->scene_manager, ScPlay);
        return true;
    }
    if(ev.type == SceneManagerEventTypeBack) {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, ScMain);
        return true;
    }
    return false;
}

static void missingout(void* ctx) {
    App* app = ctx;
    dialog_ex_reset(app->radio_dialog);
}

static bool mainev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeBack) {
        view_dispatcher_stop(app->dispatcher);
        return true;
    }
    if(ev.type != SceneManagerEventTypeCustom) return false;
    if(ev.event == MStart) {
        fmtx_playback_set_radio(app->playback, app->transmitter);
        if(app->transmitter == FmtxRadioExternal &&
           !fmtx_playback_external_available(app->playback)) {
            fmtx_playback_set_radio(app->playback, FmtxRadioInternal);
            scene_manager_next_scene(app->scene_manager, FmtxSceneRadioMissing);
        } else
            scene_manager_next_scene(app->scene_manager, ScPlay);
    } else if(ev.event == MFile)
        pickfile(app);
    else if(ev.event == MSet)
        scene_manager_next_scene(app->scene_manager, FmtxSceneSettings);
    else if(ev.event == MAbout)
        scene_manager_next_scene(app->scene_manager, ScAbout);
    if(ev.event <= MAbout) return true;
    return false;
}

static void mainout(void* ctx) {
    App* app = ctx;
    scene_manager_set_scene_state(
        app->scene_manager, ScMain, submenu_get_selected_item(app->menu));
    submenu_reset(app->menu);
}

static void playin(void* ctx) {
    App* app = ctx;
    app->playback_visible = true;
    app->error_streak = 0;
    if(app->source == FmtxSourceUsb) {
        PlayModel* m = view_get_model(app->playback_view);
        (void)fmtx_playback_start_usb(app->playback, app->frequency_hz);
        m->elapsed_ms = 0;
        m->gain = fmtx_playback_gain(app->playback);
        m->filter = fmtx_playback_filter_enabled(app->playback);
        m->tx = false;
        m->paused = false;
        m->usb = true;
        m->usb_ok = false;
        view_commit_model(app->playback_view, true);
    } else
        (void)startsong(app, false);
    view_dispatcher_switch_to_view(app->dispatcher, VPlay);
}

static bool playev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeBack) {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, ScMain);
        return true;
    }
    if(ev.type == SceneManagerEventTypeTick && app->playback_visible) {
        if(app->source == FmtxSourceMp3 && fmtx_playback_is_finished(app->playback)) {
            if(fmtx_playback_position_ms(app->playback) < 500U) {
                app->error_streak++;
            } else {
                app->error_streak = 0;
            }
            if(app->error_streak < 5U) {
                if(app->repeat_one) {
                    fmtx_playback_stop_keep_rf(app->playback);
                    if(startsong(app, false)) return true;
                } else {
                    if(movesong(app, 1)) return true;
                }
            }
        }
        PlayModel* m = view_get_model(app->playback_view);
        bool paused = fmtx_playback_is_paused(app->playback);
        if(paused && !m->paused) app->pause_started = furi_get_tick();
        m->elapsed_ms = fmtx_playback_position_ms(app->playback);
        m->tx = fmtx_playback_is_transmitting(app->playback);
        m->usb_ok = fmtx_playback_usb_connected(app->playback);
        m->paused = paused;
        m->pause_ms = paused ? furi_get_tick() - app->pause_started : 0;
        m->scroll++;
        view_commit_model(app->playback_view, true);
        return true;
    }
    return false;
}

static void playout(void* ctx) {
    App* app = ctx;
    app->playback_visible = false;
    app->holding = false;
    fmtx_playback_stop(app->playback);
}

static const char* source_names[] = {"MP3", "USB"};
static const char* transmitter_names[] = {"Auto", "External", "Internal"};
static const char* shuffle_names[] = {"Off", "On"};

static void shufflecb(VariableItem* item) {
    App* app = variable_item_get_context(item);
    app->shuffle = variable_item_get_current_value_index(item) != 0U;
    variable_item_set_current_value_text(item, shuffle_names[app->shuffle ? 1 : 0]);
    fmtx_save_app_config(app);
}

static void sourcecb(VariableItem* item) {
    App* app = variable_item_get_context(item);
    app->source = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, source_names[app->source]);
    fmtx_save_app_config(app);
}

static const char* bt_warn_names[] = {"Off", "On"};

static void btwarntogglecb(VariableItem* item) {
    App* app = variable_item_get_context(item);
    app->bt_warn_enabled = (variable_item_get_current_value_index(item) != 0U);
    variable_item_set_current_value_text(
        item, bt_warn_names[app->bt_warn_enabled ? 1 : 0]);
    fmtx_bt_warn_save(app->bt_warn_enabled);
}

static void transmittercb(VariableItem* item) {
    App* app = variable_item_get_context(item);
    app->transmitter = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, transmitter_names[app->transmitter]);
    fmtx_save_app_config(app);
}


typedef enum {
    OffMenuPaper,
    OffMenuActual,
    OffMenuCalc,
    OffMenuReset,
} OffsetMenuId;

typedef enum {
    OffEditDone,
    OffEditCancel,
} OffsetEditEvent;

static void fmt_offset_short(int32_t off_hz, char* buf, size_t n) {
    if(off_hz == 0) {
        snprintf(buf, n, "0 Hz");
        return;
    }
    char sign = off_hz > 0 ? '+' : '-';
    int32_t a = off_hz > 0 ? off_hz : -off_hz;
    if(a >= 1000) {
        snprintf(buf, n, "%c%ld.%ldk", sign, (long)(a / 1000), (long)((a % 1000) / 100));
    } else {
        snprintf(buf, n, "%c%ldHz", sign, (long)a);
    }
}

static int32_t calc_offset_hz(uint32_t paper_hz, uint32_t actual_hz) {
    int64_t diff = (int64_t)paper_hz - (int64_t)actual_hz;
    if(diff < -50000LL) diff = -50000LL;
    if(diff > 50000LL) diff = 50000LL;
    return (int32_t)diff;
}

static void offedit_digits_from_hz(uint32_t hz, uint8_t d[7]) {
    uint32_t v = hz / 100U;
    for(int i = 6; i >= 0; i--) {
        d[i] = (uint8_t)(v % 10U);
        v /= 10U;
    }
}

static uint32_t offedit_hz_from_digits(const uint8_t d[7]) {
    uint32_t v = 0;
    for(int i = 0; i < 7; i++) {
        v = v * 10U + d[i];
    }
    uint32_t hz = v * 100U;
    if(hz < 300000000U) hz = 300000000U;
    if(hz > 928000000U) hz = 928000000U;
    return hz;
}

void offedit_draw(Canvas* canvas, void* model) {
    OffsetEditModel* m = model;
    uint8_t d[7];
    char title[32];
    char ch[2] = {0, 0};
    offedit_digits_from_hz(m->hz, d);

    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    snprintf(
        title,
        sizeof(title),
        "%s %s (MHz)",
        m->is_ext ? "Ext" : "Int",
        m->is_actual ? "Actual" : "Paper");
    canvas_draw_str_aligned(canvas, 64, 1, AlignCenter, AlignTop, title);

    canvas_set_font(canvas, FontBigNumbers);
    static const uint8_t x_box[7] = {6, 22, 38, 60, 76, 92, 108};
    for(uint8_t i = 0; i < 7; i++) {
        uint8_t x = x_box[i];
        ch[0] = (char)('0' + d[i]);
        if(i == m->cursor) {
            canvas_draw_triangle(canvas, x + 7, 17, 5, 3, CanvasDirectionBottomToTop);
            canvas_draw_triangle(canvas, x + 7, 42, 5, 3, CanvasDirectionTopToBottom);
            canvas_draw_rbox(canvas, x, 20, 15, 20, 1);
            canvas_set_color(canvas, ColorWhite);
            canvas_draw_str_aligned(canvas, x + 7, 30, AlignCenter, AlignCenter, ch);
            canvas_set_color(canvas, ColorBlack);
        } else {
            canvas_draw_str_aligned(canvas, x + 7, 30, AlignCenter, AlignCenter, ch);
        }
    }
    canvas_draw_disc(canvas, 56, 37, 1);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 64, 54, AlignCenter, AlignTop, "</> pos  ^/v dig  OK save");
}

bool offedit_input(InputEvent* ev, void* ctx) {
    App* app = ctx;
    if(ev->type != InputTypeShort && ev->type != InputTypeRepeat) return false;

    if(ev->key == InputKeyBack) {
        view_dispatcher_send_custom_event(app->dispatcher, OffEditCancel);
        return true;
    }

    if(ev->key == InputKeyOk) {
        uint32_t chosen = 0;
        with_view_model(
            app->offset_edit_view,
            OffsetEditModel * m,
            { chosen = m->hz; },
            false);
        if(app->cal_edit_actual) {
            app->cal_actual_hz = chosen;
        } else {
            app->cal_paper_hz = chosen;
        }
        view_dispatcher_send_custom_event(app->dispatcher, OffEditDone);
        return true;
    }

    bool changed = false;
    with_view_model(
        app->offset_edit_view,
        OffsetEditModel * m,
        {
            if(ev->key == InputKeyLeft) {
                m->cursor = (m->cursor == 0) ? 6 : (uint8_t)(m->cursor - 1);
                changed = true;
            } else if(ev->key == InputKeyRight) {
                m->cursor = (m->cursor >= 6) ? 0 : (uint8_t)(m->cursor + 1);
                changed = true;
            } else if(ev->key == InputKeyUp || ev->key == InputKeyDown) {
                uint8_t d[7];
                offedit_digits_from_hz(m->hz, d);
                if(ev->key == InputKeyUp) {
                    d[m->cursor] = (uint8_t)((d[m->cursor] + 1) % 10);
                } else {
                    d[m->cursor] = (uint8_t)((d[m->cursor] + 9) % 10);
                }
                m->hz = offedit_hz_from_digits(d);
                changed = true;
            }
        },
        changed);
    return changed;
}

static void offmenucb(void* ctx, uint32_t id) {
    App* app = ctx;
    view_dispatcher_send_custom_event(app->dispatcher, id);
}

static void offmenu_rebuild(App* app) {
    char hdr[32];
    char off_str[16];
    char lbl_paper[32];
    char lbl_actual[32];
    int32_t cur_off = app->cal_is_ext ? app->ext_offset_hz : app->int_offset_hz;
    fmt_offset_short(cur_off, off_str, sizeof(off_str));
    snprintf(hdr, sizeof(hdr), "FIX %s (%s)", app->cal_is_ext ? "Ext" : "Int", off_str);
    snprintf(
        lbl_paper,
        sizeof(lbl_paper),
        "Paper: %lu.%04lu",
        (unsigned long)(app->cal_paper_hz / 1000000U),
        (unsigned long)((app->cal_paper_hz % 1000000U) / 100U));
    snprintf(
        lbl_actual,
        sizeof(lbl_actual),
        "Actual: %lu.%04lu",
        (unsigned long)(app->cal_actual_hz / 1000000U),
        (unsigned long)((app->cal_actual_hz % 1000000U) / 100U));

    submenu_reset(app->offset_menu);
    submenu_set_header(app->offset_menu, hdr);
    submenu_add_item(app->offset_menu, lbl_paper, OffMenuPaper, offmenucb, app);
    submenu_add_item(app->offset_menu, lbl_actual, OffMenuActual, offmenucb, app);
    submenu_add_item(app->offset_menu, "Calc & Apply", OffMenuCalc, offmenucb, app);
    submenu_add_item(app->offset_menu, "Reset (0 Hz)", OffMenuReset, offmenucb, app);
}

static void offmenuin(void* ctx) {
    App* app = ctx;
    offmenu_rebuild(app);
    view_dispatcher_switch_to_view(app->dispatcher, FmtxViewOffsetMenu);
}

static bool offmenuev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeBack) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    if(ev.type != SceneManagerEventTypeCustom) return false;
    if(ev.event == OffMenuPaper) {
        app->cal_edit_actual = false;
        scene_manager_next_scene(app->scene_manager, FmtxSceneOffsetEdit);
        return true;
    }
    if(ev.event == OffMenuActual) {
        app->cal_edit_actual = true;
        scene_manager_next_scene(app->scene_manager, FmtxSceneOffsetEdit);
        return true;
    }
    if(ev.event == OffMenuCalc) {
        int32_t off = calc_offset_hz(app->cal_paper_hz, app->cal_actual_hz);
        if(app->cal_is_ext) {
            app->ext_offset_hz = off;
        } else {
            app->int_offset_hz = off;
        }
        fmtx_playback_set_offsets(app->playback, app->ext_offset_hz, app->int_offset_hz);
        fmtx_save_app_config(app);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    if(ev.event == OffMenuReset) {
        if(app->cal_is_ext) {
            app->ext_offset_hz = 0;
        } else {
            app->int_offset_hz = 0;
        }
        fmtx_playback_set_offsets(app->playback, app->ext_offset_hz, app->int_offset_hz);
        fmtx_save_app_config(app);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    return false;
}

static void offmenuout(void* ctx) {
    App* app = ctx;
    submenu_reset(app->offset_menu);
}

static void offeditin(void* ctx) {
    App* app = ctx;
    with_view_model(
        app->offset_edit_view,
        OffsetEditModel * m,
        {
            m->hz = app->cal_edit_actual ? app->cal_actual_hz : app->cal_paper_hz;
            m->cursor = 5;
            m->is_ext = app->cal_is_ext;
            m->is_actual = app->cal_edit_actual;
        },
        true);
    view_dispatcher_switch_to_view(app->dispatcher, FmtxViewOffsetEdit);
}

static bool offeditev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeBack ||
       (ev.type == SceneManagerEventTypeCustom &&
        (ev.event == OffEditDone || ev.event == OffEditCancel))) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    return false;
}

static void offeditout(void* ctx) {
    UNUSED(ctx);
}

static void settingscb(void* ctx, uint32_t index) {
    App* app = ctx;
    if(index == FmtxSettingsSetFrequency ||
       index == FmtxSettingsFixExtOffset ||
       index == FmtxSettingsFixIntOffset)
        view_dispatcher_send_custom_event(app->dispatcher, index);
}

static void setin(void* ctx) {
    App* app = ctx;
    VariableItem* item;
    variable_item_list_add(app->settings_menu, "Transmit frequency", 0, NULL, app);
    item = variable_item_list_add(app->settings_menu, "Source", 2, sourcecb, app);
    variable_item_set_current_value_index(item, app->source);
    variable_item_set_current_value_text(item, source_names[app->source]);
    item = variable_item_list_add(app->settings_menu, "Transmitter", 3, transmittercb, app);
    variable_item_set_current_value_index(item, app->transmitter);
    variable_item_set_current_value_text(item, transmitter_names[app->transmitter]);
    item = variable_item_list_add(app->settings_menu, "Shuffle", 2, shufflecb, app);
    variable_item_set_current_value_index(item, app->shuffle ? 1 : 0);
    variable_item_set_current_value_text(item, shuffle_names[app->shuffle ? 1 : 0]);
    {
        char off_buf[16];
        fmt_offset_short(app->ext_offset_hz, off_buf, sizeof(off_buf));
        item = variable_item_list_add(app->settings_menu, "FIX Ext Offset", 0, NULL, app);
        variable_item_set_current_value_text(item, off_buf);
        fmt_offset_short(app->int_offset_hz, off_buf, sizeof(off_buf));
        item = variable_item_list_add(app->settings_menu, "FIX Int Offset", 0, NULL, app);
        variable_item_set_current_value_text(item, off_buf);
    }
    item = variable_item_list_add(app->settings_menu, "BT Warning", 2, btwarntogglecb, app);
    variable_item_set_current_value_index(item, app->bt_warn_enabled ? 1 : 0);
    variable_item_set_current_value_text(
        item, bt_warn_names[app->bt_warn_enabled ? 1 : 0]);
    variable_item_list_set_enter_callback(app->settings_menu, settingscb, app);
    view_dispatcher_switch_to_view(app->dispatcher, FmtxViewSettings);
}

static bool setev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeBack) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    if(ev.type == SceneManagerEventTypeCustom) {
        if(ev.event == FmtxSettingsSetFrequency) {
            scene_manager_next_scene(app->scene_manager, FmtxSceneVfo);
            return true;
        }
        if(ev.event == FmtxSettingsFixExtOffset || ev.event == FmtxSettingsFixIntOffset) {
            app->cal_is_ext = (ev.event == FmtxSettingsFixExtOffset);
            int32_t cur = app->cal_is_ext ? app->ext_offset_hz : app->int_offset_hz;
            app->cal_paper_hz = (app->frequency_hz / 100U) * 100U;
            int64_t act = (int64_t)app->cal_paper_hz - (int64_t)cur;
            if(act < 300000000LL) act = 300000000LL;
            if(act > 928000000LL) act = 928000000LL;
            app->cal_actual_hz = (uint32_t)((act / 100LL) * 100LL);
            scene_manager_next_scene(app->scene_manager, FmtxSceneOffsetMenu);
            return true;
        }
    }
    return false;
}

static void setout(void* ctx) {
    App* app = ctx;
    variable_item_list_reset(app->settings_menu);
}

static void vfoin(void* ctx) {
    App* app = ctx;
    FmtxVfoViewModel* m;
    fmtx_vfo_begin(app->vfo, app->frequency_hz);
    m = view_get_model(app->vfo_view);
    m->vfo = app->vfo;
    view_commit_model(app->vfo_view, true);
    view_dispatcher_switch_to_view(app->dispatcher, FmtxViewVfo);
}

static bool vfoev(void* ctx, SceneManagerEvent ev) {
    App* app = ctx;
    if(ev.type == SceneManagerEventTypeCustom && ev.event == FmtxVfoDone) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    if(ev.type == SceneManagerEventTypeBack) {
        app->frequency_hz = fmtx_vfo_accept(app->vfo);
        fmtx_save_app_config(app);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    return false;
}

static void vfoout(void* ctx) {
    UNUSED(ctx);
}

static void abtin(void* ctx) {
    App* a = ctx;

    fmtx_playback_stop(a->playback);
    view_set_draw_callback(a->playback_view, about_draw);
    view_set_input_callback(a->playback_view, about_input);
    about_begin(a);
    about_show_logo(a);
}

static bool abtev(void* ctx, SceneManagerEvent ev) {
    App* a = ctx;

    if(ev.type == SceneManagerEventTypeTick &&
       scene_manager_get_scene_state(a->scene_manager, ScAbout) == AboutPageLogo &&
       furi_get_tick() - a->screen_started >= furi_ms_to_ticks(1500U)) {
        a->screen_started = furi_get_tick();
        about_rotate(a);
        return true;
    }
    if(ev.type == SceneManagerEventTypeCustom && ev.event == FmtxAboutNext) {
        scene_manager_set_scene_state(a->scene_manager, ScAbout, AboutPageText);
        view_dispatcher_switch_to_view(a->dispatcher, VAbout);
        return true;
    }
    if((ev.type == SceneManagerEventTypeBack ||
        (ev.type == SceneManagerEventTypeCustom && ev.event == FmtxAboutBack)) &&
       scene_manager_get_scene_state(a->scene_manager, ScAbout) == AboutPageText) {
        about_show_logo(a);
        return true;
    }
    if(ev.type == SceneManagerEventTypeBack ||
       (ev.type == SceneManagerEventTypeCustom && ev.event == FmtxAboutBack)) {
        scene_manager_previous_scene(a->scene_manager);
        return true;
    }
    return false;
}

static void abtout(void* ctx) {
    App* app = ctx;

    view_set_draw_callback(app->playback_view, playdraw);
    view_set_input_callback(app->playback_view, playinput);
}

static const AppSceneOnEnterCallback fmtx_on_enter_handlers[] = {
    [ScBoot] = spin,
    [ScMain] = mainin,
    [ScPlay] = playin,
    [FmtxSceneRadioMissing] = missingin,
    [FmtxSceneSettings] = setin,
    [FmtxSceneVfo] = vfoin,
    [FmtxSceneOffsetMenu] = offmenuin,
    [FmtxSceneOffsetEdit] = offeditin,
    [ScAbout] = abtin,
    [FmtxSceneBtWarning] = btwarnin,
};

static const AppSceneOnEventCallback fmtx_on_event_handlers[] = {
    [ScBoot] = spev,
    [ScMain] = mainev,
    [ScPlay] = playev,
    [FmtxSceneRadioMissing] = missingev,
    [FmtxSceneSettings] = setev,
    [FmtxSceneVfo] = vfoev,
    [FmtxSceneOffsetMenu] = offmenuev,
    [FmtxSceneOffsetEdit] = offeditev,
    [ScAbout] = abtev,
    [FmtxSceneBtWarning] = btwarnev,
};

static const AppSceneOnExitCallback fmtx_on_exit_handlers[] = {
    [ScBoot] = spout,
    [ScMain] = mainout,
    [ScPlay] = playout,
    [FmtxSceneRadioMissing] = missingout,
    [FmtxSceneSettings] = setout,
    [FmtxSceneVfo] = vfoout,
    [FmtxSceneOffsetMenu] = offmenuout,
    [FmtxSceneOffsetEdit] = offeditout,
    [ScAbout] = abtout,
    [FmtxSceneBtWarning] = btwarnout,
};

const SceneManagerHandlers scenes = {
    .on_enter_handlers = fmtx_on_enter_handlers,
    .on_event_handlers = fmtx_on_event_handlers,
    .on_exit_handlers = fmtx_on_exit_handlers,
    .scene_num = ScCount,
};
