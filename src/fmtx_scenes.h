#ifndef yo3gnd_scenes_a12c
#define yo3gnd_scenes_a12c

#include "fmtx_app.h"

typedef enum {
    ScBoot,
    ScMain,
    ScPlay,
    FmtxSceneRadioMissing,
    FmtxSceneSettings,
    FmtxSceneVfo,
    FmtxSceneOffsetMenu,
    FmtxSceneOffsetEdit,
    ScAbout,
    FmtxSceneBtWarning,
    ScCount,
} Scn;

typedef enum {
    VMain,
    VPlay,
    FmtxViewRadioDialog,
    FmtxViewSettings,
    FmtxViewVfo,
    FmtxViewOffsetMenu,
    FmtxViewOffsetEdit,
    FmtxViewBtWarn,
    VAbout,
} ViewId;

typedef enum {
    MStart,
    MFile,
    MSet,
    MAbout,
} MenuId;

typedef enum {
    FmtxSettingsSetFrequency,
    FmtxSettingsSource,
    FmtxSettingsTransmitter,
    FmtxSettingsShuffle,
    FmtxSettingsFixExtOffset,
    FmtxSettingsFixIntOffset,
} FmtxSettingsItem;

typedef enum {
    FmtxRadioDialogOk,
} FmtxRadioDialogEvent;

typedef enum {
    FmtxBtWarnOk,
} FmtxBtWarnEvent;

typedef enum {
    FmtxVfoDone,
} FmtxVfoEvent;

typedef enum {
    FmtxAboutNext,
    FmtxAboutBack,
} FmtxAboutEvent;

typedef struct {
    uint32_t elapsed_ms;
    uint32_t pause_ms;
    uint32_t frequency_hz;
    uint32_t scroll;
    uint8_t gain;
    bool filter;
    bool tx;
    bool paused;
    bool usb;
    bool usb_ok;
    bool repeat_one;
    bool shuffle;
    char filename[256];
} PlayModel;

typedef struct {
    FmtxVfo* vfo;
} FmtxVfoViewModel;

typedef struct {
    uint32_t hz;
    uint8_t cursor;
    bool is_ext;
    bool is_actual;
} OffsetEditModel;

typedef struct {
    bool holding;
    uint8_t progress;
} BtWarnModel;

extern const SceneManagerHandlers scenes;
extern const char abttext[];

void playdraw(Canvas* canvas, void* model);
bool playinput(InputEvent* ev, void* ctx);
void vfodraw(Canvas* canvas, void* model);
bool vfoinput(InputEvent* ev, void* ctx);
void offedit_draw(Canvas* canvas, void* model);
bool offedit_input(InputEvent* ev, void* ctx);
void btwarn_draw(Canvas* canvas, void* model);
bool btwarn_input(InputEvent* ev, void* ctx);
void abtback(GuiButtonType b, InputType t, void* ctx);

#endif
