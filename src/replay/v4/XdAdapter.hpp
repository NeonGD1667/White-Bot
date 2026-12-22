#pragma once
#include "../gdr.hpp"
#include <span>
#include <string_view>

namespace wb::v4 {

/// Parse classic XD text macro into gdr::Replay without touching Global.
gdr::Result<gdr::Replay> importXd(std::span<const char> text, size_t maxBytes = 64u * 1024u * 1024u);
gdr::Result<gdr::Replay> importXdFile(std::string_view path, size_t maxBytes = 64u * 1024u * 1024u);

} // namespace wb::v4
