#pragma once
#include <string>
namespace translation {
// Text is the existing German UI or English Runner message. Unknown text is preserved.
std::wstring text(const std::wstring& source, bool english);
}
