# Core Engine Tests

# Math tests
add_executable(CoreMathTests
    Math/Vector3dTest.cpp
    Math/QuaterniondTest.cpp
)

target_link_libraries(CoreMathTests
    PRIVATE
    EngineCore
    GTest::gtest
    GTest::gtest_main
)

# Add test to CTest
add_test(NAME CoreMathTests COMMAND CoreMathTests)

# ECS tests (if ECS module exists)
# add_executable(CoreECSTests
#     ECS/EntityTest.cpp
#     ECS/ComponentTest.cpp
# )
# 
# target_link_libraries(CoreECSTests
#     PRIVATE
#     EngineCore
#     GTest::gtest
#     GTest::gtest_main
# )
# 
# add_test(NAME CoreECSTests COMMAND CoreECSTests)
