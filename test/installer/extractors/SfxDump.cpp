#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "installer/extractors/SfxDump.h"
#include "installer/extractors/SfxDumpStructures.h"

BOOST_AUTO_TEST_CASE(SfxDumpWritesLoopedWaveFile){
    const boost::filesystem::path temp_dir = boost::filesystem::temp_directory_path()
      / boost::filesystem::unique_path("vgears-sfxdump-%%%%-%%%%");
    boost::filesystem::create_directories(temp_dir);

    const boost::filesystem::path fmt_path = temp_dir / "audio.fmt";
    const boost::filesystem::path data_path = temp_dir / "audio.dat";
    const boost::filesystem::path sound_dir = temp_dir / "sounds";
    boost::filesystem::create_directories(sound_dir);

    {
        std::ofstream fmt_file(fmt_path.string().c_str(), std::ios::binary);
        FfWav_header empty_header = {0};
        WAVEFORMATEX empty_format = {0};
        FfWav_header sound_header = {4, 0, 1, 0, 2, 3};
        ADPCMWAVEFORMAT adpcm_format = {0};

        fmt_file.write(reinterpret_cast<const char*>(&empty_header), sizeof empty_header);
        fmt_file.write(reinterpret_cast<const char*>(&empty_format), sizeof empty_format);
        fmt_file.write(reinterpret_cast<const char*>(&sound_header), sizeof sound_header);
        fmt_file.write(reinterpret_cast<const char*>(&adpcm_format), sizeof adpcm_format);
        BOOST_REQUIRE(fmt_file.good());
    }
    {
        std::ofstream data_file(data_path.string().c_str(), std::ios::binary);
        const unsigned char sample_data[] = {0x10, 0x20, 0x30, 0x40};
        data_file.write(reinterpret_cast<const char*>(sample_data), sizeof sample_data);
        BOOST_REQUIRE(data_file.good());
    }

    BOOST_REQUIRE_EQUAL(
      SfxDumpConvert(fmt_path.string().c_str(), data_path.string().c_str(), sound_dir.string().c_str(), nullptr),
      0
    );

    const boost::filesystem::path wav_path = sound_dir / "1.wav";
    BOOST_REQUIRE(boost::filesystem::exists(wav_path));
    BOOST_CHECK(!boost::filesystem::exists(sound_dir / "0.wav"));

    std::ifstream wav_file(wav_path.string().c_str(), std::ios::binary);
    std::vector<char> wav_bytes(
      (std::istreambuf_iterator<char>(wav_file)), std::istreambuf_iterator<char>()
    );
    const size_t expected_size = sizeof(Riff_header) + sizeof(Fmt_chunk)
      + sizeof(Data_chunk) + 4 + sizeof(Loop_chunk);
    BOOST_REQUIRE_EQUAL(wav_bytes.size(), expected_size);
    BOOST_CHECK_EQUAL(std::string(wav_bytes.data(), 4), "RIFF");
    BOOST_CHECK_EQUAL(std::string(wav_bytes.data() + 8, 4), "WAVE");
    BOOST_CHECK_EQUAL(std::string(wav_bytes.data() + 70, 4), "data");
    BOOST_CHECK_EQUAL(std::string(wav_bytes.data() + 82, 4), "fflp");

    uint32_t riff_size = 0;
    std::memcpy(&riff_size, wav_bytes.data() + 4, sizeof riff_size);
    BOOST_CHECK_EQUAL(riff_size, expected_size - 8);

    boost::filesystem::remove_all(temp_dir);
}
namespace{

    // The files of the sounds in a folder of its own, and the folder for the converted ones.
    struct SfxFolder{

        boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("vgears-sfx-%%%%-%%%%");

        SfxFolder(){
            boost::filesystem::create_directories(dir / "out");
        }

        ~SfxFolder(){boost::filesystem::remove_all(dir);}

        template<typename T> static void Put(std::ofstream& file, const T& value){
            file.write(reinterpret_cast<const char*>(&value), sizeof value);
        }

        // A table with a sound of the length and the loop, with or without its format record.
        std::string Table(const uint32_t length, const bool loop, const bool with_format = true, const size_t extra_cut = 0){
            const std::string path = (dir / "t.fmt").string();
            std::ofstream file(path.c_str(), std::ios::binary);
            FfWav_header header = {length, 0, loop ? 1u : 0u, 0, 2, 3};
            Put(file, header);
            if (with_format){
                ADPCMWAVEFORMAT format = {0};
                file.write(reinterpret_cast<const char*>(&format), sizeof format - extra_cut);
            }
            return path;
        }

        std::string Data(const size_t bytes){
            const std::string path = (dir / "t.dat").string();
            std::ofstream file(path.c_str(), std::ios::binary);
            file << std::string(bytes, 'x');
            return path;
        }

        std::string Out(){return (dir / "out").string();}
    };

}

BOOST_FIXTURE_TEST_SUITE(TestSfxDumpErrors, SfxFolder)

