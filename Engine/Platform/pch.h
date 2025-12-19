#pragma once

// Precompiled header for EnginePlatform
// This file must be included FIRST in all source files to prevent MSVC namespace resolution issues

// Include all standard library headers that are commonly used
// This ensures std namespace is properly resolved before Engine namespace is entered
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <algorithm>
#include <functional>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <thread>
#include <mutex>
#include <locale>

// Windows-specific headers
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#include <psapi.h>
#include <fileapi.h>
#include <io.h>
#include <direct.h>
#endif

// Ensure std namespace is fully defined before any Engine headers
// This prevents MSVC from incorrectly resolving std as Engine::std
