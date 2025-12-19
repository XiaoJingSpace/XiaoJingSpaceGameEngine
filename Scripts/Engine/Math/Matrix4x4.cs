using System;
using System.Runtime.InteropServices;

namespace Engine
{
    /// <summary>
    /// A standard 4x4 transformation matrix with double precision.
    /// Used for high-precision calculations and P/Invoke with C++ double precision math.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct Matrix4x4
    {
        public double m00;
        public double m10;
        public double m20;
        public double m30;
        public double m01;
        public double m11;
        public double m21;
        public double m31;
        public double m02;
        public double m12;
        public double m22;
        public double m32;
        public double m03;
        public double m13;
        public double m23;
        public double m33;

        public Matrix4x4(Vector4 column0, Vector4 column1, Vector4 column2, Vector4 column3)
        {
            m00 = column0.x;
            m01 = column1.x;
            m02 = column2.x;
            m03 = column3.x;
            m10 = column0.y;
            m11 = column1.y;
            m12 = column2.y;
            m13 = column3.y;
            m20 = column0.z;
            m21 = column1.z;
            m22 = column2.z;
            m23 = column3.z;
            m30 = column0.w;
            m31 = column1.w;
            m32 = column2.w;
            m33 = column3.w;
        }

        public static Matrix4x4 identity => new Matrix4x4(
            new Vector4(1.0f, 0.0f, 0.0f, 0.0f),
            new Vector4(0.0f, 1.0f, 0.0f, 0.0f),
            new Vector4(0.0f, 0.0f, 1.0f, 0.0f),
            new Vector4(0.0f, 0.0f, 0.0f, 1.0f)
        );

        public double this[int row, int column]
        {
            get
            {
                return this[row + column * 4];
            }
            set
            {
                this[row + column * 4] = value;
            }
        }

        public double this[int index]
        {
            get
            {
                switch (index)
                {
                    case 0: return m00;
                    case 1: return m10;
                    case 2: return m20;
                    case 3: return m30;
                    case 4: return m01;
                    case 5: return m11;
                    case 6: return m21;
                    case 7: return m31;
                    case 8: return m02;
                    case 9: return m12;
                    case 10: return m22;
                    case 11: return m32;
                    case 12: return m03;
                    case 13: return m13;
                    case 14: return m23;
                    case 15: return m33;
                    default:
                        throw new IndexOutOfRangeException("Invalid matrix index!");
                }
            }
            set
            {
                switch (index)
                {
                    case 0: m00 = value; break;
                    case 1: m10 = value; break;
                    case 2: m20 = value; break;
                    case 3: m30 = value; break;
                    case 4: m01 = value; break;
                    case 5: m11 = value; break;
                    case 6: m21 = value; break;
                    case 7: m31 = value; break;
                    case 8: m02 = value; break;
                    case 9: m12 = value; break;
                    case 10: m22 = value; break;
                    case 11: m32 = value; break;
                    case 12: m03 = value; break;
                    case 13: m13 = value; break;
                    case 14: m23 = value; break;
                    case 15: m33 = value; break;
                    default:
                        throw new IndexOutOfRangeException("Invalid matrix index!");
                }
            }
        }

        public static Matrix4x4 operator *(Matrix4x4 lhs, Matrix4x4 rhs)
        {
            Matrix4x4 res;
            res.m00 = lhs.m00 * rhs.m00 + lhs.m01 * rhs.m10 + lhs.m02 * rhs.m20 + lhs.m03 * rhs.m30;
            res.m01 = lhs.m00 * rhs.m01 + lhs.m01 * rhs.m11 + lhs.m02 * rhs.m21 + lhs.m03 * rhs.m31;
            res.m02 = lhs.m00 * rhs.m02 + lhs.m01 * rhs.m12 + lhs.m02 * rhs.m22 + lhs.m03 * rhs.m32;
            res.m03 = lhs.m00 * rhs.m03 + lhs.m01 * rhs.m13 + lhs.m02 * rhs.m23 + lhs.m03 * rhs.m33;
            res.m10 = lhs.m10 * rhs.m00 + lhs.m11 * rhs.m10 + lhs.m12 * rhs.m20 + lhs.m13 * rhs.m30;
            res.m11 = lhs.m10 * rhs.m01 + lhs.m11 * rhs.m11 + lhs.m12 * rhs.m21 + lhs.m13 * rhs.m31;
            res.m12 = lhs.m10 * rhs.m02 + lhs.m11 * rhs.m12 + lhs.m12 * rhs.m22 + lhs.m13 * rhs.m32;
            res.m13 = lhs.m10 * rhs.m03 + lhs.m11 * rhs.m13 + lhs.m12 * rhs.m23 + lhs.m13 * rhs.m33;
            res.m20 = lhs.m20 * rhs.m00 + lhs.m21 * rhs.m10 + lhs.m22 * rhs.m20 + lhs.m23 * rhs.m30;
            res.m21 = lhs.m20 * rhs.m01 + lhs.m21 * rhs.m11 + lhs.m22 * rhs.m21 + lhs.m23 * rhs.m31;
            res.m22 = lhs.m20 * rhs.m02 + lhs.m21 * rhs.m12 + lhs.m22 * rhs.m22 + lhs.m23 * rhs.m32;
            res.m23 = lhs.m20 * rhs.m03 + lhs.m21 * rhs.m13 + lhs.m22 * rhs.m23 + lhs.m23 * rhs.m33;
            res.m30 = lhs.m30 * rhs.m00 + lhs.m31 * rhs.m10 + lhs.m32 * rhs.m20 + lhs.m33 * rhs.m30;
            res.m31 = lhs.m30 * rhs.m01 + lhs.m31 * rhs.m11 + lhs.m32 * rhs.m21 + lhs.m33 * rhs.m31;
            res.m32 = lhs.m30 * rhs.m02 + lhs.m31 * rhs.m12 + lhs.m32 * rhs.m22 + lhs.m33 * rhs.m32;
            res.m33 = lhs.m30 * rhs.m03 + lhs.m31 * rhs.m13 + lhs.m32 * rhs.m23 + lhs.m33 * rhs.m33;
            return res;
        }

        public static Vector4 operator *(Matrix4x4 lhs, Vector4 vector)
        {
            Vector4 res;
            res.x = (float)(lhs.m00 * vector.x + lhs.m01 * vector.y + lhs.m02 * vector.z + lhs.m03 * vector.w);
            res.y = (float)(lhs.m10 * vector.x + lhs.m11 * vector.y + lhs.m12 * vector.z + lhs.m13 * vector.w);
            res.z = (float)(lhs.m20 * vector.x + lhs.m21 * vector.y + lhs.m22 * vector.z + lhs.m23 * vector.w);
            res.w = (float)(lhs.m30 * vector.x + lhs.m31 * vector.y + lhs.m32 * vector.z + lhs.m33 * vector.w);
            return res;
        }

        public static bool operator ==(Matrix4x4 lhs, Matrix4x4 rhs)
        {
            return lhs.GetColumn(0) == rhs.GetColumn(0) &&
                   lhs.GetColumn(1) == rhs.GetColumn(1) &&
                   lhs.GetColumn(2) == rhs.GetColumn(2) &&
                   lhs.GetColumn(3) == rhs.GetColumn(3);
        }

        public static bool operator !=(Matrix4x4 lhs, Matrix4x4 rhs)
        {
            return !(lhs == rhs);
        }

        public override bool Equals(object other)
        {
            if (!(other is Matrix4x4))
            {
                return false;
            }
            return this == (Matrix4x4)other;
        }

        public override int GetHashCode()
        {
            return GetColumn(0).GetHashCode() ^ (GetColumn(1).GetHashCode() << 2) ^ (GetColumn(2).GetHashCode() >> 2) ^ (GetColumn(3).GetHashCode() >> 1);
        }

        public Vector4 GetColumn(int index)
        {
            switch (index)
            {
                case 0: return new Vector4((float)m00, (float)m10, (float)m20, (float)m30);
                case 1: return new Vector4((float)m01, (float)m11, (float)m21, (float)m31);
                case 2: return new Vector4((float)m02, (float)m12, (float)m22, (float)m32);
                case 3: return new Vector4((float)m03, (float)m13, (float)m23, (float)m33);
                default:
                    throw new IndexOutOfRangeException("Invalid column index!");
            }
        }

        public Vector4 GetRow(int index)
        {
            switch (index)
            {
                case 0: return new Vector4((float)m00, (float)m01, (float)m02, (float)m03);
                case 1: return new Vector4((float)m10, (float)m11, (float)m12, (float)m13);
                case 2: return new Vector4((float)m20, (float)m21, (float)m22, (float)m23);
                case 3: return new Vector4((float)m30, (float)m31, (float)m32, (float)m33);
                default:
                    throw new IndexOutOfRangeException("Invalid row index!");
            }
        }

        public static Matrix4x4 TRS(Vector3 pos, Quaternion q, Vector3 s)
        {
            Matrix4x4 m = identity;
            m.SetTRS(pos, q, s);
            return m;
        }

        public void SetTRS(Vector3 pos, Quaternion q, Vector3 s)
        {
            Quaternion normalized = q.normalized;
            double x = normalized.x;
            double y = normalized.y;
            double z = normalized.z;
            double w = normalized.w;

            double x2 = x + x;
            double y2 = y + y;
            double z2 = z + z;
            double xx = x * x2;
            double xy = x * y2;
            double xz = x * z2;
            double yy = y * y2;
            double yz = y * z2;
            double zz = z * z2;
            double wx = w * x2;
            double wy = w * y2;
            double wz = w * z2;

            m00 = (1.0 - (yy + zz)) * s.x;
            m01 = (xy - wz) * s.x;
            m02 = (xz + wy) * s.x;
            m03 = pos.x;
            m10 = (xy + wz) * s.y;
            m11 = (1.0 - (xx + zz)) * s.y;
            m12 = (yz - wx) * s.y;
            m13 = pos.y;
            m20 = (xz - wy) * s.z;
            m21 = (yz + wx) * s.z;
            m22 = (1.0 - (xx + yy)) * s.z;
            m23 = pos.z;
            m30 = 0.0;
            m31 = 0.0;
            m32 = 0.0;
            m33 = 1.0;
        }

        public Vector3 MultiplyPoint(Vector3 point)
        {
            Vector3 res;
            double w = m30 * point.x + m31 * point.y + m32 * point.z + m33;
            w = 1.0 / w;
            res.x = (m00 * point.x + m01 * point.y + m02 * point.z + m03) * w;
            res.y = (m10 * point.x + m11 * point.y + m12 * point.z + m13) * w;
            res.z = (m20 * point.x + m21 * point.y + m22 * point.z + m23) * w;
            return res;
        }

        public Vector3 MultiplyPoint3x4(Vector3 point)
        {
            Vector3 res;
            res.x = m00 * point.x + m01 * point.y + m02 * point.z + m03;
            res.y = m10 * point.x + m11 * point.y + m12 * point.z + m13;
            res.z = m20 * point.x + m21 * point.y + m22 * point.z + m23;
            return res;
        }

        public Vector3 MultiplyVector(Vector3 vector)
        {
            Vector3 res;
            res.x = m00 * vector.x + m01 * vector.y + m02 * vector.z;
            res.y = m10 * vector.x + m11 * vector.y + m12 * vector.z;
            res.z = m20 * vector.x + m21 * vector.y + m22 * vector.z;
            return res;
        }

        public static Matrix4x4 Transpose(Matrix4x4 m)
        {
            Matrix4x4 res;
            res.m00 = m.m00;
            res.m01 = m.m10;
            res.m02 = m.m20;
            res.m03 = m.m30;
            res.m10 = m.m01;
            res.m11 = m.m11;
            res.m12 = m.m21;
            res.m13 = m.m31;
            res.m20 = m.m02;
            res.m21 = m.m12;
            res.m22 = m.m22;
            res.m23 = m.m32;
            res.m30 = m.m03;
            res.m31 = m.m13;
            res.m32 = m.m23;
            res.m33 = m.m33;
            return res;
        }

        public override string ToString()
        {
            return $"{m00:F6}\t{m01:F6}\t{m02:F6}\t{m03:F6}\n{m10:F6}\t{m11:F6}\t{m12:F6}\t{m13:F6}\n{m20:F6}\t{m21:F6}\t{m22:F6}\t{m23:F6}\n{m30:F6}\t{m31:F6}\t{m32:F6}\t{m33:F6}";
        }
    }
}
