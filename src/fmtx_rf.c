#include "fmtx_rf.h"

#include <string.h>
#include <furi_hal.h>
#include <applications/drivers/subghz/cc1101_ext/cc1101_ext_interconnect.h>
#include <lib/drivers/cc1101_regs.h>

// Компенсация увода кварца внешнего EBYTE E07-433M20S (-7.5 кГц)

static const uint8_t fmtx_preset[] = {
    CC1101_IOCFG0,
    0x0D,
    CC1101_FSCTRL1,
    0x06,
    CC1101_PKTCTRL0,
    0x32,
    CC1101_PKTCTRL1,
    0x04,
    CC1101_MDMCFG0,
    0x00,
    CC1101_MDMCFG1,
    0x02,
    CC1101_MDMCFG2,
    0x14,
    CC1101_MDMCFG3,
    0xE4,
    CC1101_MDMCFG4,
    0x6B,
    CC1101_DEVIATN,
    0x15,
    CC1101_MCSM0,
    0x18,
    CC1101_FOCCFG,
    0x16,
    CC1101_AGCCTRL0,
    0x91,
    CC1101_AGCCTRL1,
    0x00,
    CC1101_AGCCTRL2,
    0x07,
    CC1101_WORCTRL,
    0xFB,
    CC1101_FREND0,
    0x10,
    CC1101_FREND1,
    0x56,
    0x00,
    0x00,
    0xC0,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
};

void rfinit(Rf* rf, uint32_t hz) {
    memset(rf, 0, sizeof(*rf));
    rf->hz = hz;
    rf->regs = fmtx_preset;
    rf->sample_decisions = 6U;
    rf->gain = 2;
    rf->selected = FmtxRadioAuto;
}

const uint8_t* rfregs(void) {
    return fmtx_preset;
}

uint16_t rfused(const Rf* rf) {
    return (rf->head - rf->tail) & (RINGSZ - 1U);
}

void rfhold(Rf* rf, uint8_t decisions) {
    if(rf->on || decisions == 0) return;
    rf->sample_decisions = decisions;
}

static int16_t rfpop(Rf* rf) {
    uint16_t t;
    if(!rf->prime) {
        uint16_t threshold = rf->drain ? 1U : 512U;
        if(rfused(rf) < threshold) return 0;
        rf->prime = true;
    }
    t = rf->tail;
    if(t == rf->head) {
        rf->prime = false;
        return 0;
    }
    int32_t x = rf->ring[t] * rf->gain / 2;
    if(x > 32767) x = 32767;
    if(x < -32768) x = -32768;
    __DMB();
    rf->tail = (t + 1U) & (RINGSZ - 1U);
    if(rf->played_samples != UINT32_MAX) rf->played_samples++;
    return x;
}

void rfgain(Rf* rf, uint8_t gain) {
    if(!rf) return;
    rf->gain = gain;
    __DMB();
}

static const uint8_t rf_slot_us[12] = {10, 11, 10, 11, 10, 10, 11, 10, 11, 10, 11, 10};

static LevelDuration rfbit(void* ctx) {
    Rf* rf = ctx;
    uint32_t us;
    if(rf->lock_decisions) {
        rf->lock_decisions--;
        rf->cur_s = 0;
        rf->prev_s = 0;
        rf->step = 0;
    } else {
        if(rf->sphase == 0) {
            int16_t raw = (rf->drain && rf->tail == rf->head) ? 0 : rfpop(rf);
            // Scale to 20/32 (0.625 FS) so 2nd-order EF2 loop is unconditionally stable
            int32_t next_s = ((int32_t)raw * 20) >> 5;
            int32_t diff = next_s - rf->prev_s;
            if(rf->sample_decisions == 12U) {
                rf->step = (diff * 5461) >> 16;
            } else if(rf->sample_decisions == 6U) {
                rf->step = (diff * 10923) >> 16;
            } else {
                rf->step = diff / (int32_t)rf->sample_decisions;
            }
            rf->cur_s = rf->prev_s;
            rf->prev_s = next_s;
        }
        rf->cur_s += rf->step;
        rf->sphase++;
        if(rf->sphase >= rf->sample_decisions) rf->sphase = 0;
    }

    // 2nd-order Error-Feedback Sigma-Delta: NTF(z) = (1 - z^-1)^2
    int32_t v = rf->cur_s + (rf->err * 2) - rf->err2;
    rf->bit = (v >= 0);
    int32_t err = v - (rf->bit ? 32768 : -32768);
    if(err > 65536) {
        err = 65536;
    } else if(err < -65536) {
        err = -65536;
    }
    rf->err2 = rf->err;
    rf->err = err;

    us = rf_slot_us[rf->slot];
    rf->slot++;
    if(rf->slot >= 12U) rf->slot = 0;
    return level_duration_make(rf->bit, us);
}

