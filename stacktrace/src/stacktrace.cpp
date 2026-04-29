#include "stacktrace/stacktrace.h"

#include <sstream>
#include <iomanip>

#ifdef STACKTRACE_HAS_BOOST
#include <boost/stacktrace.hpp>
#endif

namespace stacktrace {

Stacktrace::Stacktrace(size_t max_frames) {
    frames_.reserve(max_frames);
    capture_impl();
}

Stacktrace::~Stacktrace() = default;

std::string Stacktrace::to_string() const {
#ifdef STACKTRACE_HAS_BOOST
    std::ostringstream oss;
    oss << boost::stacktrace::stacktrace();
    return oss.str();
#else
    return to_string_simple();
#endif
}

std::string Stacktrace::to_string_simple() const {
    std::ostringstream oss;
    oss << "Stacktrace (" << frames_.size() << " frames):\n";

    for (size_t i = 0; i < frames_.size(); ++i) {
        const auto& frame = frames_[i];
        oss << std::setw(2) << i << "# ";

        if (!frame.symbol.empty()) {
            oss << demangle(frame.symbol.c_str());
        } else if (frame.address) {
            oss << "0x" << std::hex << reinterpret_cast<uintptr_t>(frame.address);
        } else {
            oss << "(unknown)";
        }

        if (!frame.filename.empty()) {
            oss << " in " << frame.filename;
            if (frame.line_number > 0) {
                oss << ":" << std::dec << frame.line_number;
            }
        }

        oss << "\n";
    }
    return oss.str();
}

std::string Stacktrace::capture(size_t max_frames) {
    Stacktrace st(max_frames);
    return st.to_string();
}

// Default capture_impl when Boost is available - stacktrace is captured by Boost
void Stacktrace::capture_impl() {
#ifdef STACKTRACE_HAS_BOOST
    // When using Boost, the actual capture happens in to_string()
    // This is a no-op placeholder
#else
    // Non-boost implementations define their own capture_impl
#endif
}

} // namespace stacktrace
