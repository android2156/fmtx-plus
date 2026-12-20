#include "fmtx_app.h"

#include "fmtx_scenes.h"

#include <furi_hal.h>
#include <stdlib.h>
#include <storage/storage.h>
#include <toolbox/saved_struct.h>

#define FMTX_CONFIG_MAGIC 100000U
#define FMTX_CONFIG_VERSION 4U

static bool custev(void* ctx, uint32_t event) {
    App* app = ctx;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool backev(void* ctx) {
    App* app = ctx;
    return scene_manager_handle_back_event(app->scene_manager);
}

static void tickev(void* ctx) {
    App* app = ctx;
    scene_manager_handle_tick_event(app->scene_manager);
}

static bool startup_animation_due(void) {
    DateTime now;
    uint32_t today;
    uint32_t previous = 0;

    furi_hal_rtc_get_datetime(&now);
    today = ((uint32_t)now.year << 16) | ((uint32_t)now.month << 8) | now.day;
    if(saved_struct_load(
           APP_DATA_PATH("animation-day.bin"), &previous, sizeof(previous), 0x46, 1) &&
       previous == today)
        return false;
    (void)saved_struct_save(
        APP_DATA_PATH("animation-day.bin"), &today, sizeof(today), 0x46, 1);
    return true;
}

static int32_t clamp_offset_hz(int32_t off) {
    if(off < -50000) return -50000;
    if(off > 50000) return 50000;
    return off;
}

static int32_t read_i32_le(const uint8_t* p) {
    uint32_t u = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                 ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    return (int32_t)u;
}

void fmtx_config_load(
    uint32_t* hz,
    FmtxSource* source,
    FmtxRadio* transmitter,
    bool* shuffle,
    int32_t* ext_off,
    int32_t* int_off) {
    uint8_t data[20];
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage ? storage_file_alloc(storage) : NULL;
    *hz = fmtx_vfo_default_frequency();
    *source = FmtxSourceMp3;
    *transmitter = FmtxRadioAuto;
    if(shuffle) *shuffle = false;
    if(ext_off) *ext_off = 0;
    if(int_off) *int_off = 0;
    if(file &&
       storage_file_open(file, APP_DATA_PATH("config.bin"), FSAM_READ, FSOM_OPEN_EXISTING)) {
        uint64_t sz = storage_file_size(file);
        if((sz == 11U || sz == 12U || sz == 20U) &&
           storage_file_read(file, data, (size_t)sz) == (size_t)sz) {
            uint32_t magic = data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) |
                             ((uint32_t)data[3] << 24);
            uint32_t saved_hz = data[5] | ((uint32_t)data[6] << 8) |
                                ((uint32_t)data[7] << 16) | ((uint32_t)data[8] << 24);
            bool ver_ok = (sz == 11U && data[4] == 2U) ||
                          (sz == 12U && data[4] == 3U) ||
                          (sz == 20U && data[4] == 4U);
            if(magic == FMTX_CONFIG_MAGIC && ver_ok &&
               fmtx_vfo_frequency_valid(saved_hz) && data[9] <= FmtxSourceUsb &&
               data[10] <= FmtxRadioInternal) {
                *hz = saved_hz;
                *source = data[9];
                *transmitter = data[10];
                if(shuffle && sz >= 12U) *shuffle = (data[11] != 0);
                if(sz == 20U) {
                    if(ext_off) *ext_off = clamp_offset_hz(read_i32_le(&data[12]));
                    if(int_off) *int_off = clamp_offset_hz(read_i32_le(&data[16]));
                }
            }
        }
        storage_file_close(file);
    }
    if(file) storage_file_free(file);
    if(storage) furi_record_close(RECORD_STORAGE);
}

