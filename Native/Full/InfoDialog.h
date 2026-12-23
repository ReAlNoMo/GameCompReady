#pragma once
#include <windows.h>
#include "Programs.h"
#include <vector>
namespace infodialog { void show(HWND owner, bool english, const std::vector<programs::App>& apps); }
