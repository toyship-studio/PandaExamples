#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace nl::Wire {

// Little-endian values in a byte buffer: the messages between the devices and the save file.
class Writer {
public:
    std::vector<uint8_t> bytes;

    void u8(uint8_t v) {
        bytes.push_back(v);
    }
    void u16(uint16_t v) {
        u8(static_cast<uint8_t>(v));
        u8(static_cast<uint8_t>(v >> 8));
    }
    void u32(uint32_t v) {
        u16(static_cast<uint16_t>(v));
        u16(static_cast<uint16_t>(v >> 16));
    }
    void i16(int16_t v) {
        u16(static_cast<uint16_t>(v));
    }
    void f32(float v) {
        uint32_t bits;
        std::memcpy(&bits, &v, 4);
        u32(bits);
    }
    void str(const std::string &s) {
        u16(static_cast<uint16_t>(s.size()));
        bytes.insert(bytes.end(), s.begin(), s.end());
    }
};

class Reader {
public:
    Reader(const uint8_t *data, size_t size)
        : m_data(data)
        , m_size(size) {}

    bool ok() const {
        return !m_failed;
    }
    size_t left() const {
        return m_size - m_at;
    }
    uint8_t u8() {
        if (m_at + 1 > m_size) {
            m_failed = true;
            return 0;
        }
        return m_data[m_at++];
    }
    uint16_t u16() {
        const uint16_t lo = u8();
        const uint16_t hi = u8();
        return static_cast<uint16_t>(lo | (hi << 8));
    }
    uint32_t u32() {
        const uint32_t lo = u16();
        const uint32_t hi = u16();
        return lo | (hi << 16);
    }
    int16_t i16() {
        return static_cast<int16_t>(u16());
    }
    float f32() {
        const uint32_t bits = u32();
        float v;
        std::memcpy(&v, &bits, 4);
        return v;
    }
    std::string str() {
        const uint16_t n = u16();
        if (m_at + n > m_size) {
            m_failed = true;
            return {};
        }
        std::string s(reinterpret_cast<const char *>(m_data + m_at), n);
        m_at += n;
        return s;
    }

private:
    const uint8_t *m_data;
    size_t m_size;
    size_t m_at = 0;
    bool m_failed = false;
};

} // namespace nl::Wire
