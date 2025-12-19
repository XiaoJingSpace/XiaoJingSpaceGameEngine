#include <gtest/gtest.h>
#include <Engine/Core/Math/Quaterniond.h>
#include <Engine/Core/Math/Vector3d.h>
#include <cmath>

using namespace Engine::Math;

TEST(QuaterniondTest, DefaultConstructor)
{
    Quaterniond q;
    EXPECT_DOUBLE_EQ(q.w, 1.0);
    EXPECT_DOUBLE_EQ(q.x, 0.0);
    EXPECT_DOUBLE_EQ(q.y, 0.0);
    EXPECT_DOUBLE_EQ(q.z, 0.0);
}

TEST(QuaterniondTest, ParameterizedConstructor)
{
    Quaterniond q(1.0, 2.0, 3.0, 4.0);
    EXPECT_DOUBLE_EQ(q.w, 1.0);
    EXPECT_DOUBLE_EQ(q.x, 2.0);
    EXPECT_DOUBLE_EQ(q.y, 3.0);
    EXPECT_DOUBLE_EQ(q.z, 4.0);
}

TEST(QuaterniondTest, Identity)
{
    Quaterniond q = Quaterniond::identity;
    EXPECT_DOUBLE_EQ(q.w, 1.0);
    EXPECT_DOUBLE_EQ(q.x, 0.0);
    EXPECT_DOUBLE_EQ(q.y, 0.0);
    EXPECT_DOUBLE_EQ(q.z, 0.0);
}

TEST(QuaterniondTest, FromAxisAngle)
{
    Vector3d axis(0.0, 1.0, 0.0); // Y-axis
    double angle = 90.0; // 90 degrees
    Quaterniond q = Quaterniond::angleAxis(angle, axis);
    
    // Check that it's normalized
    double mag = q.magnitude();
    EXPECT_NEAR(mag, 1.0, 1e-9);
}

TEST(QuaterniondTest, Multiplication)
{
    Quaterniond q1(1.0, 0.0, 0.0, 0.0); // Identity
    Quaterniond q2(0.0, 1.0, 0.0, 0.0); // 180 degrees around X-axis
    Quaterniond result = q1 * q2;
    
    EXPECT_DOUBLE_EQ(result.w, 0.0);
    EXPECT_DOUBLE_EQ(result.x, 1.0);
    EXPECT_DOUBLE_EQ(result.y, 0.0);
    EXPECT_DOUBLE_EQ(result.z, 0.0);
}

TEST(QuaterniondTest, Normalize)
{
    Quaterniond q(2.0, 2.0, 2.0, 2.0);
    Quaterniond normalized = q.normalized();
    
    double mag = normalized.magnitude();
    EXPECT_NEAR(mag, 1.0, 1e-9);
}

TEST(QuaterniondTest, Inverse)
{
    Quaterniond q(0.0, 0.0, 0.0, 1.0); // Identity
    Quaterniond inv = q.inverse();
    
    EXPECT_DOUBLE_EQ(inv.w, 1.0);
    EXPECT_DOUBLE_EQ(inv.x, 0.0);
    EXPECT_DOUBLE_EQ(inv.y, 0.0);
    EXPECT_DOUBLE_EQ(inv.z, 0.0);
}