static void txled(bool on) {
    if(on) {
        furi_hal_light_set(LightBlue, 0);
        furi_hal_light_set(LightGreen, 96);
        furi_hal_light_set(LightRed, 255);
    } else {
        furi_hal_light_set(LightRed | LightGreen, 0);
        furi_hal_light_set(LightBlue, 255);
    }
}

void rfledidle(void) {
    txled(false);
}

void rfledoff(void) {
    furi_hal_light_set(LightRed | LightGreen | LightBlue, 0);
}

void rfselect(Rf* rf, FmtxRadio radio) {
    if(!rf || rf->on || rf->awake) return;
    rf->selected = radio <= FmtxRadioInternal ? radio : FmtxRadioAuto;
}

static bool rfextvbus(void) {
    return furi_hal_power_get_usb_voltage() > 4.0f;
}

static bool rfextpoweron(Rf* rf) {
    uint8_t i;
    if(furi_hal_power_is_otg_enabled() || rfextvbus()) return true;
    for(i = 0; i < 5; i++) {
        if(furi_hal_power_enable_otg()) {
            rf->power_started = true;
            return true;
        }
        if(rfextvbus()) return true;
        furi_delay_ms(10);
    }
    return false;
}

static void rfextclose(Rf* rf) {
    if(rf->device && rf->device_started) {
        subghz_devices_sleep(rf->device);
        subghz_devices_end(rf->device);
    }
    rf->device = NULL;
    rf->device_started = false;
    rf->external = false;
    if(rf->devices_started) {
        subghz_devices_deinit();
        rf->devices_started = false;
    }
    if(rf->power_started && furi_hal_power_is_otg_enabled())
        furi_hal_power_disable_otg();
    rf->power_started = false;
}

static bool rfextopen(Rf* rf) {
    if(!rfextpoweron(rf)) return false;
    subghz_devices_init();
    rf->devices_started = true;
    rf->device = subghz_devices_get_by_name(SUBGHZ_DEVICE_CC1101_EXT_NAME);
    if(!rf->device) {
        rfextclose(rf);
        return false;
    }
    if(!subghz_devices_is_connect(rf->device)) {
        rfextclose(rf);
        return false;
    }
    if(!subghz_devices_begin(rf->device)) {
        subghz_devices_end(rf->device);
        rf->device = NULL;
        rfextclose(rf);
        return false;
    }
    rf->device_started = true;
    rf->external = true;
    return true;
}

bool rfexternal(Rf* rf) {
    bool ok;
    if(!rf || rf->on || rf->awake) return false;
    ok = rfextopen(rf);
    rfextclose(rf);
    return ok;
}

static uint32_t rf_tuned_hz(const Rf* rf, bool external) {
    int32_t off = external ? rf->ext_offset_hz : rf->int_offset_hz;
    int64_t t = (int64_t)rf->hz + (int64_t)off;
    if(t < 300000000LL || t > 928000000LL) return rf->hz;
    uint32_t tuned = (uint32_t)t;
    if(!furi_hal_subghz_is_frequency_valid(tuned)) return rf->hz;
    return tuned;
}

void rfsetoffsets(Rf* rf, int32_t ext_hz, int32_t int_hz) {
    if(!rf) return;
    if(ext_hz < -50000) ext_hz = -50000;
    if(ext_hz > 50000) ext_hz = 50000;
    if(int_hz < -50000) int_hz = -50000;
    if(int_hz > 50000) int_hz = 50000;
    rf->ext_offset_hz = ext_hz;
    rf->int_offset_hz = int_hz;
}

static bool rfstartext(Rf* rf) {
    if(!rfextopen(rf)) return false;
    subghz_devices_reset(rf->device);
    subghz_devices_idle(rf->device);
    subghz_devices_load_preset(
        rf->device, FuriHalSubGhzPresetCustom, (uint8_t*)rf->regs);
    (void)subghz_devices_set_frequency(rf->device, rf_tuned_hz(rf, true));
    subghz_devices_flush_tx(rf->device);
    if(!subghz_devices_set_tx(rf->device)) {
        rfextclose(rf);
        return false;
    }
    rf->on = subghz_devices_start_async_tx(rf->device, rfbit, rf);
    if(!rf->on) rfextclose(rf);
    return rf->on;
}

