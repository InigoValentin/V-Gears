/*
 * Copyright (C) 2022 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#pragma once

#include <cmath>
#include <ogg/ogg.h>
#include <string>
#include <vector>
#include <vorbis/codec.h>
#include <vorbis/vorbisenc.h>

/**
 * Makes the bytes of an Ogg Vorbis file with a sine wave, so that the tests of the audio can play a file without
 * having one of the game.
 *
 * @param[in] seconds Duration of the sound.
 * @param[in] rate Samples per second.
 * @param[in] frequency Frequency of the wave in Hz.
 */
inline std::string BuildOgg(const float seconds = 0.5f, const long rate = 22050, const float frequency = 440.0f){
    std::string result;
    vorbis_info info;
    vorbis_info_init(&info);
    vorbis_encode_init_vbr(&info, 1, rate, 0.1f);
    vorbis_comment comment;
    vorbis_comment_init(&comment);
    vorbis_dsp_state dsp;
    vorbis_block block;
    vorbis_analysis_init(&dsp, &info);
    vorbis_block_init(&dsp, &block);
    ogg_stream_state stream;
    ogg_stream_init(&stream, 1);
    ogg_packet header, header_comment, header_code;
    vorbis_analysis_headerout(&dsp, &comment, &header, &header_comment, &header_code);
    ogg_stream_packetin(&stream, &header);
    ogg_stream_packetin(&stream, &header_comment);
    ogg_stream_packetin(&stream, &header_code);
    ogg_page page;
    auto write_pages = [&](bool flush){
        while ((flush ? ogg_stream_flush(&stream, &page) : ogg_stream_pageout(&stream, &page)) != 0){
            result.append(reinterpret_cast<char*>(page.header), page.header_len);
            result.append(reinterpret_cast<char*>(page.body), page.body_len);
        }
    };
    write_pages(true);
    const long total = static_cast<long>(seconds * rate);
    long written = 0;
    while (written <= total){
        const long count = std::min<long>(1024, total - written);
        if (count > 0){
            float** buffer = vorbis_analysis_buffer(&dsp, count);
            for (long i = 0; i < count; ++ i)
                buffer[0][i] = 0.3f * std::sin(2.0f * 3.14159265f * frequency * static_cast<float>(written + i) / rate);
            vorbis_analysis_wrote(&dsp, count);
            written += count;
        }
        else{
            vorbis_analysis_wrote(&dsp, 0);
            written ++;
        }
        while (vorbis_analysis_blockout(&dsp, &block) == 1){
            vorbis_analysis(&block, nullptr);
            vorbis_bitrate_addblock(&block);
            ogg_packet packet;
            while (vorbis_bitrate_flushpacket(&dsp, &packet)){
                ogg_stream_packetin(&stream, &packet);
                write_pages(false);
            }
        }
    }
    write_pages(true);
    ogg_stream_clear(&stream);
    vorbis_block_clear(&block);
    vorbis_dsp_clear(&dsp);
    vorbis_comment_clear(&comment);
    vorbis_info_clear(&info);
    return result;
}
