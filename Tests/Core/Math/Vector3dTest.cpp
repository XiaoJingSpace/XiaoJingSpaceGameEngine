#include <gtest/gtest.h>
#include <Engine/Core/Math/Vector3d.h>

using namespace Engine::Math;

TEST(Vector3dTest, DefaultConstructor)
{
    Vector3d v;
    EXPECT_DOUBLE_EQ(v.x, 0.0);
    EXPECT_DOUBLE_EQ(v.y, 0.0);
    EXPECT_DOUBLE_EQ(v.z, 0.0);
}

TEST(Vector3dTest, ParameterizedConstructor)
{
    Vector3d v(1.0, 2.0, 3.0);
    EXPECT_DOUBLE_EQ(v.x, 1.0);
    EXPECT_DOUBLE_EQ(v.y, 2.0);
    EXPECT_DOUBLE_EQ(v.z, 3.0);
}

TEST(Vector3dTest, Addition)
{
    Vector3d a(1.0, 2.0, 3.0);
    Vector3d b(4.0, 5.0, 6.0);
    Vector3d result = a + b;
    
    EXPECT_DOUBLE_EQ(result.x, 5.0);
    EXPECT_DOUBLE_EQ(result.y, 7.0);
    EXPECT_DOUBLE_EQ(result.z, 9.0);
}

TEST(Vector3dTest, Subtraction)
{
    Vector3d a(5.0, 7.0, 9.0);
    Vector3d b(1.0, 2.0, 3.0);
    Vector3d result = a - b;
    
    EXPECT_DOUBLE_EQ(result.x, 4.0);
    EXPECT_DOUBLE_EQ(result.y, 5.0);
    EXPECT_DOUBLE_EQ(result.z, 6.0);
}

TEST(Vector3dTest, ScalarMultiplication)
{
    Vector3d v(1.0, 2.0, 3.0);
    Vector3d result = v * 2.0;
    
    EXPECT_DOUBLE_EQ(result.x, 2.0);
    EXPECT_DOUBLE_EQ(result.y, 4.0);
    EXPECT_DOUBLE_EQ(result.z, 6.0);
}

TEST(Vector3dTest, Magnitude)
{
    Vector3d v(3.0, 4.0, 0.0);
    double mag = v.magnitude();
    
    EXPECT_DOUBLE_EQ(mag, 5.0);
}

TEST(Vector3dTest, Normalize)
{
    Vector3d v(3.0, 4.0, 0.0);
    Vector3d normalized = v.normalized();
    double mag = normalized.magnitude();
    
    EXPECT_NEAR(mag, 1.0, 1e-9);
}

TEST(Vector3dTest, DotProduct)
{
    Vector3d a(1.0, 2.0, 3.0);
    Vector3d b(4.0, 5.0, 6.0);
    double dot = Vector3d::dot(a, b);
    
    EXPECT_DOUBLE_EQ(dot, 32.0); // 1*4 + 2*5 + 3*6 = 4 + 10 + 18 = 32
}

TEST(Vector3dTest, CrossProduct)
{
    Vector3d a(1.0, 0.0, 0.0);
    Vector3d b(0.0, 1.0, 0.0);
    Vector3d cross = Vector3d::cross(a, b);
    
    EXPECT_DOUBLE_EQ(cross.x, 0.0);
    EXPECT_DOUBLE_EQ(cross.y, 0.0);
    EXPECT_DOUBLE_EQ(cross.z, 1.0);
}
