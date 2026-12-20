#ifndef yo3gnd_fmtx_app_h
#define yo3gnd_fmtx_app_h

#include <furi.h>
#include <dialogs/dialogs.h>
#include <gui/gui.h>
#include <gui/modules/dialog_ex.h>
#include <gui/modules/submenu.h>
#include <gui/modules/variable_item_list.h>
#include <gui/modules/widget.h>
#include <gui/scene_manager.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "fmtx_playback.h"
#include "fmtx_vfo.h"

typedef enum {
    FmtxSourceMp3,
    FmtxSourceUsb,
} FmtxSource;

typedef struct {
    Gui* gui;
    DialogsApp* dialogs;
    ViewDispatcher* dispatcher;
    SceneManager* scene_manager;
    Submenu* menu;
    Submenu* offset_menu;
    VariableItemList* settings_menu;
    DialogEx* radio_dialog;
    Widget* about_widget;
    View* playback_view;
    View* vfo_view;
    View* offset_edit_view;
    View* bt_warn_view;
    Play* playback;
    FmtxVfo* vfo;
    FuriString* path;
    uint32_t frequency_hz;
    FmtxSource source;
    FmtxRadio transmitter;
    uint32_t screen_started;
    uint32_t pause_started;
    uint32_t hold_started;
    InputKey held_key;
    bool holding;
    bool hold_handled;
    bool playback_visible;
    bool repeat_one;
    int32_t ext_offset_hz;
    int32_t int_offset_hz;
    bool cal_is_ext;
    bool cal_edit_actual;
    uint32_t cal_paper_hz;
    uint32_t cal_actual_hz;
    uint8_t error_streak;
    bool shuffle;
    bool bt_warn_enabled;
    bool bt_warn_holding;
    uint32_t bt_warn_hold_tick;
} App;

void fmtx_config_load(uint32_t* hz, FmtxSource* source, FmtxRadio* transmitter, bool* shuffle, int32_t* ext_off, int32_t* int_off);
bool fmtx_config_save(uint32_t hz, FmtxSource source, FmtxRadio transmitter, bool shuffle, int32_t ext_off, int32_t int_off);
void fmtx_save_app_config(const App* app);
bool fmtx_bt_warn_load(void);
void fmtx_bt_warn_save(bool enabled);
int32_t flipper_zero_fmtx_app(void* ctx);

#endif
