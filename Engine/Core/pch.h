#pragma once

// Precompiled header for EngineCore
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
#include <random>
#include <filesystem>
#include <thread>
#include <mutex>
#include <locale>

// Ensure std namespace is fully defined before any Engine headers
// This prevents MSVC from incorrectly resolving std as Engine::std
