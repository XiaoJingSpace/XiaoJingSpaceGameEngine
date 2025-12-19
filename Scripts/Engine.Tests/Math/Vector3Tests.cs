using Xunit;
using Engine;

namespace Engine.Tests.Math
{
    public class Vector3Tests
    {
        [Fact]
        public void DefaultConstructor_ShouldCreateZeroVector()
        {
            Vector3 v = new Vector3();
            Assert.Equal(0f, v.x);
            Assert.Equal(0f, v.y);
            Assert.Equal(0f, v.z);
        }

        [Fact]
        public void ParameterizedConstructor_ShouldSetValues()
        {
            Vector3 v = new Vector3(1f, 2f, 3f);
            Assert.Equal(1f, v.x);
            Assert.Equal(2f, v.y);
            Assert.Equal(3f, v.z);
        }

        [Fact]
        public void TwoParameterConstructor_ShouldSetZToZero()
        {
            Vector3 v = new Vector3(1f, 2f);
            Assert.Equal(1f, v.x);
            Assert.Equal(2f, v.y);
            Assert.Equal(0f, v.z);
        }

        [Fact]
        public void Zero_ShouldReturnZeroVector()
        {
            Vector3 v = Vector3.zero;
            Assert.Equal(0f, v.x);
            Assert.Equal(0f, v.y);
            Assert.Equal(0f, v.z);
        }

        [Fact]
        public void One_ShouldReturnOneVector()
        {
            Vector3 v = Vector3.one;
            Assert.Equal(1f, v.x);
            Assert.Equal(1f, v.y);
            Assert.Equal(1f, v.z);
        }

        [Fact]
        public void Addition_ShouldAddComponents()
        {
            Vector3 a = new Vector3(1f, 2f, 3f);
            Vector3 b = new Vector3(4f, 5f, 6f);
            Vector3 result = a + b;
            
            Assert.Equal(5f, result.x);
            Assert.Equal(7f, result.y);
            Assert.Equal(9f, result.z);
        }

        [Fact]
        public void Subtraction_ShouldSubtractComponents()
        {
            Vector3 a = new Vector3(5f, 7f, 9f);
            Vector3 b = new Vector3(1f, 2f, 3f);
            Vector3 result = a - b;
            
            Assert.Equal(4f, result.x);
            Assert.Equal(5f, result.y);
            Assert.Equal(6f, result.z);
        }

        [Fact]
        public void ScalarMultiplication_ShouldMultiplyComponents()
        {
            Vector3 v = new Vector3(1f, 2f, 3f);
            Vector3 result = v * 2f;
            
            Assert.Equal(2f, result.x);
            Assert.Equal(4f, result.y);
            Assert.Equal(6f, result.z);
        }

        [Fact]
        public void ScalarDivision_ShouldDivideComponents()
        {
            Vector3 v = new Vector3(2f, 4f, 6f);
            Vector3 result = v / 2f;
            
            Assert.Equal(1f, result.x);
            Assert.Equal(2f, result.y);
            Assert.Equal(3f, result.z);
        }

        [Fact]
        public void Negation_ShouldNegateComponents()
        {
            Vector3 v = new Vector3(1f, 2f, 3f);
            Vector3 result = -v;
            
            Assert.Equal(-1f, result.x);
            Assert.Equal(-2f, result.y);
            Assert.Equal(-3f, result.z);
        }

        [Fact]
        public void Magnitude_ShouldCalculateCorrectly()
        {
            Vector3 v = new Vector3(3f, 4f, 0f);
            float mag = v.magnitude;
            
            Assert.Equal(5f, mag, 5);
        }

        [Fact]
        public void SqrMagnitude_ShouldCalculateCorrectly()
        {
            Vector3 v = new Vector3(3f, 4f, 0f);
            float sqrMag = v.sqrMagnitude;
            
            Assert.Equal(25f, sqrMag);
        }

        [Fact]
        public void Normalized_ShouldReturnUnitVector()
        {
            Vector3 v = new Vector3(3f, 4f, 0f);
            Vector3 normalized = v.normalized;
            float mag = normalized.magnitude;
            
            Assert.True(System.Math.Abs(mag - 1f) < 0.0001f);
        }

        [Fact]
        public void Equality_ShouldCompareWithEpsilon()
        {
            Vector3 a = new Vector3(1f, 2f, 3f);
            Vector3 b = new Vector3(1.0000001f, 2.0000001f, 3.0000001f);
            
            Assert.True(a == b);
        }

        [Fact]
        public void Inequality_ShouldReturnOppositeOfEquality()
        {
            Vector3 a = new Vector3(1f, 2f, 3f);
            Vector3 b = new Vector3(1.1f, 2f, 3f);
            
            Assert.True(a != b);
        }
    }
}
