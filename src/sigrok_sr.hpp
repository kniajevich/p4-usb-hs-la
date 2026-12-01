#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace p4_la {

namespace detail {

inline uint32_t crc32_ieee(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = static_cast<uint32_t>(-(static_cast<int32_t>(crc & 1u)));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

inline void write_le16(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
}

inline void write_le32(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
}

struct ZipEntry {
    std::string name;
    std::vector<uint8_t> data;
    uint32_t crc32 = 0;
    uint32_t local_header_offset = 0;
};

}  // namespace detail

// Writes an uncompressed (STORE) ZIP archive compatible with sigrok .sr format.
inline bool write_sigrok_sr(const std::string& output_path, uint64_t samplerate_hz,
                            uint8_t num_channels, const std::vector<uint8_t>& samples) {
    if (num_channels == 0 || num_channels > 8) {
        return false;
    }

    std::string metadata = "[global]\nsigrok version=0.5.2\n\n[device 1]\ncapturefile=logic-1\n"
                           "total probes=" + std::to_string(num_channels) +
                           "\nsamplerate=" + std::to_string(samplerate_hz) + " Hz\n";
    for (uint8_t ch = 0; ch < num_channels; ++ch) {
        metadata += "probe" + std::to_string(ch) + "=D" + std::to_string(ch) + "\n";
    }

    std::vector<detail::ZipEntry> entries(3);
    entries[0].name = "version";
    entries[0].data = {'2'};

    entries[1].name = "metadata";
    entries[1].data.assign(metadata.begin(), metadata.end());

    entries[2].name = "logic-1-1";
    entries[2].data = samples;

    std::vector<uint8_t> archive;
    archive.reserve(samples.size() + 512);

    for (auto& e : entries) {
        e.crc32 = detail::crc32_ieee(e.data.data(), e.data.size());
        e.local_header_offset = static_cast<uint32_t>(archive.size());
        uint32_t sz = static_cast<uint32_t>(e.data.size());
        uint16_t name_len = static_cast<uint16_t>(e.name.size());

        // Local file header (method 0 = STORE)
        detail::write_le32(archive, 0x04034B50u);
        detail::write_le16(archive, 20);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le32(archive, e.crc32);
        detail::write_le32(archive, sz);
        detail::write_le32(archive, sz);
        detail::write_le16(archive, name_len);
        detail::write_le16(archive, 0);
        archive.insert(archive.end(), e.name.begin(), e.name.end());
        archive.insert(archive.end(), e.data.begin(), e.data.end());
    }

    uint32_t cd_start = static_cast<uint32_t>(archive.size());
    for (const auto& e : entries) {
        uint32_t sz = static_cast<uint32_t>(e.data.size());
        uint16_t name_len = static_cast<uint16_t>(e.name.size());

        // Central directory header
        detail::write_le32(archive, 0x02014B50u);
        detail::write_le16(archive, 20);
        detail::write_le16(archive, 20);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le32(archive, e.crc32);
        detail::write_le32(archive, sz);
        detail::write_le32(archive, sz);
        detail::write_le16(archive, name_len);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le16(archive, 0);
        detail::write_le32(archive, 0);
        detail::write_le32(archive, e.local_header_offset);
        archive.insert(archive.end(), e.name.begin(), e.name.end());
    }

    uint32_t cd_size = static_cast<uint32_t>(archive.size()) - cd_start;

    // End of central directory record
    detail::write_le32(archive, 0x06054B50u);
    detail::write_le16(archive, 0);
    detail::write_le16(archive, 0);
    detail::write_le16(archive, static_cast<uint16_t>(entries.size()));
    detail::write_le16(archive, static_cast<uint16_t>(entries.size()));
    detail::write_le32(archive, cd_size);
    detail::write_le32(archive, cd_start);
    detail::write_le16(archive, 0);

    std::FILE* fp = std::fopen(output_path.c_str(), "wb");
    if (!fp) {
        return false;
    }
    size_t written = std::fwrite(archive.data(), 1, archive.size(), fp);
    std::fclose(fp);
    return written == archive.size();
}

}  // namespace p4_la