bool fmtx_config_save(
    uint32_t hz,
    FmtxSource source,
    FmtxRadio transmitter,
    bool shuffle,
    int32_t ext_off,
    int32_t int_off) {
    uint32_t uext = (uint32_t)clamp_offset_hz(ext_off);
    uint32_t uintv = (uint32_t)clamp_offset_hz(int_off);
    uint8_t data[20] = {
        (uint8_t)FMTX_CONFIG_MAGIC,
        (uint8_t)(FMTX_CONFIG_MAGIC >> 8),
        (uint8_t)(FMTX_CONFIG_MAGIC >> 16),
        (uint8_t)(FMTX_CONFIG_MAGIC >> 24),
        FMTX_CONFIG_VERSION,
        (uint8_t)hz,
        (uint8_t)(hz >> 8),
        (uint8_t)(hz >> 16),
        (uint8_t)(hz >> 24),
        (uint8_t)source,
        (uint8_t)transmitter,
        shuffle ? 1U : 0U,
        (uint8_t)uext,
        (uint8_t)(uext >> 8),
        (uint8_t)(uext >> 16),
        (uint8_t)(uext >> 24),
        (uint8_t)uintv,
        (uint8_t)(uintv >> 8),
        (uint8_t)(uintv >> 16),
        (uint8_t)(uintv >> 24),
    };
    bool ok = false;
    Storage* storage;
    File* file;
    if(!fmtx_vfo_frequency_valid(hz) || source > FmtxSourceUsb ||
       transmitter > FmtxRadioInternal)
        return false;
    storage = furi_record_open(RECORD_STORAGE);
    if(!storage) return false;
    (void)storage_common_mkdir(storage, APP_DATA_PATH(""));
    file = storage_file_alloc(storage);
    if(file &&
       storage_file_open(file, APP_DATA_PATH("config.bin"), FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        ok = storage_file_write(file, data, sizeof(data)) == sizeof(data);
        storage_file_close(file);
    }
    if(file) storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

bool fmtx_bt_warn_load(void) {
    uint8_t enabled = 1U;
    if(!saved_struct_load(
           APP_DATA_PATH("bt-warn.bin"), &enabled, sizeof(enabled), 0x42, 1)) {
        return true;
    }
    return enabled != 0U;
}

void fmtx_bt_warn_save(bool enabled) {
    uint8_t val = enabled ? 1U : 0U;
    (void)saved_struct_save(
        APP_DATA_PATH("bt-warn.bin"), &val, sizeof(val), 0x42, 1);
}

void fmtx_save_app_config(const App* app) {
    if(!app) return;
    (void)fmtx_config_save(
        app->frequency_hz,
        app->source,
        app->transmitter,
        app->shuffle,
        app->ext_offset_hz,
        app->int_offset_hz);
}

static App* appnew(void) {
    App* app = calloc(1, sizeof(App));
    if(!app) return NULL;
    app->gui = furi_record_open(RECORD_GUI);
    app->dialogs = furi_record_open(RECORD_DIALOGS);
    app->dispatcher = view_dispatcher_alloc();
    app->menu = submenu_alloc();
    app->offset_menu = submenu_alloc();
    app->settings_menu = variable_item_list_alloc();
    app->radio_dialog = dialog_ex_alloc();
    app->about_widget = widget_alloc();
    app->playback_view = view_alloc();
    app->vfo_view = view_alloc();
    app->offset_edit_view = view_alloc();
    app->bt_warn_view = view_alloc();
    app->playback = fmtx_playback_alloc();
    app->vfo = fmtx_vfo_alloc();
    app->path = furi_string_alloc_set(APP_ASSETS_PATH("0-chiptune.mp3"));
    app->bt_warn_enabled = fmtx_bt_warn_load();
    fmtx_config_load(&app->frequency_hz, &app->source, &app->transmitter, &app->shuffle, &app->ext_offset_hz, &app->int_offset_hz);
    if(app->gui && app->dialogs && app->dispatcher && app->menu && app->settings_menu &&
       app->radio_dialog && app->about_widget && app->playback_view && app->vfo_view &&
       app->offset_menu && app->offset_edit_view && app->bt_warn_view &&
       app->playback && app->vfo && app->path)
        app->scene_manager = scene_manager_alloc(&scenes, app);
    if(!app->scene_manager) {
        if(app->path) furi_string_free(app->path);
        fmtx_vfo_free(app->vfo);
        fmtx_playback_free(app->playback);
        if(app->bt_warn_view) view_free(app->bt_warn_view);
        if(app->offset_edit_view) view_free(app->offset_edit_view);
        if(app->vfo_view) view_free(app->vfo_view);
        if(app->playback_view) view_free(app->playback_view);
        if(app->about_widget) widget_free(app->about_widget);
        if(app->radio_dialog) dialog_ex_free(app->radio_dialog);
        if(app->settings_menu) variable_item_list_free(app->settings_menu);
        if(app->offset_menu) submenu_free(app->offset_menu);
        if(app->menu) submenu_free(app->menu);
        if(app->dispatcher) view_dispatcher_free(app->dispatcher);
        if(app->dialogs) furi_record_close(RECORD_DIALOGS);
        if(app->gui) furi_record_close(RECORD_GUI);
        free(app);
        return NULL;
    }

    view_allocate_model(app->playback_view, ViewModelTypeLocking, sizeof(PlayModel));
    view_set_draw_callback(app->playback_view, playdraw);
    view_set_input_callback(app->playback_view, playinput);
    view_set_context(app->playback_view, app);
    view_allocate_model(app->vfo_view, ViewModelTypeLocking, sizeof(FmtxVfoViewModel));
    FmtxVfoViewModel* m = view_get_model(app->vfo_view);
    m->vfo = app->vfo;
    view_commit_model(app->vfo_view, false);
    view_set_draw_callback(app->vfo_view, vfodraw);
    view_set_input_callback(app->vfo_view, vfoinput);
    view_set_context(app->vfo_view, app);
    view_allocate_model(app->offset_edit_view, ViewModelTypeLocking, sizeof(OffsetEditModel));
    view_set_draw_callback(app->offset_edit_view, offedit_draw);
    view_set_input_callback(app->offset_edit_view, offedit_input);
    view_set_context(app->offset_edit_view, app);
    view_allocate_model(app->bt_warn_view, ViewModelTypeLocking, sizeof(BtWarnModel));
    view_set_draw_callback(app->bt_warn_view, btwarn_draw);
    view_set_input_callback(app->bt_warn_view, btwarn_input);
    view_set_context(app->bt_warn_view, app);
    fmtx_playback_set_offsets(app->playback, app->ext_offset_hz, app->int_offset_hz);
    widget_add_text_scroll_element(app->about_widget, 0, 0, 128, 52, abttext);
    widget_add_button_element(app->about_widget, GuiButtonTypeLeft, "Back", abtback, app);
    view_dispatcher_set_event_callback_context(app->dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->dispatcher, custev);
    view_dispatcher_set_navigation_event_callback(app->dispatcher, backev);
    view_dispatcher_set_tick_event_callback(app->dispatcher, tickev, 100U);
    view_dispatcher_add_view(app->dispatcher, VMain, submenu_get_view(app->menu));
    view_dispatcher_add_view(app->dispatcher, VPlay, app->playback_view);
    view_dispatcher_add_view(
        app->dispatcher, FmtxViewSettings, variable_item_list_get_view(app->settings_menu));
    view_dispatcher_add_view(
        app->dispatcher, FmtxViewRadioDialog, dialog_ex_get_view(app->radio_dialog));
    view_dispatcher_add_view(app->dispatcher, FmtxViewVfo, app->vfo_view);
    view_dispatcher_add_view(app->dispatcher, FmtxViewOffsetMenu, submenu_get_view(app->offset_menu));
    view_dispatcher_add_view(app->dispatcher, FmtxViewOffsetEdit, app->offset_edit_view);
    view_dispatcher_add_view(app->dispatcher, FmtxViewBtWarn, app->bt_warn_view);
    view_dispatcher_add_view(app->dispatcher, VAbout, widget_get_view(app->about_widget));
    view_dispatcher_attach_to_gui(app->dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    return app;
}

static void appfree(App* app) {
    if(!app) return;
    fmtx_playback_stop(app->playback);
    view_dispatcher_remove_view(app->dispatcher, VMain);
    view_dispatcher_remove_view(app->dispatcher, VPlay);
    view_dispatcher_remove_view(app->dispatcher, FmtxViewSettings);
    view_dispatcher_remove_view(app->dispatcher, FmtxViewRadioDialog);
    view_dispatcher_remove_view(app->dispatcher, FmtxViewBtWarn);
    view_dispatcher_remove_view(app->dispatcher, FmtxViewOffsetEdit);
    view_dispatcher_remove_view(app->dispatcher, FmtxViewOffsetMenu);
    view_dispatcher_remove_view(app->dispatcher, FmtxViewVfo);
    view_dispatcher_remove_view(app->dispatcher, VAbout);
    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->dispatcher);
    submenu_free(app->menu);
    submenu_free(app->offset_menu);
    variable_item_list_free(app->settings_menu);
    dialog_ex_free(app->radio_dialog);
    widget_free(app->about_widget);
    view_free(app->playback_view);
    view_free(app->vfo_view);
    view_free(app->bt_warn_view);
    view_free(app->offset_edit_view);
    fmtx_playback_free(app->playback);
    fmtx_vfo_free(app->vfo);
    furi_string_free(app->path);
    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_GUI);
    free(app);
}

int32_t flipper_zero_fmtx_app(void* ctx) {
    UNUSED(ctx);
    App* app = appnew();
    if(!app) return 255;
    if(app->bt_warn_enabled) {
        scene_manager_next_scene(app->scene_manager, FmtxSceneBtWarning);
    } else {
        scene_manager_next_scene(app->scene_manager, startup_animation_due() ? ScBoot : ScMain);
    }
    view_dispatcher_run(app->dispatcher);
    appfree(app);

    return 0;
}
