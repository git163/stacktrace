#include "Stacktrace/Stacktrace.h"

#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <array>

#ifdef STACKTRACE_HAS_BOOST
#include <boost/stacktrace.hpp>
#endif

#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <dlfcn.h>
#endif

namespace StacktraceNS {

Stacktrace::Stacktrace(size_t maxFrames) {
    frames_.reserve(maxFrames);
    CaptureImpl();
}

Stacktrace::~Stacktrace() = default;

std::string Stacktrace::ResolveAddress(void* address) {
    std::string result;

#ifdef __APPLE__
    Dl_info info;
    if (dladdr(address, &info) && info.dli_fname && info.dli_fbase) {
        uintptr_t slide = reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(info.dli_fbase);

        char cmd[1024];
        snprintf(cmd, sizeof(cmd),
            "atos -o \"%s\" -l 0x%lx 0x%lx 2>/dev/null | head -1",
            info.dli_fname, reinterpret_cast<uintptr_t>(info.dli_fbase), reinterpret_cast<uintptr_t>(address));

        FILE* f = popen(cmd, "r");
        if (f) {
            char line[512] = {0};
            if (fgets(line, sizeof(line), f)) {
                size_t len = strlen(line);
                while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = 0;
                if (len > 0) {
                    result = line;
                }
            }
            pclose(f);
        }

        if (result.empty()) {
            snprintf(cmd, sizeof(cmd),
                " atos -o \"%s\" 0x%lx 2>/dev/null | head -1",
                info.dli_fname, reinterpret_cast<uintptr_t>(address));
            f = popen(cmd, "r");
            if (f) {
                char line[512] = {0};
                if (fgets(line, sizeof(line), f)) {
                    size_t len = strlen(line);
                    while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = 0;
                    if (len > 0) {
                        result = line;
                    }
                }
                pclose(f);
            }
        }
    }
#else
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "addr2line -e /proc/self/exe -f 0x%lx 2>/dev/null | head -2",
             reinterpret_cast<uintptr_t>(address));
    FILE* f = popen(cmd, "r");
    if (f) {
        char func[128] = {0}, loc[128] = {0};
        if (fgets(func, sizeof(func), f) && fgets(loc, sizeof(loc), f)) {
            size_t len;
            len = strlen(func); if (len > 0 && func[len-1] == '\n') func[len-1] = 0;
            len = strlen(loc); if (len > 0 && loc[len-1] == '\n') loc[len-1] = 0;
            result = std::string(func) + " at " + loc;
        }
        pclose(f);
    }
#endif

    return result;
}

std::string Stacktrace::ToString() const {
#ifdef STACKTRACE_HAS_BOOST
    std::ostringstream oss;
    const auto& st = boost::stacktrace::stacktrace();
    for (size_t i = 0; i < st.size(); ++i) {
        const void* addr = st[i].address();
        oss << std::setw(2) << i << "# ";

        std::string name = st[i].name();
        if (!name.empty()) {
            oss << Demangle(name.c_str());
        } else {
            oss << "0x" << std::hex << reinterpret_cast<uintptr_t>(addr);
        }
        oss << "\n";

        std::string resolved = ResolveAddress(const_cast<void*>(addr));
        if (!resolved.empty()) {
            oss << "    -> " << resolved << "\n";
        }
    }
    return oss.str();
#else
    return ToStringWithLineInfo();
#endif
}

std::string Stacktrace::ToStringWithLineInfo() const {
    std::ostringstream oss;
    oss << "Stacktrace (" << frames_.size() << " frames):\n";

    for (size_t i = 0; i < frames_.size(); ++i) {
        const auto& frame = frames_[i];
        oss << std::setw(2) << i << "# ";

        if (!frame.symbol.empty()) {
            oss << Demangle(frame.symbol.c_str());
        } else if (frame.address) {
            oss << "0x" << std::hex << reinterpret_cast<uintptr_t>(frame.address);
        } else {
            oss << "(unknown)";
        }

        if (!frame.filename.empty()) {
            oss << " in " << frame.filename;
            if (frame.lineNumber > 0) {
                oss << ":" << std::dec << frame.lineNumber;
            }
        }

        oss << "\n";

        if (frame.address) {
            std::string resolved = ResolveAddress(frame.address);
            if (!resolved.empty()) {
                oss << "    -> " << resolved << "\n";
            }
        }
    }
    return oss.str();
}

std::string Stacktrace::ToStringSimple() const {
    return ToStringWithLineInfo();
}

std::string Stacktrace::Capture(size_t maxFrames) {
    Stacktrace st(maxFrames);
    return st.ToString();
}

void Stacktrace::CaptureImpl() {
#ifdef STACKTRACE_HAS_BOOST
    // When using Boost, the actual capture happens in ToString()
#else
    // Non-boost implementations define their own CaptureImpl
#endif
}

std::string Demangle(const char* name) {
    if (!name) return "";

    int status = 0;
    std::unique_ptr<char, decltype(&std::free)> demangled(
        abi::__cxa_demangle(name, nullptr, nullptr, &status),
        std::free
    );

    if (status == 0 && demangled) {
        return demangled.get();
    }
    return name;
}

} // namespace StacktraceNS
