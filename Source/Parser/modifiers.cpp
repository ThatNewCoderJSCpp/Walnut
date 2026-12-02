#include "Parser/modifiers.hpp"

namespace walnut {
namespace modifiers {

const char* RawModifiers::flag_name(Flag f) noexcept {
    switch (f) {
        case Flag::Const:       return "const";
        case Flag::Constexpr:   return "constexpr";
        case Flag::Constinit:   return "constinit";
        case Flag::Hoisted:     return "hoisted";
        case Flag::Inline:      return "inline";
        case Flag::Static:      return "static";
        case Flag::Hidden:      return "hidden";
        case Flag::Local:       return "local";
        case Flag::Global:      return "global";
        case Flag::Extern:      return "extern";
        case Flag::Volatile:    return "volatile";
        case Flag::ThreadLocal: return "threadlocal";
        case Flag::Mutable:     return "mutable";
        case Flag::Friend:      return "friend";
        case Flag::Lazy:        return "lazy";
        case Flag::LazyThreadsafe: return "threadsafe";
        case Flag::None:        return "none";
    }
    return "unknown";
}

void RawModifiers::write_to(std::ostream& os) const {
    if (empty()) {
        os << "<none> ";
        return;
    }

    static constexpr struct {
        Flag flag;
        const char* text;
    } table[] = {
        { Flag::Const,       "const "       },
        { Flag::Constexpr,   "constexpr "   },
        { Flag::Hoisted,     "hoisted "     },
        { Flag::Inline,      "inline "      },
        { Flag::Static,      "static "      },
        { Flag::Hidden,      "hidden "      },
        { Flag::Local,       "local "       },
        { Flag::Global,      "global "      },
        { Flag::Extern,      "extern "      },
        { Flag::Volatile,    "volatile "    },
        { Flag::Mutable,     "mutable "     },
        { Flag::Constinit,   "constinit "   },
        { Flag::ThreadLocal, "threadlocal " },
        { Flag::Friend,      "friend "      },
        { Flag::Lazy,        "lazy "        },
        { Flag::LazyThreadsafe, "threadsafe " }
    };

    if (m_lazy_public) os << "public ";
    for (auto&& entry : table) { if (has(entry.flag)) { os << entry.text; }}
    if (m_linkage == Linkage::C) os << "\"C\" ";
    else if (m_linkage == Linkage::Cpp) os << "\"C++\" ";
}

void FunctionQualifiers::write_to(std::ostream& os) const {
    if (empty()) {
        os << "none ";
        return;
    }

    static constexpr struct {
        Flag flag;
        const char* text;
    } table[] = {
        { Flag::Const,     "const "     },
        { Flag::Consteval, "consteval " },
        { Flag::Explicit,  "explicit "  },
        { Flag::LValueRef, "& "         },
        { Flag::Noexcept,  "noexcept "  },
        { Flag::Override,  "override "  },
        { Flag::RValueRef, "&& "        },
        { Flag::Virtual,   "virtual "   },
        { Flag::Abstract,  "abstract "  },
        { Flag::Async,     "async "     },
        { Flag::Mutable,   "mutable "   }
    };

    for (auto&& entry : table) { if (has(entry.flag)) { os << entry.text; }}

    if (has(Flag::Memo)) {
        os << "memo";
        if (m_memo_capacity) os << "(" << m_memo_capacity << ")";
        os << (has(Flag::MemoThreadsafe) ? " threadsafe " : " ");
    }

    if (has(Flag::Nodiscard)) {
        if (m_nodiscard_message.empty()) { os << "nodiscard "; }
        else { os << "nodiscard(\"" << m_nodiscard_message << "\") "; }
    }
}

const char* FunctionQualifiers::flag_name(Flag f) noexcept {
    switch (f) {
        case Flag::Const:     return "const";
        case Flag::Consteval: return "consteval";
        case Flag::Explicit:  return "explicit";
        case Flag::LValueRef: return "&";
        case Flag::Noexcept:  return "noexcept";
        case Flag::Override:  return "override";
        case Flag::RValueRef: return "&&";
        case Flag::Virtual:   return "virtual";
        case Flag::Abstract:  return "abstract";
        case Flag::Async:     return "async";
        case Flag::Mutable:   return "mutable";
        case Flag::Nodiscard: return "nodiscard";
        case Flag::Memo:      return "memo";
        case Flag::MemoThreadsafe: return "threadsafe";
        case Flag::None:      return "none";
    }
    return "unknown";
}

} // namespace modifiers
} // namespace walnut
