using System;
using System.Collections.Generic;
using System.Reflection;

namespace Engine
{
    /// <summary>
    /// Reflection utilities for MonoBehaviour and Component types
    /// Provides type lookup, method invocation, and field/property access
    /// </summary>
    public static class Reflection
    {
        // Type cache for performance
        private static readonly Dictionary<string, Type> s_typeCache = new Dictionary<string, Type>();
        private static readonly Dictionary<Type, MethodInfo[]> s_methodCache = new Dictionary<Type, MethodInfo[]>();
        private static readonly Dictionary<string, MethodInfo> s_methodHandleCache = new Dictionary<string, MethodInfo>();

        /// <summary>
        /// Get Type by full name (namespace + class name)
        /// </summary>
        public static Type GetType(string fullName)
        {
            if (string.IsNullOrEmpty(fullName))
            {
                return null;
            }

            // Check cache first
            if (s_typeCache.TryGetValue(fullName, out Type cachedType))
            {
                return cachedType;
            }

            // Search in all loaded assemblies
            foreach (var assembly in AppDomain.CurrentDomain.GetAssemblies())
            {
                try
                {
                    Type type = assembly.GetType(fullName);
                    if (type != null)
                    {
                        s_typeCache[fullName] = type;
                        return type;
                    }
                }
                catch
                {
                    // Ignore assembly load errors
                }
            }

            return null;
        }

        /// <summary>
        /// Get Type by simple name (searches all namespaces)
        /// </summary>
        public static Type FindType(string typeName)
        {
            if (string.IsNullOrEmpty(typeName))
            {
                return null;
            }

            // Check cache first
            foreach (var kvp in s_typeCache)
            {
                if (kvp.Key.EndsWith("." + typeName) || kvp.Key == typeName)
                {
                    return kvp.Value;
                }
            }

            // Search in all loaded assemblies
            foreach (var assembly in AppDomain.CurrentDomain.GetAssemblies())
            {
                try
                {
                    foreach (var type in assembly.GetTypes())
                    {
                        if (type.Name == typeName)
                        {
                            s_typeCache[type.FullName] = type;
                            return type;
                        }
                    }
                }
                catch
                {
                    // Ignore assembly load errors
                }
            }

            return null;
        }

        /// <summary>
        /// Get all MonoBehaviour types
        /// </summary>
        public static Type[] GetAllMonoBehaviourTypes()
        {
            List<Type> types = new List<Type>();

            foreach (var assembly in AppDomain.CurrentDomain.GetAssemblies())
            {
                try
                {
                    foreach (var type in assembly.GetTypes())
                    {
                        if (typeof(MonoBehaviour).IsAssignableFrom(type) && 
                            !type.IsAbstract && 
                            type != typeof(MonoBehaviour))
                        {
                            types.Add(type);
                        }
                    }
                }
                catch
                {
                    // Ignore assembly load errors
                }
            }

            return types.ToArray();
        }

        /// <summary>
        /// Get all Component types
        /// </summary>
        public static Type[] GetAllComponentTypes()
        {
            List<Type> types = new List<Type>();

            foreach (var assembly in AppDomain.CurrentDomain.GetAssemblies())
            {
                try
                {
                    foreach (var type in assembly.GetTypes())
                    {
                        if (typeof(Component).IsAssignableFrom(type) && 
                            !type.IsAbstract && 
                            type != typeof(Component))
                        {
                            types.Add(type);
                        }
                    }
                }
                catch
                {
                    // Ignore assembly load errors
                }
            }

            return types.ToArray();
        }

        /// <summary>
        /// Get method handle for caching (for performance)
        /// </summary>
        public static MethodInfo GetMethodHandle(Type type, string methodName, BindingFlags bindingFlags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)
        {
            if (type == null || string.IsNullOrEmpty(methodName))
            {
                return null;
            }

            string cacheKey = $"{type.FullName}.{methodName}.{bindingFlags}";
            
            if (s_methodHandleCache.TryGetValue(cacheKey, out MethodInfo cachedMethod))
            {
                return cachedMethod;
            }

            MethodInfo method = type.GetMethod(methodName, bindingFlags);
            if (method != null)
            {
                s_methodHandleCache[cacheKey] = method;
            }

            return method;
        }

        /// <summary>
        /// Invoke method on object instance
        /// </summary>
        public static object InvokeMethod(object instance, MethodInfo method, params object[] args)
        {
            if (instance == null || method == null)
            {
                return null;
            }

            try
            {
                return method.Invoke(instance, args);
            }
            catch (TargetInvocationException ex)
            {
                // Unwrap inner exception
                throw ex.InnerException ?? ex;
            }
        }

