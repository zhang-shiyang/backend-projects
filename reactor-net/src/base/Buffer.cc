#include "reactor/base/Buffer.h"

#include <algorithm>
#include <cassert>
#include <cstring>

#include "reactor/base/Log.h"

namespace reactor {

Buffer::Buffer() : _buffer(kBufferDefaultSize), _reader_idx(0), _writer_idx(0) {}

char *Buffer::Begin() { return &*_buffer.begin(); }

char *Buffer::WritePosition() { return Begin() + _writer_idx; }

char *Buffer::ReadPosition() { return Begin() + _reader_idx; }

uint64_t Buffer::TailIdleSize() const { return _buffer.size() - _writer_idx; }

uint64_t Buffer::HeadIdleSize() const { return _reader_idx; }

uint64_t Buffer::ReadableSize() const { return _writer_idx - _reader_idx; }

void Buffer::MoveReadOffset(uint64_t len) {
    if (len == 0) return;
    assert(len <= ReadableSize());
    _reader_idx += len;
}

void Buffer::MoveWriteOffset(uint64_t len) {
    assert(len <= TailIdleSize());
    _writer_idx += len;
}

void Buffer::EnsureWriteSpace(uint64_t len) {
    if (TailIdleSize() >= len) {
        return;
    }
    if (len <= TailIdleSize() + HeadIdleSize()) {
        uint64_t rsz = ReadableSize();
        std::copy(ReadPosition(), ReadPosition() + rsz, Begin());
        _reader_idx = 0;
        _writer_idx = rsz;
    } else {
        REACTOR_DBG_LOG("RESIZE %lu", static_cast<unsigned long>(_writer_idx + len));
        _buffer.resize(_writer_idx + len);
    }
}

void Buffer::Write(const void *data, uint64_t len) {
    if (len == 0) return;
    EnsureWriteSpace(len);
    const char *d = static_cast<const char *>(data);
    std::copy(d, d + len, WritePosition());
}

void Buffer::WriteAndPush(const void *data, uint64_t len) {
    Write(data, len);
    MoveWriteOffset(len);
}

void Buffer::WriteString(const std::string &data) { Write(data.c_str(), data.size()); }

void Buffer::WriteStringAndPush(const std::string &data) {
    WriteString(data);
    MoveWriteOffset(data.size());
}

void Buffer::WriteBuffer(Buffer &data) { Write(data.ReadPosition(), data.ReadableSize()); }

void Buffer::WriteBufferAndPush(Buffer &data) {
    WriteBuffer(data);
    MoveWriteOffset(data.ReadableSize());
}

void Buffer::Read(void *buf, uint64_t len) {
    assert(len <= ReadableSize());
    std::copy(ReadPosition(), ReadPosition() + len, static_cast<char *>(buf));
}

void Buffer::ReadAndPop(void *buf, uint64_t len) {
    Read(buf, len);
    MoveReadOffset(len);
}

std::string Buffer::ReadAsString(uint64_t len) {
    assert(len <= ReadableSize());
    std::string str;
    str.resize(len);
    Read(&str[0], len);
    return str;
}

std::string Buffer::ReadAsStringAndPop(uint64_t len) {
    assert(len <= ReadableSize());
    std::string str = ReadAsString(len);
    MoveReadOffset(len);
    return str;
}

char *Buffer::FindLF() {
    return static_cast<char *>(memchr(ReadPosition(), '\n', ReadableSize()));
}

std::string Buffer::GetLine() {
    char *pos = FindLF();
    if (pos == nullptr) {
        return "";
    }
    return ReadAsString(pos - ReadPosition() + 1);
}

std::string Buffer::GetLineAndPop() {
    std::string str = GetLine();
    MoveReadOffset(str.size());
    return str;
}

void Buffer::Clear() {
    _reader_idx = 0;
    _writer_idx = 0;
}

}  // namespace reactor
