/*
 * Copyright (C) 2015 Jared Boone, ShareBrained Technology, Inc.
 * Copyright (C) 2020 Shao
 * Copyright (C) 2026 FPV-RX
 *
 * This file is part of PortaPack.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file COPYING.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street,
 * Boston, MA 02110-1301, USA.
 */

#ifndef __UI_FPV_TV_H__
#define __UI_FPV_TV_H__

#include "ui.hpp"
#include "ui_widget.hpp"

#include "event_m0.hpp"

#include "message.hpp"

#include <cstdint>
#include <cstddef>

namespace ui::external_app::fpv_rx {
namespace tv {

class TimeScopeView : public View {
   public:
    TimeScopeView(const Rect parent_rect);

    void paint(Painter& painter) override;

    void on_audio_spectrum(const AudioSpectrum* spectrum);

   private:
    static constexpr int cursor_band_height = 4;

    int16_t audio_spectrum[128]{0};

    Waveform waveform{
        {0, 1 * 16 + cursor_band_height, screen_width, 2 * 16},
        audio_spectrum,
        128,
        0,
        false,
        Theme::getInstance()->bg_darkest->foreground,
        true};
};

class TVView : public Widget {
   public:
    void on_show() override;
    void on_hide() override;

    void paint(Painter& painter) override;
    void on_channel_spectrum(const ChannelSpectrum& spectrum);
    void on_adjust_xcorr(uint8_t xcorr);
    // 256 samples from current callback + 128 overlap from the previous callback
    uint8_t window_buffer[384]{0};

    uint32_t count = 0;
    uint8_t x_correction = 0;

   private:
    void clear();
};

class TVWidget : public View {
   public:
    std::function<void(int32_t offset)> on_select{};
    std::function<void()> on_scan{};
    std::function<void()> on_spectrum{};
    std::function<void()> on_reset{};
    std::function<void(uint32_t field_count, uint32_t lines)> on_diag{};

    TVWidget();

    TVWidget(const TVWidget&) = delete;
    TVWidget(TVWidget&&) = delete;
    TVWidget& operator=(const TVWidget&) = delete;
    TVWidget& operator=(TVWidget&&) = delete;

    void on_show() override;
    void on_hide() override;

    void set_parent_rect(const Rect new_parent_rect) override;

    void show_audio_spectrum_view(const bool show);

    void paint(Painter& painter) override;
    void send_config();

    Labels labels{
        {{0 * 8, 0}, "VH", Color::white()},
        {{6 * 8, 0}, "TR", Color::white()},
        {{12 * 8, 0}, "SY", Color::white()},
        {{18 * 8, 0}, "BK", Color::white()},
        {{24 * 8, 0}, "WH", Color::white()},
        {{0 * 8, 16}, "FW", Color::white()},
        {{6 * 8, 16}, "VW", Color::white()},
        {{12 * 8, 16}, "BP", Color::white()},
        {{18 * 8, 16}, "HL", Color::white()},
        {{24 * 8, 16}, "HH", Color::white()}};

    static constexpr int32_t default_vhold = 262;
    static constexpr int32_t default_trim = 0;
    static constexpr int32_t default_sync = 0;
    static constexpr int32_t default_blk = 10;
    static constexpr int32_t default_wht = 99;
    static constexpr int32_t default_fldw = 90;
    static constexpr int32_t default_vidw = 263;
    static constexpr int32_t default_bpor = 23;
    static constexpr int32_t default_hslo = 1;
    static constexpr int32_t default_hshi = 212;

    NumberField field_vhold{{2 * 8, 0}, 3, {200, 320}, 1, ' '};
    NumberField field_trim{{8 * 8, 0}, 3, {-99, 99}, 1, ' '};
    NumberField field_sync{{14 * 8, 0}, 3, {-99, 99}, 1, ' '};
    NumberField field_blk{{20 * 8, 0}, 2, {1, 49}, 1, ' '};
    NumberField field_wht{{26 * 8, 0}, 3, {50, 100}, 1, ' '};
    NumberField field_fldw{{2 * 8, 16}, 3, {5, 250}, 1, ' '};
    NumberField field_vidw{{8 * 8, 16}, 3, {40, 400}, 1, ' '};
    NumberField field_bpor{{14 * 8, 16}, 2, {0, 99}, 1, ' '};
    NumberField field_hslo{{20 * 8, 16}, 2, {1, 60}, 1, ' '};
    NumberField field_hshi{{26 * 8, 16}, 3, {10, 400}, 1, ' '};

    Button btn_scan{
        {0, 32, 7 * 8, 16},
        "SCAN"};

    Button btn_spectrum{
        {8 * 8, 32, 10 * 8, 16},
        "Spectrum"};

    Button btn_reset{
        {19 * 8, 32, 6 * 8, 16},
        "Reset"};

    void reset_defaults();

   private:
    uint32_t stats_div{0};
    uint32_t lines_seen{0};

    void update_widgets_rect();

    const Rect audio_spectrum_view_rect{UI_POS_X(0), UI_POS_Y(0), screen_width, 2 * 16 + 20};
    static constexpr Dim audio_spectrum_height = 16 * 2 + 20;
    static constexpr Dim scale_height = 48;

    TVView tv_view{};

    ChannelSpectrumFIFO* channel_fifo{nullptr};
    AudioSpectrum* audio_spectrum_data{nullptr};
    bool audio_spectrum_update{false};

    std::unique_ptr<TimeScopeView> audio_spectrum_view{};

    int sampling_rate{0};
    int32_t cursor_position{0};
    ui::Rect tv_normal_rect{};
    ui::Rect tv_reduced_rect{};

    MessageHandlerRegistration message_handler_channel_spectrum_config{
        Message::ID::ChannelSpectrumConfig,
        [this](const Message* const p) {
            const auto message = *reinterpret_cast<const ChannelSpectrumConfigMessage*>(p);
            this->channel_fifo = message.fifo;
        }};
    MessageHandlerRegistration message_handler_audio_spectrum{
        Message::ID::AudioSpectrum,
        [this](const Message* const p) {
            const auto message = *reinterpret_cast<const AudioSpectrumMessage*>(p);
            this->audio_spectrum_data = message.data;
            this->audio_spectrum_update = true;
        }};
    MessageHandlerRegistration message_handler_frame_sync{
        Message::ID::DisplayFrameSync,
        [this](const Message* const) {
            if (this->channel_fifo) {
                ChannelSpectrum channel_spectrum;
                while (channel_fifo->out(channel_spectrum)) {
                    this->on_channel_spectrum(channel_spectrum);
                }
            }
            if (this->audio_spectrum_update) {
                this->audio_spectrum_update = false;
                this->on_audio_spectrum();
            }
        }};

    void on_channel_spectrum(const ChannelSpectrum& spectrum);
    void on_audio_spectrum();
};

} /* namespace tv */
}  // namespace ui::external_app::fpv_rx

#endif /*__UI_FPV_TV_H__*/