BOOST_AUTO_TEST_CASE(InvalidPathsAreRefused){
    BOOST_CHECK_EQUAL(SfxDumpConvert(nullptr, "a", "b", nullptr), 1);
    BOOST_CHECK_EQUAL(SfxDumpConvert("a", nullptr, "b", nullptr), 1);
    BOOST_CHECK_EQUAL(SfxDumpConvert("a", "b", nullptr, nullptr), 1);
    BOOST_CHECK_EQUAL(SfxDumpConvert("a", "b", "", nullptr), 1);
}

BOOST_AUTO_TEST_CASE(MissingFilesAreAnError){
    BOOST_CHECK_EQUAL(SfxDumpConvert((dir / "none.fmt").string().c_str(), (dir / "none.dat").string().c_str(), Out().c_str(), nullptr), 1);
    const std::string table = Table(4, false);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), (dir / "none.dat").string().c_str(), Out().c_str(), nullptr), 1);
}

BOOST_AUTO_TEST_CASE(ASoundWithoutLoopHasNoLoopChunkAndTheFolderMayEndInASlash){
    const std::string table = Table(4, false);
    const std::string data = Data(4);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), data.c_str(), (Out() + "/").c_str(), nullptr), 0);
    BOOST_CHECK_EQUAL(boost::filesystem::file_size(dir / "out" / "0.wav"), sizeof(Riff_header) + sizeof(Fmt_chunk) + sizeof(Data_chunk) + 4);
}

BOOST_AUTO_TEST_CASE(AnEmptyTableConvertsNothing){
    const std::string table = (dir / "empty.fmt").string();
    std::ofstream(table.c_str()).close();
    const std::string data = Data(0);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), data.c_str(), Out().c_str(), nullptr), 0);
    BOOST_CHECK(boost::filesystem::is_empty(dir / "out"));
}

BOOST_AUTO_TEST_CASE(ATruncatedTableIsAnError){
    const std::string table = (dir / "cut.fmt").string();
    {
        std::ofstream file(table.c_str(), std::ios::binary);
        file << "abc";
    }
    const std::string data = Data(0);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), data.c_str(), Out().c_str(), nullptr), 1);
}

BOOST_AUTO_TEST_CASE(ATruncatedFormatRecordIsAnError){
    const std::string table = Table(4, true, true, 4);
    const std::string data = Data(4);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), data.c_str(), Out().c_str(), nullptr), 1);
    const std::string no_format = Table(4, true, false);
    BOOST_CHECK_EQUAL(SfxDumpConvert(no_format.c_str(), data.c_str(), Out().c_str(), nullptr), 1);
}

BOOST_AUTO_TEST_CASE(TruncatedAudioIsAnError){
    const std::string table = Table(100, true);
    const std::string data = Data(10);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), data.c_str(), Out().c_str(), nullptr), 1);
}

BOOST_AUTO_TEST_CASE(AFolderThatDoesNotExistIsAnError){
    const std::string table = Table(4, true);
    const std::string data = Data(4);
    BOOST_CHECK_EQUAL(SfxDumpConvert(table.c_str(), data.c_str(), (dir / "missing" / "deep").string().c_str(), nullptr), 1);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_CASE(SfxDumpGivesTheTimeTheSoundsLoopFrom){
    const boost::filesystem::path temp_dir = boost::filesystem::temp_directory_path()
      / boost::filesystem::unique_path("vgears-sfxdump-%%%%-%%%%");
    boost::filesystem::create_directories(temp_dir / "sounds");
    const boost::filesystem::path fmt_path = temp_dir / "audio.fmt";
    const boost::filesystem::path data_path = temp_dir / "audio.dat";
    {
        std::ofstream fmt_file(fmt_path.string().c_str(), std::ios::binary);
        // The start is in bytes of 16 bit samples: 88200 bytes of a mono sound at 22050 Hz are 2 s.
        FfWav_header looped = {4, 0, 1, 0, 88200, 88204};
        ADPCMWAVEFORMAT format = {0};
        format.wfx.nChannels = 1;
        format.wfx.nSamplesPerSec = 22050;
        FfWav_header single = {4, 4, 0, 0, 0, 0};
        fmt_file.write(reinterpret_cast<const char*>(&looped), sizeof looped);
        fmt_file.write(reinterpret_cast<const char*>(&format), sizeof format);
        fmt_file.write(reinterpret_cast<const char*>(&single), sizeof single);
        fmt_file.write(reinterpret_cast<const char*>(&format), sizeof format);
    }
    {
        std::ofstream data_file(data_path.string().c_str(), std::ios::binary);
        const char sample_data[8] = {0};
        data_file.write(sample_data, sizeof sample_data);
    }
    std::vector<double> loops(750, 5.0);
    BOOST_REQUIRE_EQUAL(SfxDumpConvert(
      fmt_path.string().c_str(), data_path.string().c_str(), (temp_dir / "sounds").string().c_str(),
      loops.data()
    ), 0);
    BOOST_CHECK_CLOSE(loops[0], 2.0, 0.001);
    BOOST_CHECK_EQUAL(loops[1], -1.0);
    BOOST_CHECK_EQUAL(loops[2], -1.0);
    boost::filesystem::remove_all(temp_dir);
}
