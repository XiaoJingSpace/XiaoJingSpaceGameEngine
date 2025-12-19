# CMake generated Testfile for 
# Source directory: D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core
# Build directory: D:/WorkSpace/XiaoJingSpaceGameEngine/build/Tests/Core
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(CoreMathTests "D:/WorkSpace/XiaoJingSpaceGameEngine/build/bin/Debug/CoreMathTests.exe")
  set_tests_properties(CoreMathTests PROPERTIES  _BACKTRACE_TRIPLES "D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;17;add_test;D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;0;")
elseif("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(CoreMathTests "D:/WorkSpace/XiaoJingSpaceGameEngine/build/bin/Release/CoreMathTests.exe")
  set_tests_properties(CoreMathTests PROPERTIES  _BACKTRACE_TRIPLES "D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;17;add_test;D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;0;")
elseif("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(CoreMathTests "D:/WorkSpace/XiaoJingSpaceGameEngine/build/bin/MinSizeRel/CoreMathTests.exe")
  set_tests_properties(CoreMathTests PROPERTIES  _BACKTRACE_TRIPLES "D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;17;add_test;D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;0;")
elseif("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(CoreMathTests "D:/WorkSpace/XiaoJingSpaceGameEngine/build/bin/RelWithDebInfo/CoreMathTests.exe")
  set_tests_properties(CoreMathTests PROPERTIES  _BACKTRACE_TRIPLES "D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;17;add_test;D:/WorkSpace/XiaoJingSpaceGameEngine/Tests/Core/CMakeLists.txt;0;")
else()
  add_test(CoreMathTests NOT_AVAILABLE)
endif()
