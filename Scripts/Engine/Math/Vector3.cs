using System;
using System.Runtime.InteropServices;

namespace Engine
{
    /// <summary>
    /// Representation of 3D vectors and points with double precision.
    /// Used for high-precision calculations and P/Invoke with C++ double precision math.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct Vector3
    {
        public double x;
        public double y;
        public double z;

        public Vector3(double x, double y, double z)
        {
            this.x = x;
            this.y = y;
            this.z = z;
        }

        public Vector3(double x, double y)
        {
            this.x = x;
            this.y = y;
            this.z = 0.0;
        }

        public static Vector3 zero => new Vector3(0.0, 0.0, 0.0);
        public static Vector3 one => new Vector3(1.0, 1.0, 1.0);
        public static Vector3 forward => new Vector3(0.0, 0.0, 1.0);
        public static Vector3 back => new Vector3(0.0, 0.0, -1.0);
        public static Vector3 up => new Vector3(0.0, 1.0, 0.0);
        public static Vector3 down => new Vector3(0.0, -1.0, 0.0);
        public static Vector3 right => new Vector3(1.0, 0.0, 0.0);
        public static Vector3 left => new Vector3(-1.0, 0.0, 0.0);

        public double magnitude => Math.Sqrt(x * x + y * y + z * z);
        public double sqrMagnitude => x * x + y * y + z * z;

        public Vector3 normalized
        {
            get
            {
                double mag = magnitude;
                if (mag > 1e-9)
                {
                    return this / mag;
                }
                return zero;
            }
        }

        public static Vector3 operator +(Vector3 a, Vector3 b) => new Vector3(a.x + b.x, a.y + b.y, a.z + b.z);
        public static Vector3 operator -(Vector3 a, Vector3 b) => new Vector3(a.x - b.x, a.y - b.y, a.z - b.z);
        public static Vector3 operator *(Vector3 a, double d) => new Vector3(a.x * d, a.y * d, a.z * d);
        public static Vector3 operator *(double d, Vector3 a) => new Vector3(a.x * d, a.y * d, a.z * d);
        public static Vector3 operator /(Vector3 a, double d) => new Vector3(a.x / d, a.y / d, a.z / d);
        public static Vector3 operator -(Vector3 a) => new Vector3(-a.x, -a.y, -a.z);

        public static bool operator ==(Vector3 lhs, Vector3 rhs)
        {
            double diff_x = lhs.x - rhs.x;
            double diff_y = lhs.y - rhs.y;
            double diff_z = lhs.z - rhs.z;
            double sqrmag = diff_x * diff_x + diff_y * diff_y + diff_z * diff_z;
            return sqrmag < 1e-18;
        }

        public static bool operator !=(Vector3 lhs, Vector3 rhs) => !(lhs == rhs);

        public override bool Equals(object other)
        {
            if (!(other is Vector3))
            {
                return false;
            }
            return this == (Vector3)other;
        }

        public override int GetHashCode()
        {
            return x.GetHashCode() ^ (y.GetHashCode() << 2) ^ (z.GetHashCode() >> 2);
        }

        public override string ToString()
        {
            return $"({x:F6}, {y:F6}, {z:F6})";
        }

        public static double Dot(Vector3 lhs, Vector3 rhs)
        {
            return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
        }

        public static Vector3 Cross(Vector3 lhs, Vector3 rhs)
        {
            return new Vector3(
                lhs.y * rhs.z - lhs.z * rhs.y,
                lhs.z * rhs.x - lhs.x * rhs.z,
                lhs.x * rhs.y - lhs.y * rhs.x
            );
        }

        public static double Distance(Vector3 a, Vector3 b)
        {
            return (a - b).magnitude;
        }

        public static Vector3 Lerp(Vector3 a, Vector3 b, double t)
        {
            t = Math.Max(0.0, Math.Min(1.0, t));
            return a + (b - a) * t;
        }
    }
}
