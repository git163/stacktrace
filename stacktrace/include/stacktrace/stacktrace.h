#pragma once

#include <string>
#include <vector>

namespace stacktrace {

struct Frame {
    void* address = nullptr;
    std::string symbol;
    std::string filename;
    int line_number = 0;
};

class Stacktrace {
public:
    static const size_t DEFAULT_MAX_FRAMES = 64;

    Stacktrace(size_t max_frames = DEFAULT_MAX_FRAMES);
    ~Stacktrace();

    std::string to_string() const;
    std::string to_string_simple() const;

    const std::vector<Frame>& frames() const { return frames_; }
    size_t size() const { return frames_.size(); }
    bool empty() const { return frames_.empty(); }

    static std::string capture(size_t max_frames = DEFAULT_MAX_FRAMES);

private:
    void capture_impl();

    std::vector<Frame> frames_;
};

std::string demangle(const char* name);

} // namespace stacktrace