        /// <summary>
        /// Invoke method by name on object instance
        /// </summary>
        public static object InvokeMethod(object instance, string methodName, params object[] args)
        {
            if (instance == null)
            {
                return null;
            }

            Type type = instance.GetType();
            MethodInfo method = GetMethodHandle(type, methodName);
            
            if (method == null)
            {
                return null;
            }

            return InvokeMethod(instance, method, args);
        }

        /// <summary>
        /// Get all lifecycle methods for a MonoBehaviour type
        /// </summary>
        public static Dictionary<string, MethodInfo> GetLifecycleMethods(Type type)
        {
            Dictionary<string, MethodInfo> methods = new Dictionary<string, MethodInfo>();

            if (!typeof(MonoBehaviour).IsAssignableFrom(type))
            {
                return methods;
            }

            BindingFlags flags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance | BindingFlags.DeclaredOnly;

            string[] lifecycleMethodNames = {
                "Awake", "OnEnable", "Start",
                "FixedUpdate", "Update", "LateUpdate", "OnGUI",
                "OnDisable", "OnDestroy",
                "OnTriggerEnter", "OnTriggerExit", "OnTriggerStay",
                "OnCollisionEnter", "OnCollisionExit", "OnCollisionStay"
            };

            foreach (string methodName in lifecycleMethodNames)
            {
                MethodInfo method = type.GetMethod(methodName, flags);
                if (method != null && method.GetParameters().Length == 0)
                {
                    methods[methodName] = method;
                }
            }

            return methods;
        }

        /// <summary>
        /// Get field value by name
        /// </summary>
        public static object GetFieldValue(object instance, string fieldName, BindingFlags bindingFlags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)
        {
            if (instance == null || string.IsNullOrEmpty(fieldName))
            {
                return null;
            }

            Type type = instance.GetType();
            FieldInfo field = type.GetField(fieldName, bindingFlags);
            
            if (field == null)
            {
                return null;
            }

            return field.GetValue(instance);
        }

        /// <summary>
        /// Set field value by name
        /// </summary>
        public static void SetFieldValue(object instance, string fieldName, object value, BindingFlags bindingFlags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)
        {
            if (instance == null || string.IsNullOrEmpty(fieldName))
            {
                return;
            }

            Type type = instance.GetType();
            FieldInfo field = type.GetField(fieldName, bindingFlags);
            
            if (field != null)
            {
                field.SetValue(instance, value);
            }
        }

        /// <summary>
        /// Get property value by name
        /// </summary>
        public static object GetPropertyValue(object instance, string propertyName, BindingFlags bindingFlags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)
        {
            if (instance == null || string.IsNullOrEmpty(propertyName))
            {
                return null;
            }

            Type type = instance.GetType();
            PropertyInfo property = type.GetProperty(propertyName, bindingFlags);
            
            if (property == null || !property.CanRead)
            {
                return null;
            }

            return property.GetValue(instance);
        }

        /// <summary>
        /// Set property value by name
        /// </summary>
        public static void SetPropertyValue(object instance, string propertyName, object value, BindingFlags bindingFlags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)
        {
            if (instance == null || string.IsNullOrEmpty(propertyName))
            {
                return;
            }

            Type type = instance.GetType();
            PropertyInfo property = type.GetProperty(propertyName, bindingFlags);
            
            if (property != null && property.CanWrite)
            {
                property.SetValue(instance, value);
            }
        }

        /// <summary>
        /// Get all serializable fields (for Inspector)
        /// </summary>
        public static FieldInfo[] GetSerializableFields(Type type)
        {
            List<FieldInfo> fields = new List<FieldInfo>();

            BindingFlags flags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance;
            
            foreach (var field in type.GetFields(flags))
            {
                // Include public fields
                if (field.IsPublic)
                {
                    fields.Add(field);
                }
                // Include private fields marked with [SerializeField]
                else if (field.IsDefined(typeof(SerializeField), true))
                {
                    fields.Add(field);
                }
            }

            return fields.ToArray();
        }

        /// <summary>
        /// Create instance of type
        /// </summary>
        public static object CreateInstance(Type type, params object[] args)
        {
            if (type == null)
            {
                return null;
            }

            try
            {
                return Activator.CreateInstance(type, args);
            }
            catch
            {
                return null;
            }
        }

        /// <summary>
        /// Clear all caches (useful for hot reload)
        /// </summary>
        public static void ClearCache()
        {
            s_typeCache.Clear();
            s_methodCache.Clear();
            s_methodHandleCache.Clear();
        }
    }

    /// <summary>
    /// Attribute to mark private fields as serializable (for Inspector)
    /// </summary>
    [AttributeUsage(AttributeTargets.Field)]
    public class SerializeField : Attribute
    {
    }
}