static bool rfstartint(Rf* rf) {
    furi_hal_subghz_reset();
    furi_hal_subghz_idle();
    furi_hal_subghz_load_custom_preset(rf->regs);
    (void)furi_hal_subghz_set_frequency_and_path(rf_tuned_hz(rf, false));
    furi_hal_gpio_init(furi_hal_subghz_get_data_gpio(), GpioModeInput, GpioPullNo, GpioSpeedLow);
    rf->drain = false;
    // Start with 100 ms of zero samples while the carrier settles.
    rf->lock_decisions = 9600U;
    rf->on = furi_hal_subghz_start_async_tx(rfbit, rf);
    return rf->on;
}

bool rfstart(Rf* rf) {
    if(rf->on) return true;
    if(!furi_hal_subghz_is_frequency_valid(rf->hz) ||
       !furi_hal_region_is_frequency_allowed(rf->hz))
        return false;
    furi_hal_power_insomnia_enter();
    rf->awake = true;
    rf->drain = false;
    rf->lock_decisions = 9600U;
    if(rf->selected != FmtxRadioInternal && rfstartext(rf)) {
        txled(true);
        return true;
    }
    if(rf->selected != FmtxRadioExternal && rfstartint(rf)) {
        txled(true);
        return true;
    }
    rfstop(rf);
    return rf->on;
}

bool rfresume(Rf* rf) {
    if(rf->on) return true;
    if(!rf->awake) return false;
    rf->drain = false;
    if(rf->external) {
        subghz_devices_idle(rf->device);
        (void)subghz_devices_set_frequency(rf->device, rf_tuned_hz(rf, true));
        subghz_devices_flush_tx(rf->device);
        if(subghz_devices_set_tx(rf->device))
            rf->on = subghz_devices_start_async_tx(rf->device, rfbit, rf);
    } else {
        furi_hal_subghz_idle();
        (void)furi_hal_subghz_set_frequency_and_path(rf_tuned_hz(rf, false));
        furi_hal_gpio_init(
            furi_hal_subghz_get_data_gpio(), GpioModeInput, GpioPullNo, GpioSpeedLow);
        rf->on = furi_hal_subghz_start_async_tx(rfbit, rf);
    }
    txled(rf->on);

    return rf->on;
}

void rfpause(Rf* rf) {
    if(rf->on) {
        if(rf->external)
            subghz_devices_stop_async_tx(rf->device);
        else
            furi_hal_subghz_stop_async_tx();
    }
    rf->on = false;
    if(rf->external)
        subghz_devices_idle(rf->device);
    else
        furi_hal_subghz_idle();
    txled(false);
}

void rfstop(Rf* rf) {
    if(rf->external) {
        if(rf->on) subghz_devices_stop_async_tx(rf->device);
        rf->on = false;
        rfextclose(rf);
    } else {
        if(rf->on) furi_hal_subghz_stop_async_tx();
        rf->on = false;
        furi_hal_subghz_idle();
        furi_hal_gpio_init(
            furi_hal_subghz_get_data_gpio(), GpioModeInput, GpioPullNo, GpioSpeedLow);
        furi_hal_subghz_sleep();
    }
    txled(false);
    if(rf->awake) furi_hal_power_insomnia_exit();
    rf->awake = false;
}

bool rfput(Rf* rf, int16_t s) {
    // The async TX callback is the only reader.
    while(rf && rf->on) {
        uint16_t h = rf->head;
        uint16_t n = (h + 1U) & (RINGSZ - 1U);
        if(n != rf->tail) {
            rf->ring[h] = s;
            __DMB();
            rf->head = n;
            return true;
        }
        furi_delay_tick(1U);
    }
    return false;
}

void rfend(Rf* rf) {
    __DMB();
    rf->drain = true;
}

bool rfdone(const Rf* rf) {
    return rf && rf->drain && (rf->tail == rf->head);
}

bool rfdrain(Rf* rf, uint32_t timeout_ms) {
    uint32_t at;
    if(!rf || !rf->on) return false;
    if(rfused(rf)) rf->prime = true;
    rfend(rf);
    at = furi_get_tick();
    while(!rfdone(rf) && furi_get_tick() - at < furi_ms_to_ticks(timeout_ms))
        furi_delay_tick(1U);
    return rfdone(rf);
}

uint32_t rfplayed(const Rf* rf) {
    if(!rf) return 0;
    __DMB();
    return rf->played_samples;
}

void rfrst(Rf* rf) {
    if(rf->on) return;
    rf->head = 0;
    rf->tail = 0;
    rf->prime = false;
    rf->drain = false;
    rf->s = 0;
    rf->lock_decisions = 0;
    rf->played_samples = 0;
    rf->sphase = 0;
    rf->err = 0;
    rf->err2 = 0;
    rf->cur_s = 0;
    rf->prev_s = 0;
    rf->step = 0;
    rf->slot = 0;
    rf->bit = false;
}
