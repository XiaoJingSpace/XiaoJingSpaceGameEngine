using System;
using System.Runtime.InteropServices;

namespace Engine
{
    /// <summary>
    /// Quaternions with double precision for rotations.
    /// Used for high-precision calculations and P/Invoke with C++ double precision math.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct Quaternion
    {
        public double x;
        public double y;
        public double z;
        public double w;

        public Quaternion(double x, double y, double z, double w)
        {
            this.x = x;
            this.y = y;
            this.z = z;
            this.w = w;
        }

        public static Quaternion identity => new Quaternion(0.0, 0.0, 0.0, 1.0);

        public double magnitude => Math.Sqrt(x * x + y * y + z * z + w * w);
        public double sqrMagnitude => x * x + y * y + z * z + w * w;

        public Quaternion normalized
        {
            get
            {
                double mag = magnitude;
                if (mag > 1e-9)
                {
                    return new Quaternion(x / mag, y / mag, z / mag, w / mag);
                }
                return identity;
            }
        }

        public Vector3 eulerAngles
        {
            get
            {
                // Convert quaternion to Euler angles (ZYX order)
                double sinr_cosp = 2.0 * (w * x + y * z);
                double cosr_cosp = 1.0 - 2.0 * (x * x + y * y);
                double roll = Math.Atan2(sinr_cosp, cosr_cosp);

                double sinp = 2.0 * (w * y - z * x);
                double pitch;
                if (Math.Abs(sinp) >= 1.0)
                {
                    pitch = Math.CopySign(Math.PI / 2.0, sinp);
                }
                else
                {
                    pitch = Math.Asin(sinp);
                }

                double siny_cosp = 2.0 * (w * z + x * y);
                double cosy_cosp = 1.0 - 2.0 * (y * y + z * z);
                double yaw = Math.Atan2(siny_cosp, cosy_cosp);

                return new Vector3(roll * 180.0 / Math.PI, pitch * 180.0 / Math.PI, yaw * 180.0 / Math.PI);
            }
        }

        public static Quaternion operator *(Quaternion lhs, Quaternion rhs)
        {
            return new Quaternion(
                lhs.w * rhs.x + lhs.x * rhs.w + lhs.y * rhs.z - lhs.z * rhs.y,
                lhs.w * rhs.y - lhs.x * rhs.z + lhs.y * rhs.w + lhs.z * rhs.x,
                lhs.w * rhs.z + lhs.x * rhs.y - lhs.y * rhs.x + lhs.z * rhs.w,
                lhs.w * rhs.w - lhs.x * rhs.x - lhs.y * rhs.y - lhs.z * rhs.z
            );
        }

        public static Vector3 operator *(Quaternion rotation, Vector3 point)
        {
            double num = rotation.x * 2.0;
            double num2 = rotation.y * 2.0;
            double num3 = rotation.z * 2.0;
            double num4 = rotation.x * num;
            double num5 = rotation.y * num2;
            double num6 = rotation.z * num3;
            double num7 = rotation.x * num2;
            double num8 = rotation.x * num3;
            double num9 = rotation.y * num3;
            double num10 = rotation.w * num;
            double num11 = rotation.w * num2;
            double num12 = rotation.w * num3;
            Vector3 result;
            result.x = (1.0 - (num5 + num6)) * point.x + (num7 - num12) * point.y + (num8 + num11) * point.z;
            result.y = (num7 + num12) * point.x + (1.0 - (num4 + num6)) * point.y + (num9 - num10) * point.z;
            result.z = (num8 - num11) * point.x + (num9 + num10) * point.y + (1.0 - (num4 + num5)) * point.z;
            return result;
        }

        public static bool operator ==(Quaternion lhs, Quaternion rhs)
        {
            double diff_x = lhs.x - rhs.x;
            double diff_y = lhs.y - rhs.y;
            double diff_z = lhs.z - rhs.z;
            double diff_w = lhs.w - rhs.w;
            double sqrmag = diff_x * diff_x + diff_y * diff_y + diff_z * diff_z + diff_w * diff_w;
            return sqrmag < 1e-18;
        }

        public static bool operator !=(Quaternion lhs, Quaternion rhs) => !(lhs == rhs);

        public override bool Equals(object other)
        {
            if (!(other is Quaternion))
            {
                return false;
            }
            return this == (Quaternion)other;
        }

        public override int GetHashCode()
        {
            return x.GetHashCode() ^ (y.GetHashCode() << 2) ^ (z.GetHashCode() >> 2) ^ (w.GetHashCode() >> 1);
        }

        public override string ToString()
        {
            return $"({x:F6}, {y:F6}, {z:F6}, {w:F6})";
        }

        public static Quaternion AngleAxis(double angle, Vector3 axis)
        {
            double halfAngle = angle * Math.PI / 360.0;
            double s = Math.Sin(halfAngle);
            Vector3 normalizedAxis = axis.normalized;
            return new Quaternion(normalizedAxis.x * s, normalizedAxis.y * s, normalizedAxis.z * s, Math.Cos(halfAngle));
        }

        public static Quaternion Euler(double x, double y, double z)
        {
            return Euler(new Vector3(x, y, z));
        }

        public static Quaternion Euler(Vector3 euler)
        {
            // Convert Euler angles to quaternion (ZYX order)
            double xRad = euler.x * Math.PI / 180.0;
            double yRad = euler.y * Math.PI / 180.0;
            double zRad = euler.z * Math.PI / 180.0;

            double cy = Math.Cos(zRad * 0.5);
            double sy = Math.Sin(zRad * 0.5);
            double cp = Math.Cos(yRad * 0.5);
            double sp = Math.Sin(yRad * 0.5);
            double cr = Math.Cos(xRad * 0.5);
            double sr = Math.Sin(xRad * 0.5);

            return new Quaternion(
                sr * cp * cy - cr * sp * sy,
                cr * sp * cy + sr * cp * sy,
                cr * cp * sy - sr * sp * cy,
                cr * cp * cy + sr * sp * sy
            );
        }

        public static Quaternion LookRotation(Vector3 forward, Vector3 up)
        {
            forward = forward.normalized;
            Vector3 right = Vector3.Cross(up.normalized, forward).normalized;
            up = Vector3.Cross(forward, right);

            double m00 = right.x;
            double m01 = right.y;
            double m02 = right.z;
            double m10 = up.x;
            double m11 = up.y;
            double m12 = up.z;
            double m20 = forward.x;
            double m21 = forward.y;
            double m22 = forward.z;

            double num8 = (m00 + m11) + m22;
            Quaternion quaternion = new Quaternion();
            if (num8 > 0.0)
            {
                double num = Math.Sqrt(num8 + 1.0);
                quaternion.w = num * 0.5;
                num = 0.5 / num;
                quaternion.x = (m12 - m21) * num;
                quaternion.y = (m20 - m02) * num;
                quaternion.z = (m01 - m10) * num;
                return quaternion;
            }
            if ((m00 >= m11) && (m00 >= m22))
            {
                double num7 = Math.Sqrt(((1.0 + m00) - m11) - m22);
                double num4 = 0.5 / num7;
                quaternion.x = 0.5 * num7;
                quaternion.y = (m01 + m10) * num4;
                quaternion.z = (m02 + m20) * num4;
                quaternion.w = (m12 - m21) * num4;
                return quaternion;
            }
            if (m11 > m22)
            {
                double num6 = Math.Sqrt(((1.0 + m11) - m00) - m22);
                double num3 = 0.5 / num6;
                quaternion.x = (m10 + m01) * num3;
                quaternion.y = 0.5 * num6;
                quaternion.z = (m21 + m12) * num3;
                quaternion.w = (m20 - m02) * num3;
                return quaternion;
            }
            double num5 = Math.Sqrt(((1.0 + m22) - m00) - m11);
            double num2 = 0.5 / num5;
            quaternion.x = (m20 + m02) * num2;
            quaternion.y = (m21 + m12) * num2;
            quaternion.z = 0.5 * num5;
            quaternion.w = (m01 - m10) * num2;
            return quaternion;
        }

        public static Quaternion LookRotation(Vector3 forward)
        {
            return LookRotation(forward, Vector3.up);
        }

        public static Quaternion Slerp(Quaternion a, Quaternion b, double t)
        {
            t = Math.Max(0.0, Math.Min(1.0, t));
            double dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
            bool flag = false;
            if (dot < 0.0)
            {
                flag = true;
                dot = -dot;
            }
            double num2;
            double num3;
            if (dot > 0.999999)
            {
                num3 = 1.0 - t;
                num2 = flag ? -t : t;
            }
            else
            {
                double num = Math.Acos(dot);
                double num4 = 1.0 / Math.Sin(num);
                num3 = Math.Sin((1.0 - t) * num) * num4;
                num2 = flag ? -Math.Sin(t * num) * num4 : Math.Sin(t * num) * num4;
            }
            return new Quaternion(num3 * a.x + num2 * b.x, num3 * a.y + num2 * b.y, num3 * a.z + num2 * b.z, num3 * a.w + num2 * b.w);
        }

        public static Quaternion Lerp(Quaternion a, Quaternion b, double t)
        {
            t = Math.Max(0.0, Math.Min(1.0, t));
            return Slerp(a, b, t);
        }
    }
}
